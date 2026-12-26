#include "core/ExpertTeam.h"

#include <QDate>
#include <QMap>

#include <algorithm>
#include <cmath>
#include <optional>

namespace craftflow {
namespace {

bool containsAny(const QString& text, const QStringList& keywords) {
    return std::any_of(keywords.cbegin(), keywords.cend(),
                       [&text](const QString& keyword) { return text.contains(keyword, Qt::CaseInsensitive); });
}

QString currency(double value) {
    return QStringLiteral("$ %1").arg(value, 0, 'f', 2);
}

double orderBudgetUsd(const RfqOrder& order) {
    return CurrencyConverter::toUsd(order.unitBudget * order.quantity, order.currency);
}

std::optional<double> lowestQuotedCostUsd(const RfqOrder& order,
                                          const CraftFlowService& service) {
    std::optional<double> lowest;
    RuleRiskPredictor rule;
    for (const QuoteAnalysis& analysis : service.analyzeQuotes(order.id, rule)) {
        if (!lowest || analysis.totalUsd < *lowest) {
            lowest = analysis.totalUsd;
        }
    }
    return lowest;
}

ExpertOpinion makeOpinion(const ExpertAdvisor& advisor, QString content) {
    return {advisor.expertName(), advisor.expertName(), advisor.role(), advisor.badge(), std::move(content)};
}

} // namespace

ExpertDomain FinanceExpert::domain() const { return ExpertDomain::Finance; }
QString FinanceExpert::expertName() const { return QStringLiteral("财务专家"); }
QString FinanceExpert::role() const { return QStringLiteral("预算、成本与现金占用"); }
QString FinanceExpert::badge() const { return QStringLiteral("FIN"); }
bool FinanceExpert::canAnswer(const QString& question) const {
    return containsAny(question, {QStringLiteral("财务"), QStringLiteral("成本"), QStringLiteral("预算"),
                                  QStringLiteral("毛利"), QStringLiteral("利润"), QStringLiteral("报价"),
                                  QStringLiteral("资金"), QStringLiteral("贵"), QStringLiteral("便宜")});
}

QString FinanceExpert::analyze(const QString&, const CraftFlowService& service) const {
    double totalBudget = 0.0;
    double lowestCost = 0.0;
    int quotedOrders = 0;
    int overBudget = 0;
    QStringList overBudgetNames;
    for (const RfqOrder& order : service.orders()) {
        const double budget = orderBudgetUsd(order);
        totalBudget += budget;
        const auto cost = lowestQuotedCostUsd(order, service);
        if (!cost) {
            continue;
        }
        ++quotedOrders;
        lowestCost += *cost;
        if (*cost > budget) {
            ++overBudget;
            overBudgetNames << order.title;
        }
    }
    const int highRisk = service.highRiskQuoteCount();
    const double headroom = totalBudget - lowestCost;
    QStringList actions;
    if (overBudget > 0) {
        actions << QStringLiteral("优先重议明显超过预算的订单：%1").arg(overBudgetNames.join(QStringLiteral("、")));
    }
    if (highRisk > 0) {
        actions << QStringLiteral("为 %1 条高风险报价预留改期、返工和备选供应商缓冲").arg(highRisk);
    }
    if (actions.isEmpty()) {
        actions << QStringLiteral("当前最低报价组合仍在预算线内，可把谈判重点放在贸易术语和付款节点");
    }
    return QStringLiteral(
        "结论：当前询盘组合不能只看单价，应同时看报价总成本、交期风险和现金缓冲。\n"
        "• 全部询盘的预算合计：%1\n"
        "• %2 个已有报价订单的最低成本合计：%3\n"
        "• 已有报价订单的名义预算空间：%4（%5）\n"
        "• 超过预算的订单：%6 个；高风险报价：%7 条\n"
        "建议：%8。以上未包含国际运费、关税、平台费和汇兑损益，正式决策前应补充到岸成本。")
        .arg(currency(totalBudget), QString::number(quotedOrders), currency(lowestCost),
             currency(headroom), headroom >= 0 ? QStringLiteral("为正") : QStringLiteral("存在缺口"))
        .arg(overBudget).arg(highRisk).arg(actions.join(QStringLiteral("；")));
}

ExpertDomain ProcurementExpert::domain() const { return ExpertDomain::Procurement; }
QString ProcurementExpert::expertName() const { return QStringLiteral("采购专家"); }
QString ProcurementExpert::role() const { return QStringLiteral("供应商、交期与履约风险"); }
QString ProcurementExpert::badge() const { return QStringLiteral("BUY"); }
bool ProcurementExpert::canAnswer(const QString& question) const {
    return containsAny(question, {QStringLiteral("采购"), QStringLiteral("供应商"), QStringLiteral("交期"),
                                  QStringLiteral("起订"), QStringLiteral("履约"), QStringLiteral("报价"),
                                  QStringLiteral("谁做"), QStringLiteral("生产")});
}

QString ProcurementExpert::analyze(const QString&, const CraftFlowService& service) const {
    RuleRiskPredictor rule;
    int highRisk = 0;
    int mediumRisk = 0;
    int belowMoq = 0;
    for (const RfqOrder& order : service.orders()) {
        for (const QuoteAnalysis& analysis : service.analyzeQuotes(order.id, rule)) {
            if (analysis.risk.level == RiskLevel::High) {
                ++highRisk;
            } else if (analysis.risk.level == RiskLevel::Medium) {
                ++mediumRisk;
            }
            if (order.quantity < analysis.quote.minQuantity) {
                ++belowMoq;
            }
        }
    }
    QStringList priorities;
    std::vector<const RfqOrder*> sorted;
    for (const RfqOrder& order : service.orders()) {
        sorted.push_back(&order);
    }
    std::sort(sorted.begin(), sorted.end(), [](const RfqOrder* left, const RfqOrder* right) {
        return left->complexity > right->complexity;
    });
    for (const RfqOrder* order : sorted) {
        if (priorities.size() >= 3) {
            break;
        }
        const auto recommendations = service.recommendSuppliers(*order);
        if (!recommendations.empty()) {
            const SupplierRecommendation& top = recommendations.front();
            priorities << QStringLiteral("%1 → %2（%3 分：%4）")
                              .arg(order->title, top.supplier->name)
                              .arg(top.score, 0, 'f', 1)
                              .arg(top.reasons.mid(0, 3).join(QStringLiteral("、")));
        }
    }
    QStringList lines;
    for (const QString& priority : priorities) {
        lines << QStringLiteral("• %1").arg(priority);
    }
    return QStringLiteral(
        "采购判断：当前有 %1 条高风险报价、%2 条中风险报价，%3 条报价的订单数量低于供应商起订量。\n"
        "%4\n"
        "采购动作：高风险订单不要只按最低价授单，应要求供应商书面确认排产日、异常补货方案和延期责任；"
        "起订量不足时优先谈判拼单、阶梯报价或拆分数量。")
        .arg(highRisk).arg(mediumRisk).arg(belowMoq)
        .arg(lines.isEmpty() ? QStringLiteral("• 当前没有可比较的供应商组合") : lines.join('\n'));
}

ExpertDomain ProductSelectionExpert::domain() const { return ExpertDomain::ProductSelection; }
QString ProductSelectionExpert::expertName() const { return QStringLiteral("选品专家"); }
QString ProductSelectionExpert::role() const { return QStringLiteral("品类、需求与可执行性"); }
QString ProductSelectionExpert::badge() const { return QStringLiteral("SKU"); }
bool ProductSelectionExpert::canAnswer(const QString& question) const {
    return containsAny(question, {QStringLiteral("选品"), QStringLiteral("品类"), QStringLiteral("产品"),
                                  QStringLiteral("小卡"), QStringLiteral("应援棒"), QStringLiteral("派对"),
                                  QStringLiteral("礼盒"), QStringLiteral("做什么"), QStringLiteral("市场")});
}

QString ProductSelectionExpert::analyze(const QString&, const CraftFlowService& service) const {
    struct Stats {
        int orders = 0;
        long long quantity = 0;
        double budgetUsd = 0.0;
        bool hasQuote = false;
        double lowestCostUsd = 0.0;
        int complexity = 0;
    };
    QMap<QString, Stats> categories;
    for (const RfqOrder& order : service.orders()) {
        Stats& stat = categories[order.category];
        ++stat.orders;
        stat.quantity += order.quantity;
        stat.budgetUsd += orderBudgetUsd(order);
        stat.complexity += order.complexity;
        const auto cost = lowestQuotedCostUsd(order, service);
        if (cost && (!stat.hasQuote || *cost < stat.lowestCostUsd)) {
            stat.hasQuote = true;
            stat.lowestCostUsd = *cost;
        }
    }
    QVector<QPair<QString, Stats>> ranked;
    for (auto it = categories.cbegin(); it != categories.cend(); ++it) {
        ranked.push_back({it.key(), it.value()});
    }
    std::sort(ranked.begin(), ranked.end(), [](const auto& left, const auto& right) {
        return left.second.budgetUsd > right.second.budgetUsd;
    });
    QStringList rows;
    for (int index = 0; index < std::min(5, static_cast<int>(ranked.size())); ++index) {
        const QString& category = ranked.at(index).first;
        const Stats& stat = ranked.at(index).second;
        const double avgComplexity = stat.orders > 0
            ? static_cast<double>(stat.complexity) / stat.orders : 0.0;
        rows << QStringLiteral("• %1：%2 个询盘 / %3 件 / 预算 %4 / 平均复杂度 %5%6")
                    .arg(category).arg(stat.orders).arg(stat.quantity).arg(currency(stat.budgetUsd))
                    .arg(avgComplexity, 0, 'f', 1)
                    .arg(stat.hasQuote
                             ? QStringLiteral(" / 已出现最低报价 %1").arg(currency(stat.lowestCostUsd))
                             : QStringLiteral(" / 尚无报价"));
    }
    QString conclusion = ranked.isEmpty()
        ? QStringLiteral("当前没有订单数据，无法形成选品排序。")
        : QStringLiteral("预算规模最高的是“%1”，适合作为当前验证主线；不要只看数量，还要区分复购潜力、IP/合规成本和供应链成熟度。")
              .arg(ranked.front().first);
    return QStringLiteral(
        "%1\n%2\n"
        "选品建议：小卡适合先做低库存、多款设计的快速测试，但必须确认原创授权；"
        "应援棒预算高、电子合规和开模风险也高，应先核对 CE/RoHS/EN71 与电池方案；"
        "派对用品适合做组合装，但要核查目的国年龄、材料和商标要求。上述判断来自当前项目事实数据，不是完整市场调研。")
        .arg(conclusion, rows.join('\n'));
}

ExpertDomain ComplianceExpert::domain() const { return ExpertDomain::Compliance; }
QString ComplianceExpert::expertName() const { return QStringLiteral("合规专家"); }
QString ComplianceExpert::role() const { return QStringLiteral("认证、版权与责任边界"); }
QString ComplianceExpert::badge() const { return QStringLiteral("IP"); }
bool ComplianceExpert::canAnswer(const QString& question) const {
    return containsAny(question, {QStringLiteral("合规"), QStringLiteral("认证"), QStringLiteral("版权"),
                                  QStringLiteral("授权"), QStringLiteral("CE"), QStringLiteral("RoHS"),
                                  QStringLiteral("EN71"), QStringLiteral("商标"), QStringLiteral("肖像")});
}

QString ComplianceExpert::analyze(const QString&, const CraftFlowService& service) const {
    QStringList findings;
    int riskItems = 0;
    for (const RfqOrder& order : service.orders()) {
        const QString text = order.title + '\n' + order.customization + '\n' + order.notes;
        const bool isLightstick = order.category.contains(QStringLiteral("应援棒")) ||
                                  containsAny(text, {QStringLiteral("灯"), QStringLiteral("LED")});
        const bool isCardOrFan = order.category.contains(QStringLiteral("小卡")) ||
                                 order.category.contains(QStringLiteral("礼盒"));
        const bool isParty = order.category.contains(QStringLiteral("派对"));
        const bool needsElectronics = isLightstick && !(text.contains(QStringLiteral("CE")) &&
                                                        text.contains(QStringLiteral("RoHS")));
        const bool needsAuthorization = isCardOrFan && !containsAny(
            text, {QStringLiteral("授权"), QStringLiteral("原创"), QStringLiteral("版权")});
        const bool needsToyStandard = (isParty || isLightstick) && !text.contains(QStringLiteral("EN71"));
        QStringList issues;
        if (needsElectronics) {
            issues << QStringLiteral("缺少明确的 CE/RoHS 记录");
        }
        if (needsAuthorization) {
            issues << QStringLiteral("未写明原创、肖像或商标授权链");
        }
        if (needsToyStandard) {
            issues << QStringLiteral("未注明 EN71 或适用的目的国安全标准");
        }
        if (!issues.isEmpty()) {
            findings << QStringLiteral("• %1：%2").arg(order.title, issues.join(QStringLiteral("；")));
            riskItems += issues.size();
        } else {
            findings << QStringLiteral("• %1：当前文本已出现关键授权或测试要求，仍需查验原件").arg(order.title);
        }
    }
    return QStringLiteral(
        "文本筛查发现 %1 个待补充或待核验点：\n%2\n"
        "责任边界：系统只能检查项目文本是否记录了要求，不能验证证书真伪，也不能替代实验室检测或律师意见。"
        "量产前必须保存授权合同、测试报告编号、样品确认记录和供应商合规声明。")
        .arg(riskItems).arg(findings.join('\n'));
}

ExpertDomain CoordinatorExpert::domain() const { return ExpertDomain::Coordinator; }
QString CoordinatorExpert::expertName() const { return QStringLiteral("项目协调员"); }
QString CoordinatorExpert::role() const { return QStringLiteral("汇总结论与行动顺序"); }
QString CoordinatorExpert::badge() const { return QStringLiteral("PMO"); }
bool CoordinatorExpert::canAnswer(const QString&) const { return true; }

QString CoordinatorExpert::analyze(const QString&, const CraftFlowService& service) const {
    const int noQuote = static_cast<int>(std::count_if(
        service.orders().cbegin(), service.orders().cend(), [&service](const RfqOrder& order) {
            return std::none_of(service.quotes().cbegin(), service.quotes().cend(),
                                [&order](const Quotation& quote) { return quote.orderId == order.id; });
        }));
    const int activeMembers = static_cast<int>(std::count_if(
        service.teamMembers().cbegin(), service.teamMembers().cend(),
        [](const TeamMember& item) { return item.active; }));
    const QDate horizon = QDate::currentDate().addDays(14);
    const int urgentMilestones = static_cast<int>(std::count_if(
        service.milestones().cbegin(), service.milestones().cend(), [&horizon](const Milestone& item) {
            return item.status != QStringLiteral("已完成") && item.dueDate <= horizon;
        }));
    return QStringLiteral(
        "团队汇总：当前启用 %1 名协作成员（系统上限 10 人），高风险报价 %2 条，未收到报价的订单 %3 个，"
        "未来 14 天内到期里程碑 %4 个。\n"
        "建议行动顺序：① 先处理合规缺项和交期高风险；② 为未报价订单补充供应商；"
        "③ 对已报价订单按“预算空间 + 风险 + 交期”组合谈价；④ 把最终决策写回订单状态和里程碑。")
        .arg(activeMembers).arg(service.highRiskQuoteCount()).arg(noQuote).arg(urgentMilestones);
}

ExpertTeamEngine::ExpertTeamEngine() {
    m_advisors.push_back(std::make_unique<FinanceExpert>());
    m_advisors.push_back(std::make_unique<ProcurementExpert>());
    m_advisors.push_back(std::make_unique<ProductSelectionExpert>());
    m_advisors.push_back(std::make_unique<ComplianceExpert>());
    m_advisors.push_back(std::make_unique<CoordinatorExpert>());
}

QVector<ExpertOpinion> ExpertTeamEngine::consult(const QString& question,
                                                 ExpertDomain requestedDomain,
                                                 const CraftFlowService& service) const {
    if (question.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("请输入希望专家团队分析的问题。"));
    }
    QVector<ExpertOpinion> opinions;
    bool answeredBySpecialist = false;
    for (const auto& advisor : m_advisors) {
        if (advisor->domain() == ExpertDomain::Coordinator) {
            continue;
        }
        const bool selected = requestedDomain == advisor->domain() ||
                              (requestedDomain == ExpertDomain::Auto && advisor->canAnswer(question));
        if (selected) {
            opinions.push_back(makeOpinion(*advisor, advisor->analyze(question, service)));
            answeredBySpecialist = true;
        }
    }
    if (!answeredBySpecialist && requestedDomain == ExpertDomain::Auto) {
        for (const auto& advisor : m_advisors) {
            if (advisor->domain() == ExpertDomain::Finance ||
                advisor->domain() == ExpertDomain::Procurement ||
                advisor->domain() == ExpertDomain::ProductSelection) {
                opinions.push_back(makeOpinion(*advisor, advisor->analyze(question, service)));
            }
        }
    }
    const CoordinatorExpert coordinator;
    if (requestedDomain == ExpertDomain::Auto || requestedDomain == ExpertDomain::Coordinator ||
        !opinions.isEmpty()) {
        opinions.push_back(makeOpinion(coordinator, coordinator.analyze(question, service)));
    }
    return opinions;
}

QVector<ExpertOpinion> ExpertTeamEngine::consultation(const QString& question,
                                                      ExpertDomain requestedDomain,
                                                      const CraftFlowService& service) const {
    return consult(question, requestedDomain, service);
}

QString expertDomainLabel(ExpertDomain domain) {
    switch (domain) {
    case ExpertDomain::Finance: return QStringLiteral("财务专家");
    case ExpertDomain::Procurement: return QStringLiteral("采购专家");
    case ExpertDomain::ProductSelection: return QStringLiteral("选品专家");
    case ExpertDomain::Compliance: return QStringLiteral("合规专家");
    case ExpertDomain::Coordinator: return QStringLiteral("项目协调员");
    case ExpertDomain::Auto: return QStringLiteral("自动组队");
    }
    return QStringLiteral("自动组队");
}

} // namespace craftflow

