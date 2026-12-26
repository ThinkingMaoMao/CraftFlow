#include "core/CraftFlowService.h"

#include <QDate>
#include <QSet>
#include <QUuid>

#include <algorithm>
#include <cmath>

namespace craftflow {

CraftFlowService::CraftFlowService(FileRepository repository)
    : m_repository(std::move(repository)) {}

void CraftFlowService::load() {
    m_repository.seedIfMissing();
    m_orders = m_repository.loadOrders();
    m_suppliers = m_repository.loadSuppliers();
    m_quotes = m_repository.loadQuotes();
    m_milestones = m_repository.loadMilestones();
    m_teamMembers = m_repository.loadTeamMembers();
    if (m_teamMembers.empty()) {
        TeamMember owner;
        owner.id = QStringLiteral("MEM-LOCAL-001");
        owner.name = QStringLiteral("本地负责人");
        owner.role = QStringLiteral("项目负责人");
        owner.specialty = QStringLiteral("订单协同与交付管理");
        m_teamMembers.push_back(owner);
        m_repository.saveTeamMembers(m_teamMembers);
    }
    m_expertSessions = m_repository.loadExpertSessions();
    m_expertMessages = m_repository.loadExpertMessages();
    m_procurementDecisions = m_repository.loadProcurementDecisions();
    m_teamActivities = m_repository.loadTeamActivities();
    if (m_expertSessions.empty() && !m_orders.empty()) {
        ExpertSession session;
        session.id = QStringLiteral("SES-LOCAL-001");
        session.projectId = m_orders.empty() ? QStringLiteral("RFQ-LOCAL") : m_orders.front().id;
        session.projectName = m_orders.empty() ? QStringLiteral("默认项目") : m_orders.front().title;
        session.title = QStringLiteral("新对话");
        session.expertDomain = 0;
        session.createdAt = QDateTime::currentDateTime();
        session.updatedAt = session.createdAt;
        m_expertSessions.push_back(session);
        m_repository.saveExpertSessions(m_expertSessions);
    }
    validateData();
}

void CraftFlowService::saveAll() const {
    m_repository.saveOrders(m_orders);
    m_repository.saveSuppliers(m_suppliers);
    m_repository.saveQuotes(m_quotes);
    m_repository.saveMilestones(m_milestones);
    m_repository.saveTeamMembers(m_teamMembers);
    m_repository.saveExpertSessions(m_expertSessions);
    m_repository.saveExpertMessages(m_expertMessages);
    m_repository.saveProcurementDecisions(m_procurementDecisions);
    m_repository.saveTeamActivities(m_teamActivities);
}

void CraftFlowService::validateData() const {
    QSet<QString> orderIds;
    QSet<QString> supplierIds;
    QSet<QString> quoteIds;
    QSet<QString> milestoneIds;
    QSet<QString> memberIds;
    QSet<QString> memberNames;
    QSet<QString> sessionIds;
    QSet<QString> messageIds;
    QSet<QString> decisionIds;
    QSet<QString> activityIds;
    for (const RfqOrder& order : m_orders) {
        if (orderIds.contains(order.id)) {
            throw ImportException(QStringLiteral("订单编号重复：%1").arg(order.id));
        }
        orderIds.insert(order.id);
        order.validate();
    }
    for (const Supplier& supplier : m_suppliers) {
        if (supplierIds.contains(supplier.id)) {
            throw ImportException(QStringLiteral("供应商编号重复：%1").arg(supplier.id));
        }
        supplierIds.insert(supplier.id);
        supplier.validate();
    }
    for (const Quotation& quote : m_quotes) {
        if (quoteIds.contains(quote.id)) {
            throw ImportException(QStringLiteral("报价编号重复：%1").arg(quote.id));
        }
        if (!orderIds.contains(quote.orderId)) {
            throw ImportException(QStringLiteral("报价 %1 引用了不存在的订单 %2。").arg(quote.id, quote.orderId));
        }
        if (!supplierIds.contains(quote.supplierId)) {
            throw ImportException(QStringLiteral("报价 %1 引用了不存在的供应商 %2。").arg(quote.id, quote.supplierId));
        }
        quoteIds.insert(quote.id);
        quote.validate();
    }
    for (const Milestone& milestone : m_milestones) {
        if (milestoneIds.contains(milestone.id)) {
            throw ImportException(QStringLiteral("里程碑编号重复：%1").arg(milestone.id));
        }
        if (!orderIds.contains(milestone.orderId)) {
            throw ImportException(QStringLiteral("里程碑 %1 引用了不存在的订单 %2。")
                                      .arg(milestone.id, milestone.orderId));
        }
        milestoneIds.insert(milestone.id);
        milestone.validate();
    }
    if (m_teamMembers.empty() || m_teamMembers.size() > 10) {
        throw ImportException(QStringLiteral("协作团队人数必须在 1 到 10 人之间。"));
    }
    int activeMembers = 0;
    for (const TeamMember& member : m_teamMembers) {
        if (memberIds.contains(member.id)) {
            throw ImportException(QStringLiteral("团队成员编号重复：%1").arg(member.id));
        }
        memberIds.insert(member.id);
        memberNames.insert(member.name);
        member.validate();
        if (member.active) {
            ++activeMembers;
        }
    }
    if (activeMembers == 0) {
        throw ImportException(QStringLiteral("协作团队至少需要一名启用状态的成员。"));
    }
    for (const RfqOrder& order : m_orders) {
        if (!memberNames.contains(order.owner)) {
            throw ImportException(QStringLiteral("项目 %1 的总负责人“%2”不是内部团队成员。")
                                      .arg(order.id, order.owner));
        }
    }
    for (const Milestone& milestone : m_milestones) {
        if (!memberNames.contains(milestone.owner)) {
            throw ImportException(QStringLiteral("任务 %1 的负责人“%2”不是内部团队成员；供应商和外部机构只能作为协作方。")
                                      .arg(milestone.id, milestone.owner));
        }
    }
    for (const ExpertSession& session : m_expertSessions) {
        if (sessionIds.contains(session.id)) {
            throw ImportException(QStringLiteral("专家会话编号重复：%1").arg(session.id));
        }
        sessionIds.insert(session.id);
        if (!orderIds.contains(session.projectId)) {
            throw ImportException(QStringLiteral("专家会话 %1 引用了不存在的项目 %2。")
                                      .arg(session.id, session.projectId));
        }
        session.validate();
    }
    for (const ExpertChatMessage& message : m_expertMessages) {
        if (messageIds.contains(message.id)) {
            throw ImportException(QStringLiteral("专家消息编号重复：%1").arg(message.id));
        }
        if (!sessionIds.contains(message.sessionId)) {
            throw ImportException(QStringLiteral("专家消息 %1 引用了不存在的会话 %2。")
                                      .arg(message.id, message.sessionId));
        }
        messageIds.insert(message.id);
        message.validate();
    }
    for (const ProcurementDecision& decision : m_procurementDecisions) {
        if (decisionIds.contains(decision.id)) {
            throw ImportException(QStringLiteral("采购决策编号重复：%1").arg(decision.id));
        }
        if (!orderIds.contains(decision.orderId) || !supplierIds.contains(decision.supplierId) ||
            !memberNames.contains(decision.processOwner)) {
            throw ImportException(QStringLiteral("采购决策 %1 的项目、供应商或内部负责人引用无效。")
                                      .arg(decision.id));
        }
        decisionIds.insert(decision.id);
        decision.validate();
    }
    for (const TeamActivity& activity : m_teamActivities) {
        if (activityIds.contains(activity.id)) {
            throw ImportException(QStringLiteral("团队活动编号重复：%1").arg(activity.id));
        }
        if (!memberNames.contains(activity.memberName)) {
            throw ImportException(QStringLiteral("团队活动 %1 的成员“%2”不是内部团队成员。")
                                      .arg(activity.id, activity.memberName));
        }
        activityIds.insert(activity.id);
        activity.validate();
    }
}

const std::vector<RfqOrder>& CraftFlowService::orders() const { return m_orders; }
const std::vector<Supplier>& CraftFlowService::suppliers() const { return m_suppliers; }
const std::vector<Quotation>& CraftFlowService::quotes() const { return m_quotes; }
const std::vector<Milestone>& CraftFlowService::milestones() const { return m_milestones; }
const std::vector<TeamMember>& CraftFlowService::teamMembers() const { return m_teamMembers; }
const std::vector<ExpertSession>& CraftFlowService::expertSessions() const { return m_expertSessions; }
const std::vector<ExpertChatMessage>& CraftFlowService::expertMessages() const { return m_expertMessages; }
const std::vector<ProcurementDecision>& CraftFlowService::procurementDecisions() const {
    return m_procurementDecisions;
}
const std::vector<TeamActivity>& CraftFlowService::teamActivities() const {
    return m_teamActivities;
}
QString CraftFlowService::dataDirectory() const { return m_repository.dataDirectory(); }

std::vector<TrainingRecord> CraftFlowService::loadTrainingRecords(const QString& path) const {
    return m_repository.loadTrainingRecords(path);
}

const RfqOrder& CraftFlowService::requireOrder(const QString& id) const {
    const auto it = std::find_if(m_orders.cbegin(), m_orders.cend(),
                                 [&id](const RfqOrder& item) { return item.id == id; });
    if (it == m_orders.cend()) {
        throw ValidationException(QStringLiteral("找不到订单：%1").arg(id));
    }
    return *it;
}

void CraftFlowService::ensureEstablishedOrder(const QString& orderId,
                                              const QString& action) const {
    const RfqOrder& order = requireOrder(orderId);
    if (order.status == QStringLiteral("待确认询盘")) {
        throw ValidationException(
            QStringLiteral("询盘“%1”尚未确认立项，不能%2。请先在“项目立项”完成 AI 分析与确认立项。")
                .arg(order.title, action));
    }
}

const Supplier& CraftFlowService::requireSupplier(const QString& id) const {
    const auto it = std::find_if(m_suppliers.cbegin(), m_suppliers.cend(),
                                 [&id](const Supplier& item) { return item.id == id; });
    if (it == m_suppliers.cend()) {
        throw ValidationException(QStringLiteral("找不到供应商：%1").arg(id));
    }
    return *it;
}

QString CraftFlowService::newId(const QString& prefix) {
    return prefix + QStringLiteral("-") +
           QUuid::createUuid().toString(QUuid::WithoutBraces).left(8).toUpper();
}

QString CraftFlowService::addOrder(RfqOrder order) {
    if (order.id.trimmed().isEmpty()) {
        order.id = newId(QStringLiteral("RFQ"));
    }
    order.validate();
    if (std::any_of(m_orders.cbegin(), m_orders.cend(),
                    [&order](const RfqOrder& item) { return item.id == order.id; })) {
        throw ValidationException(QStringLiteral("订单编号已经存在：%1").arg(order.id));
    }
    m_orders.push_back(order);
    m_repository.saveOrders(m_orders);
    return order.id;
}

void CraftFlowService::updateOrder(RfqOrder order) {
    order.validate();
    const auto it = std::find_if(m_orders.begin(), m_orders.end(),
                                 [&order](const RfqOrder& item) { return item.id == order.id; });
    if (it == m_orders.end()) {
        throw ValidationException(QStringLiteral("要修改的订单不存在：%1").arg(order.id));
    }
    *it = order;
    m_repository.saveOrders(m_orders);
}

void CraftFlowService::removeOrder(const QString& id) {
    const auto oldSize = m_orders.size();
    m_orders.erase(std::remove_if(m_orders.begin(), m_orders.end(),
                                  [&id](const RfqOrder& item) { return item.id == id; }),
                   m_orders.end());
    if (m_orders.size() == oldSize) {
        throw ValidationException(QStringLiteral("要删除的订单不存在：%1").arg(id));
    }
    m_quotes.erase(std::remove_if(m_quotes.begin(), m_quotes.end(),
                                  [&id](const Quotation& item) { return item.orderId == id; }),
                   m_quotes.end());
    m_milestones.erase(std::remove_if(m_milestones.begin(), m_milestones.end(),
                                      [&id](const Milestone& item) { return item.orderId == id; }),
                       m_milestones.end());
    QSet<QString> removedSessions;
    for (const ExpertSession& session : m_expertSessions) {
        if (session.projectId == id) {
            removedSessions.insert(session.id);
        }
    }
    m_expertSessions.erase(std::remove_if(m_expertSessions.begin(), m_expertSessions.end(),
                                          [&id](const ExpertSession& item) { return item.projectId == id; }),
                           m_expertSessions.end());
    m_expertMessages.erase(std::remove_if(m_expertMessages.begin(), m_expertMessages.end(),
                                          [&removedSessions](const ExpertChatMessage& item) {
                                              return removedSessions.contains(item.sessionId);
                                          }),
                           m_expertMessages.end());
    m_procurementDecisions.erase(
        std::remove_if(m_procurementDecisions.begin(), m_procurementDecisions.end(),
                       [&id](const ProcurementDecision& item) { return item.orderId == id; }),
        m_procurementDecisions.end());
    m_teamActivities.erase(
        std::remove_if(m_teamActivities.begin(), m_teamActivities.end(),
                       [&id](const TeamActivity& item) { return item.projectId == id; }),
        m_teamActivities.end());
    saveAll();
}

int CraftFlowService::clearMonthlySimulationData() {
    QSet<QString> removedOrders;
    for (const RfqOrder& order : m_orders) {
        if (order.source == QStringLiteral("月度模拟数据")) {
            removedOrders.insert(order.id);
        }
    }
    if (removedOrders.isEmpty()) {
        return 0;
    }

    QSet<QString> removedSessions;
    for (const ExpertSession& session : m_expertSessions) {
        if (removedOrders.contains(session.projectId)) {
            removedSessions.insert(session.id);
        }
    }
    m_orders.erase(std::remove_if(m_orders.begin(), m_orders.end(),
                                  [&removedOrders](const RfqOrder& item) {
                                      return removedOrders.contains(item.id);
                                  }),
                   m_orders.end());
    m_quotes.erase(std::remove_if(m_quotes.begin(), m_quotes.end(),
                                  [&removedOrders](const Quotation& item) {
                                      return removedOrders.contains(item.orderId);
                                  }),
                   m_quotes.end());
    m_milestones.erase(std::remove_if(m_milestones.begin(), m_milestones.end(),
                                      [&removedOrders](const Milestone& item) {
                                          return removedOrders.contains(item.orderId);
                                      }),
                       m_milestones.end());
    m_procurementDecisions.erase(
        std::remove_if(m_procurementDecisions.begin(), m_procurementDecisions.end(),
                       [&removedOrders](const ProcurementDecision& item) {
                           return removedOrders.contains(item.orderId);
                       }),
        m_procurementDecisions.end());
    m_teamActivities.erase(
        std::remove_if(m_teamActivities.begin(), m_teamActivities.end(),
                       [&removedOrders](const TeamActivity& item) {
                           return removedOrders.contains(item.projectId);
                       }),
        m_teamActivities.end());
    m_expertSessions.erase(
        std::remove_if(m_expertSessions.begin(), m_expertSessions.end(),
                       [&removedOrders](const ExpertSession& item) {
                           return removedOrders.contains(item.projectId);
                       }),
        m_expertSessions.end());
    m_expertMessages.erase(
        std::remove_if(m_expertMessages.begin(), m_expertMessages.end(),
                       [&removedSessions](const ExpertChatMessage& item) {
                           return removedSessions.contains(item.sessionId);
                       }),
        m_expertMessages.end());
    saveAll();
    return static_cast<int>(removedOrders.size());
}

QString CraftFlowService::addSupplier(Supplier supplier) {
    if (supplier.id.trimmed().isEmpty()) {
        supplier.id = newId(QStringLiteral("SUP"));
    }
    supplier.validate();
    if (std::any_of(m_suppliers.cbegin(), m_suppliers.cend(),
                    [&supplier](const Supplier& item) { return item.id == supplier.id; })) {
        throw ValidationException(QStringLiteral("供应商编号已经存在：%1").arg(supplier.id));
    }
    m_suppliers.push_back(supplier);
    m_repository.saveSuppliers(m_suppliers);
    return supplier.id;
}

void CraftFlowService::updateSupplier(Supplier supplier) {
    supplier.validate();
    const auto it = std::find_if(m_suppliers.begin(), m_suppliers.end(),
                                 [&supplier](const Supplier& item) { return item.id == supplier.id; });
    if (it == m_suppliers.end()) {
        throw ValidationException(QStringLiteral("要修改的供应商不存在：%1").arg(supplier.id));
    }
    *it = supplier;
    m_repository.saveSuppliers(m_suppliers);
}

void CraftFlowService::removeSupplier(const QString& id) {
    if (std::any_of(m_quotes.cbegin(), m_quotes.cend(),
                    [&id](const Quotation& quote) { return quote.supplierId == id; })) {
        throw ValidationException(QStringLiteral("该供应商仍有报价记录，不能直接删除。"));
    }
    const auto oldSize = m_suppliers.size();
    m_suppliers.erase(std::remove_if(m_suppliers.begin(), m_suppliers.end(),
                                     [&id](const Supplier& item) { return item.id == id; }),
                      m_suppliers.end());
    if (m_suppliers.size() == oldSize) {
        throw ValidationException(QStringLiteral("要删除的供应商不存在：%1").arg(id));
    }
    m_repository.saveSuppliers(m_suppliers);
}

QString CraftFlowService::addQuote(Quotation quote) {
    if (quote.id.trimmed().isEmpty()) {
        quote.id = newId(QStringLiteral("QUO"));
    }
    quote.validate();
    ensureEstablishedOrder(quote.orderId, QStringLiteral("录入供应商报价"));
    requireSupplier(quote.supplierId);
    if (std::any_of(m_quotes.cbegin(), m_quotes.cend(),
                    [&quote](const Quotation& item) { return item.id == quote.id; })) {
        throw ValidationException(QStringLiteral("报价编号已经存在：%1").arg(quote.id));
    }
    m_quotes.push_back(quote);
    m_repository.saveQuotes(m_quotes);
    return quote.id;
}

void CraftFlowService::updateQuote(Quotation quote) {
    quote.validate();
    ensureEstablishedOrder(quote.orderId, QStringLiteral("修改供应商报价"));
    requireSupplier(quote.supplierId);
    const auto it = std::find_if(m_quotes.begin(), m_quotes.end(),
                                 [&quote](const Quotation& item) { return item.id == quote.id; });
    if (it == m_quotes.end()) {
        throw ValidationException(QStringLiteral("要修改的报价不存在：%1").arg(quote.id));
    }
    *it = quote;
    m_repository.saveQuotes(m_quotes);
}

void CraftFlowService::removeQuote(const QString& id) {
    const auto oldSize = m_quotes.size();
    m_quotes.erase(std::remove_if(m_quotes.begin(), m_quotes.end(),
                                  [&id](const Quotation& item) { return item.id == id; }),
                   m_quotes.end());
    if (m_quotes.size() == oldSize) {
        throw ValidationException(QStringLiteral("要删除的报价不存在：%1").arg(id));
    }
    m_repository.saveQuotes(m_quotes);
}

void CraftFlowService::markQuoteWon(const QString& quoteId, const QString& decisionOwner) {
    const bool ownerIsMember = std::any_of(
        m_teamMembers.cbegin(), m_teamMembers.cend(),
        [&decisionOwner](const TeamMember& member) {
            return member.active && member.name == decisionOwner;
        });
    if (!ownerIsMember) {
        throw ValidationException(QStringLiteral("采购决策负责人必须是启用的内部团队成员。"));
    }
    auto selected = std::find_if(m_quotes.begin(), m_quotes.end(),
                                 [&quoteId](const Quotation& item) { return item.id == quoteId; });
    if (selected == m_quotes.end()) {
        throw ValidationException(QStringLiteral("要确认的报价不存在：%1").arg(quoteId));
    }
    ensureEstablishedOrder(selected->orderId, QStringLiteral("确认采用供应商报价"));
    selected->status = QStringLiteral("已中选");
    selected->decisionOwner = decisionOwner;
    for (Quotation& quote : m_quotes) {
        if (quote.orderId == selected->orderId && quote.id != selected->id &&
            (quote.status == QStringLiteral("已提交") || quote.status == QStringLiteral("已中选"))) {
            quote.status = QStringLiteral("未中选");
        }
    }
    for (RfqOrder& order : m_orders) {
        if (order.id == selected->orderId) {
            order.status = QStringLiteral("生产中");
            break;
        }
    }
    saveAll();
}

void CraftFlowService::rejectQuote(const QString& quoteId, const QString& decisionOwner) {
    const bool ownerIsMember = std::any_of(
        m_teamMembers.cbegin(), m_teamMembers.cend(),
        [&decisionOwner](const TeamMember& member) {
            return member.active && member.name == decisionOwner;
        });
    if (!ownerIsMember) {
        throw ValidationException(QStringLiteral("采购决策负责人必须是启用的内部团队成员。"));
    }
    auto quote = std::find_if(m_quotes.begin(), m_quotes.end(),
                              [&quoteId](const Quotation& item) { return item.id == quoteId; });
    if (quote == m_quotes.end()) {
        throw ValidationException(QStringLiteral("要处理的报价不存在：%1").arg(quoteId));
    }
    ensureEstablishedOrder(quote->orderId, QStringLiteral("登记报价决策"));
    quote->status = QStringLiteral("未采用");
    quote->decisionOwner = decisionOwner;
    m_repository.saveQuotes(m_quotes);
}

QString CraftFlowService::addMilestone(Milestone milestone) {
    if (milestone.id.trimmed().isEmpty()) {
        milestone.id = newId(QStringLiteral("MIL"));
    }
    milestone.validate();
    ensureEstablishedOrder(milestone.orderId, QStringLiteral("创建交付任务"));
    if (std::any_of(m_milestones.cbegin(), m_milestones.cend(),
                    [&milestone](const Milestone& item) { return item.id == milestone.id; })) {
        throw ValidationException(QStringLiteral("里程碑编号已经存在：%1").arg(milestone.id));
    }
    m_milestones.push_back(milestone);
    m_repository.saveMilestones(m_milestones);
    return milestone.id;
}

void CraftFlowService::updateMilestone(Milestone milestone) {
    milestone.validate();
    ensureEstablishedOrder(milestone.orderId, QStringLiteral("修改交付任务"));
    const auto it = std::find_if(m_milestones.begin(), m_milestones.end(),
                                 [&milestone](const Milestone& item) { return item.id == milestone.id; });
    if (it == m_milestones.end()) {
        throw ValidationException(QStringLiteral("要修改的里程碑不存在：%1").arg(milestone.id));
    }
    *it = milestone;
    m_repository.saveMilestones(m_milestones);
}

void CraftFlowService::removeMilestone(const QString& id) {
    const auto oldSize = m_milestones.size();
    m_milestones.erase(std::remove_if(m_milestones.begin(), m_milestones.end(),
                                      [&id](const Milestone& item) { return item.id == id; }),
                       m_milestones.end());
    if (m_milestones.size() == oldSize) {
        throw ValidationException(QStringLiteral("要删除的里程碑不存在：%1").arg(id));
    }
    m_repository.saveMilestones(m_milestones);
}

void CraftFlowService::moveMilestone(const QString& id, int delta) {
    if (delta != -1 && delta != 1) {
        throw ValidationException(QStringLiteral("任务移动方向无效。"));
    }
    const auto current = std::find_if(
        m_milestones.begin(), m_milestones.end(),
        [&id](const Milestone& item) { return item.id == id; });
    if (current == m_milestones.end()) {
        throw ValidationException(QStringLiteral("要移动的任务不存在：%1").arg(id));
    }
    const QString projectId = current->orderId;
    int otherIndex = -1;
    if (delta < 0) {
        for (int index = static_cast<int>(current - m_milestones.begin()) - 1; index >= 0; --index) {
            if (m_milestones.at(index).orderId == projectId) {
                otherIndex = index;
                break;
            }
        }
    } else {
        for (int index = static_cast<int>(current - m_milestones.begin()) + 1;
             index < static_cast<int>(m_milestones.size()); ++index) {
            if (m_milestones.at(index).orderId == projectId) {
                otherIndex = index;
                break;
            }
        }
    }
    if (otherIndex < 0) {
        throw ValidationException(QStringLiteral("任务已经位于当前项目的边界，不能再移动。"));
    }
    std::iter_swap(current, m_milestones.begin() + otherIndex);
    m_repository.saveMilestones(m_milestones);
}

QString CraftFlowService::addTeamMember(TeamMember member) {
    if (m_teamMembers.size() >= 10) {
        throw ValidationException(QStringLiteral("协作团队最多支持 10 名成员。"));
    }
    if (member.id.trimmed().isEmpty()) {
        member.id = newId(QStringLiteral("MEM"));
    }
    member.validate();
    if (std::any_of(m_teamMembers.cbegin(), m_teamMembers.cend(),
                    [&member](const TeamMember& item) { return item.id == member.id; })) {
        throw ValidationException(QStringLiteral("团队成员编号已经存在：%1").arg(member.id));
    }
    m_teamMembers.push_back(member);
    m_repository.saveTeamMembers(m_teamMembers);
    return member.id;
}

void CraftFlowService::updateTeamMember(TeamMember member) {
    member.validate();
    const auto it = std::find_if(m_teamMembers.begin(), m_teamMembers.end(),
                                 [&member](const TeamMember& item) { return item.id == member.id; });
    if (it == m_teamMembers.end()) {
        throw ValidationException(QStringLiteral("要修改的团队成员不存在：%1").arg(member.id));
    }
    if (it->active && !member.active) {
        const int activeCount = static_cast<int>(std::count_if(
            m_teamMembers.cbegin(), m_teamMembers.cend(),
            [](const TeamMember& item) { return item.active; }));
        if (activeCount <= 1) {
            throw ValidationException(QStringLiteral("不能停用团队中最后一名成员。"));
        }
    }
    *it = member;
    m_repository.saveTeamMembers(m_teamMembers);
}

void CraftFlowService::removeTeamMember(const QString& id) {
    if (m_teamMembers.size() <= 1) {
        throw ValidationException(QStringLiteral("协作团队至少需要保留一名成员。"));
    }
    const auto target = std::find_if(m_teamMembers.cbegin(), m_teamMembers.cend(),
                                     [&id](const TeamMember& item) { return item.id == id; });
    if (target == m_teamMembers.cend()) {
        throw ValidationException(QStringLiteral("要删除的团队成员不存在：%1").arg(id));
    }
    if (target->active) {
        const int activeCount = static_cast<int>(std::count_if(
            m_teamMembers.cbegin(), m_teamMembers.cend(),
            [](const TeamMember& item) { return item.active; }));
        if (activeCount <= 1) {
            throw ValidationException(QStringLiteral("不能删除团队中最后一名启用成员。"));
        }
    }
    m_teamMembers.erase(std::remove_if(m_teamMembers.begin(), m_teamMembers.end(),
                                       [&id](const TeamMember& item) { return item.id == id; }),
                        m_teamMembers.end());
    m_repository.saveTeamMembers(m_teamMembers);
}

QString CraftFlowService::addExpertSession(const QString& projectId,
                                           const QString& projectName,
                                           const QString& title,
                                           int expertDomain) {
    ExpertSession session;
    session.id = newId(QStringLiteral("SES"));
    session.projectId = projectId.trimmed();
    session.projectName = projectName.trimmed();
    session.title = title.trimmed();
    session.expertDomain = expertDomain;
    session.createdAt = QDateTime::currentDateTime();
    session.updatedAt = session.createdAt;
    session.validate();
    requireOrder(session.projectId);
    m_expertSessions.push_back(session);
    m_repository.saveExpertSessions(m_expertSessions);
    return session.id;
}

void CraftFlowService::updateExpertSession(ExpertSession session) {
    session.updatedAt = QDateTime::currentDateTime();
    session.validate();
    const auto it = std::find_if(m_expertSessions.begin(), m_expertSessions.end(),
                                 [&session](const ExpertSession& item) { return item.id == session.id; });
    if (it == m_expertSessions.end()) {
        throw ValidationException(QStringLiteral("要修改的专家会话不存在：%1").arg(session.id));
    }
    *it = session;
    m_repository.saveExpertSessions(m_expertSessions);
}

void CraftFlowService::removeExpertSession(const QString& id) {
    const auto target = std::find_if(m_expertSessions.cbegin(), m_expertSessions.cend(),
                                     [&id](const ExpertSession& item) { return item.id == id; });
    if (target == m_expertSessions.cend()) {
        throw ValidationException(QStringLiteral("要删除的专家会话不存在：%1").arg(id));
    }
    m_expertSessions.erase(std::remove_if(m_expertSessions.begin(), m_expertSessions.end(),
                                          [&id](const ExpertSession& item) { return item.id == id; }),
                           m_expertSessions.end());
    m_expertMessages.erase(std::remove_if(m_expertMessages.begin(), m_expertMessages.end(),
                                          [&id](const ExpertChatMessage& item) { return item.sessionId == id; }),
                           m_expertMessages.end());
    if (m_expertSessions.empty()) {
        const QString projectId = m_orders.empty() ? QStringLiteral("RFQ-LOCAL") : m_orders.front().id;
        const QString projectName = m_orders.empty() ? QStringLiteral("默认项目") : m_orders.front().title;
        addExpertSession(projectId, projectName, QStringLiteral("新对话"), 0);
    }
    saveAll();
}

QString CraftFlowService::addExpertMessage(ExpertChatMessage message) {
    if (message.id.trimmed().isEmpty()) {
        message.id = newId(QStringLiteral("MSG"));
    }
    if (!message.createdAt.isValid()) {
        message.createdAt = QDateTime::currentDateTime();
    }
    message.validate();
    const bool sessionExists = std::any_of(
        m_expertSessions.cbegin(), m_expertSessions.cend(),
        [&message](const ExpertSession& session) { return session.id == message.sessionId; });
    if (!sessionExists) {
        throw ValidationException(QStringLiteral("消息关联的专家会话不存在：%1").arg(message.sessionId));
    }
    m_expertMessages.push_back(message);
    m_repository.saveExpertMessages(m_expertMessages);
    return message.id;
}

std::vector<ExpertChatMessage> CraftFlowService::messagesForSession(const QString& sessionId) const {
    std::vector<ExpertChatMessage> result;
    for (const ExpertChatMessage& message : m_expertMessages) {
        if (message.sessionId == sessionId) {
            result.push_back(message);
        }
    }
    std::sort(result.begin(), result.end(), [](const ExpertChatMessage& left,
                                               const ExpertChatMessage& right) {
        return left.createdAt < right.createdAt;
    });
    return result;
}

void CraftFlowService::decideSupplierQuote(const QString& orderId, const QString& supplierId,
                                           const QString& processOwner, const QString& quoteDecision) {
    ensureEstablishedOrder(orderId, QStringLiteral("登记供应商询价决策"));
    requireSupplier(supplierId);
    const bool ownerIsMember = std::any_of(
        m_teamMembers.cbegin(), m_teamMembers.cend(),
        [&processOwner](const TeamMember& member) {
            return member.active && member.name == processOwner;
        });
    if (!ownerIsMember) {
        throw ValidationException(QStringLiteral("流程负责人必须是启用的内部团队成员。"));
    }
    auto existing = std::find_if(
        m_procurementDecisions.begin(), m_procurementDecisions.end(),
        [&orderId, &supplierId](const ProcurementDecision& item) {
            return item.orderId == orderId && item.supplierId == supplierId;
        });
    if (existing == m_procurementDecisions.end()) {
        ProcurementDecision item;
        item.id = newId(QStringLiteral("PDE"));
        item.orderId = orderId;
        item.supplierId = supplierId;
        item.processOwner = processOwner;
        item.quoteDecision = quoteDecision;
        item.updatedAt = QDateTime::currentDateTime();
        item.validate();
        m_procurementDecisions.push_back(item);
    } else {
        existing->processOwner = processOwner;
        existing->quoteDecision = quoteDecision;
        existing->updatedAt = QDateTime::currentDateTime();
        existing->validate();
    }
    m_repository.saveProcurementDecisions(m_procurementDecisions);
}

std::optional<ProcurementDecision> CraftFlowService::procurementDecisionFor(
    const QString& orderId, const QString& supplierId) const {
    const auto it = std::find_if(
        m_procurementDecisions.cbegin(), m_procurementDecisions.cend(),
        [&orderId, &supplierId](const ProcurementDecision& item) {
            return item.orderId == orderId && item.supplierId == supplierId;
        });
    return it == m_procurementDecisions.cend()
        ? std::nullopt : std::optional<ProcurementDecision>(*it);
}

QString CraftFlowService::addTeamActivity(TeamActivity activity) {
    if (activity.id.trimmed().isEmpty()) {
        activity.id = newId(QStringLiteral("ACT"));
    }
    const bool memberExists = std::any_of(
        m_teamMembers.cbegin(), m_teamMembers.cend(),
        [&activity](const TeamMember& member) { return member.name == activity.memberName; });
    if (!memberExists) {
        throw ValidationException(QStringLiteral("团队活动成员不是内部团队成员：%1").arg(activity.memberName));
    }
    activity.validate();
    m_teamActivities.push_back(activity);
    m_repository.saveTeamActivities(m_teamActivities);
    return activity.id;
}

bool CraftFlowService::sameCategory(const QString& left, const QString& right) {
    return left.trimmed().compare(right.trimmed(), Qt::CaseInsensitive) == 0 ||
           left.contains(right, Qt::CaseInsensitive) ||
           right.contains(left, Qt::CaseInsensitive);
}

double CraftFlowService::scoreSupplier(const RfqOrder& order, const Supplier& supplier) {
    double score = 0.0;
    if (sameCategory(order.category, supplier.category)) {
        score += 32.0;
    }
    if (order.quantity >= supplier.minQuantity) {
        score += 20.0;
    } else if (order.quantity >= supplier.minQuantity * 0.75) {
        score += 10.0;
    }
    const double effectiveOnTimeRate = supplier.historyOrders > 0
        ? supplier.onTimeRate : 0.75;
    score += effectiveOnTimeRate * 25.0;
    const int availableDays = std::max(0, static_cast<int>(QDate::currentDate().daysTo(order.targetDate)));
    if (supplier.leadDays <= availableDays) {
        score += 13.0;
    } else if (supplier.leadDays <= availableDays + 5) {
        score += 7.0;
    }
    if (supplier.responseHours <= 12) {
        score += 5.0;
    } else if (supplier.responseHours <= 24) {
        score += 3.0;
    }
    if (supplier.verified) {
        score += 5.0;
    }
    return std::clamp(score, 0.0, 100.0);
}

QStringList CraftFlowService::supplierReasons(const RfqOrder& order, const Supplier& supplier) {
    QStringList reasons;
    if (sameCategory(order.category, supplier.category)) {
        reasons << QStringLiteral("定制能力匹配");
    }
    if (order.quantity >= supplier.minQuantity) {
        reasons << QStringLiteral("数量满足起订量");
    } else {
        reasons << QStringLiteral("数量低于起订量，需要协商");
    }
    if (supplier.historyOrders == 0) {
        reasons << QStringLiteral("暂无历史履约记录，按中性值计算");
    } else if (supplier.onTimeRate >= 0.93) {
        reasons << QStringLiteral("历史履约稳定");
    } else if (supplier.onTimeRate < 0.85) {
        reasons << QStringLiteral("历史延期率偏高");
    }
    const int availableDays = std::max(0, static_cast<int>(QDate::currentDate().daysTo(order.targetDate)));
    if (supplier.leadDays > availableDays) {
        reasons << QStringLiteral("常规交期超出目标 %1 天").arg(supplier.leadDays - availableDays);
    }
    return reasons;
}

std::vector<SupplierRecommendation> CraftFlowService::recommendSuppliers(const RfqOrder& order) const {
    std::vector<SupplierRecommendation> result;
    result.reserve(m_suppliers.size());
    for (const Supplier& supplier : m_suppliers) {
        result.push_back({&supplier, scoreSupplier(order, supplier), supplierReasons(order, supplier)});
    }
    std::sort(result.begin(), result.end(),
              [](const SupplierRecommendation& left, const SupplierRecommendation& right) {
                  return left.score > right.score;
              });
    return result;
}

std::vector<QuoteAnalysis> CraftFlowService::analyzeQuotes(const QString& orderId,
                                                           const RiskPredictor& predictor) const {
    const RfqOrder& order = requireOrder(orderId);
    std::vector<QuoteAnalysis> result;
    for (const Quotation& quote : m_quotes) {
        if (quote.orderId != orderId) {
            continue;
        }
        const Supplier& supplier = requireSupplier(quote.supplierId);
        QuoteAnalysis analysis;
        analysis.quote = quote;
        analysis.supplierName = supplier.name;
        analysis.totalUsd = quote.totalUsd(order.quantity);
        analysis.risk = predictor.predict(order, quote, supplier);
        analysis.recommendationScore = scoreSupplier(order, supplier);
        result.push_back(std::move(analysis));
    }
    if (!result.empty()) {
        const auto costRange = std::minmax_element(
            result.cbegin(), result.cend(),
            [](const QuoteAnalysis& left, const QuoteAnalysis& right) {
                return left.totalUsd < right.totalUsd;
            });
        const auto leadRange = std::minmax_element(
            result.cbegin(), result.cend(),
            [](const QuoteAnalysis& left, const QuoteAnalysis& right) {
                return left.quote.leadDays < right.quote.leadDays;
            });
        const double minCost = costRange.first->totalUsd;
        const double maxCost = costRange.second->totalUsd;
        const int minLead = leadRange.first->quote.leadDays;
        const int maxLead = leadRange.second->quote.leadDays;
        for (QuoteAnalysis& analysis : result) {
            const double costScore = maxCost > minCost
                ? (1.0 - (analysis.totalUsd - minCost) / (maxCost - minCost)) * 100.0
                : 100.0;
            const double leadScore = maxLead > minLead
                ? (1.0 - static_cast<double>(analysis.quote.leadDays - minLead) / (maxLead - minLead)) * 100.0
                : 100.0;
            const double riskScore = (1.0 - analysis.risk.probability) * 100.0;
            const double supplierScore = analysis.recommendationScore;
            analysis.recommendationScore =
                0.42 * supplierScore + 0.28 * riskScore + 0.16 * costScore + 0.14 * leadScore;
        }
    }
    std::sort(result.begin(), result.end(),
              [](const QuoteAnalysis& left, const QuoteAnalysis& right) {
                  return left.recommendationScore > right.recommendationScore;
              });
    return result;
}

EvaluationReport CraftFlowService::evaluate(const std::vector<TrainingRecord>& records,
                                            NaiveBayesRiskPredictor& model) const {
    return DatasetEvaluator::evaluate(records, model);
}

int CraftFlowService::highRiskQuoteCount() const {
    RuleRiskPredictor predictor;
    int count = 0;
    for (const RfqOrder& order : m_orders) {
        for (const Quotation& quote : m_quotes) {
            if (quote.orderId != order.id) {
                continue;
            }
            try {
                const Supplier& supplier = requireSupplier(quote.supplierId);
                if (predictor.predict(order, quote, supplier).level == RiskLevel::High) {
                    ++count;
                }
            } catch (const CraftFlowException&) {
                continue;
            }
        }
    }
    return count;
}

} // namespace craftflow

