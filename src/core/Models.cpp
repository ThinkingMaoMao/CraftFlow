#include "core/Models.h"

#include <QLocale>

#include <algorithm>
#include <cmath>

namespace craftflow {

CraftFlowException::CraftFlowException(const QString& message, const QString& context)
    : std::runtime_error(message.toUtf8().constData()), m_message(message), m_context(context) {}

QString CraftFlowException::userMessage() const { return m_message; }
QString CraftFlowException::context() const { return m_context; }

QString CurrencyConverter::normalize(const QString& currency) {
    const QString value = currency.trimmed().toUpper();
    if (value != QStringLiteral("USD") && value != QStringLiteral("CNY") && value != QStringLiteral("EUR")) {
        throw ValidationException(QStringLiteral("不支持的币种：%1。当前仅支持 USD、CNY、EUR。").arg(currency));
    }
    return value;
}

double CurrencyConverter::toUsd(double amount, const QString& currency) {
    const QString normalized = normalize(currency);
    if (!std::isfinite(amount) || amount < 0.0) {
        throw ValidationException(QStringLiteral("金额必须是大于或等于 0 的有限数字。"));
    }
    // The first version uses fixed, transparent demo exchange-rate snapshots.
    if (normalized == QStringLiteral("CNY")) {
        return amount / 7.20;
    }
    if (normalized == QStringLiteral("EUR")) {
        return amount * 1.08;
    }
    return amount;
}

double CurrencyConverter::fromUsd(double amountUsd, const QString& currency) {
    if (!std::isfinite(amountUsd) || amountUsd < 0.0) {
        throw ValidationException(QStringLiteral("USD 金额必须是大于或等于 0 的有限数字。"));
    }
    const QString normalized = normalize(currency);
    if (normalized == QStringLiteral("CNY")) {
        return amountUsd * 7.20;
    }
    if (normalized == QStringLiteral("EUR")) {
        return amountUsd / 1.08;
    }
    return amountUsd;
}

void RfqOrder::validate() const {
    if (id.trimmed().isEmpty() || title.trimmed().isEmpty() || buyer.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("订单编号、项目名称和采购方不能为空。"));
    }
    if (country.trimmed().isEmpty() || category.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("目的国家和定制品类不能为空。"));
    }
    if (quantity <= 0 || quantity > 10000000) {
        throw ValidationException(QStringLiteral("订单数量必须在 1 到 10,000,000 之间。"));
    }
    if (!std::isfinite(unitBudget) || unitBudget < 0.0) {
        throw ValidationException(QStringLiteral("单位预算不能是负数。"));
    }
    CurrencyConverter::normalize(currency);
    if (!targetDate.isValid()) {
        throw ValidationException(QStringLiteral("目标交付日期无效。"));
    }
    if (complexity < 1 || complexity > 5) {
        throw ValidationException(QStringLiteral("定制复杂度必须在 1 到 5 之间。"));
    }
    if (customization.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("请填写定制规格。"));
    }
    if (owner.trimmed().isEmpty() || source.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("订单必须填写负责人和数据来源。"));
    }
    if (projectType != QStringLiteral("客户询盘型")) {
        throw ValidationException(QStringLiteral("课程版只支持客户询盘型项目，收到：%1").arg(projectType));
    }
}

void Supplier::validate() const {
    if (id.trimmed().isEmpty() || name.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("供应商标识和名称不能为空。"));
    }
    if (minQuantity <= 0 || leadDays <= 0 || responseHours <= 0) {
        throw ValidationException(QStringLiteral("供应商起订量、交期和响应时间必须大于 0。"));
    }
    if (onTimeRate < 0.0 || onTimeRate > 1.0) {
        throw ValidationException(QStringLiteral("供应商准时率必须在 0 到 1 之间。"));
    }
    if (historyOrders < 0 || onTimeOrders < 0 || onTimeOrders > historyOrders) {
        throw ValidationException(QStringLiteral("历史按时交付订单数必须在 0 到历史已完成订单数之间。"));
    }
    if (baseUnitPriceUsd < 0.0 || !std::isfinite(baseUnitPriceUsd)) {
        throw ValidationException(QStringLiteral("供应商参考单价无效。"));
    }
    if (source.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("供应商必须填写数据来源。"));
    }
}

double Quotation::totalUsd(int orderQuantity) const {
    return CurrencyConverter::toUsd(unitPrice * static_cast<double>(orderQuantity), currency);
}

void Quotation::validate() const {
    if (id.trimmed().isEmpty() || orderId.trimmed().isEmpty() || supplierId.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("报价必须关联有效的订单和供应商。"));
    }
    if (!std::isfinite(unitPrice) || unitPrice <= 0.0) {
        throw ValidationException(QStringLiteral("报价单价必须大于 0。"));
    }
    CurrencyConverter::normalize(currency);
    if (leadDays <= 0 || leadDays > 3650) {
        throw ValidationException(QStringLiteral("报价交期必须在 1 到 3650 天之间。"));
    }
    if (minQuantity <= 0) {
        throw ValidationException(QStringLiteral("报价起订量必须大于 0。"));
    }
    if (!validUntil.isValid()) {
        throw ValidationException(QStringLiteral("报价有效期无效。"));
    }
    if (incoterm.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("请选择贸易术语。"));
    }
    if (source.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("报价必须填写数据来源。"));
    }
    if ((status == QStringLiteral("已中选") || status == QStringLiteral("未采用")) &&
        decisionOwner.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("采用或不采用报价时必须记录流程负责人。"));
    }
}

void Milestone::validate() const {
    if (id.trimmed().isEmpty() || orderId.trimmed().isEmpty() || title.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("里程碑编号、订单和名称不能为空。"));
    }
    if (!dueDate.isValid()) {
        throw ValidationException(QStringLiteral("里程碑日期无效。"));
    }
    if (owner.trimmed().isEmpty() || source.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("里程碑必须填写负责人和任务来源。"));
    }
}

void ProcurementDecision::validate() const {
    if (id.trimmed().isEmpty() || orderId.trimmed().isEmpty() || supplierId.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("采购决策必须关联项目、供应商和编号。"));
    }
    if (processOwner.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("采购决策必须记录内部流程负责人。"));
    }
    if (quoteDecision != QStringLiteral("待确认") &&
        quoteDecision != QStringLiteral("需要报价") &&
        quoteDecision != QStringLiteral("不报价")) {
        throw ValidationException(QStringLiteral("未知的供应商报价决策：%1").arg(quoteDecision));
    }
    if (!updatedAt.isValid()) {
        throw ValidationException(QStringLiteral("采购决策更新时间无效。"));
    }
}

void TeamActivity::validate() const {
    if (id.trimmed().isEmpty() || memberName.trimmed().isEmpty() ||
        actionType.trimmed().isEmpty() || title.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("团队活动必须包含编号、成员、动作类型和标题。"));
    }
    if (!activityDate.isValid()) {
        throw ValidationException(QStringLiteral("团队活动日期无效。"));
    }
}

void TeamMember::validate() const {
    if (id.trimmed().isEmpty() || name.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("团队成员编号和姓名不能为空。"));
    }
    if (role.trimmed().isEmpty() || specialty.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("团队成员的角色和负责方向不能为空。"));
    }
    if (name.size() > 40 || role.size() > 50 || specialty.size() > 100) {
        throw ValidationException(QStringLiteral("团队成员字段长度超出允许范围。"));
    }
}

void ExpertSession::validate() const {
    if (id.trimmed().isEmpty() || projectId.trimmed().isEmpty() ||
        projectName.trimmed().isEmpty() || title.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("专家会话编号、项目名称和对话标题不能为空。"));
    }
    if (expertDomain < 0 || expertDomain > 5) {
        throw ValidationException(QStringLiteral("专家会话的专家类型越界：%1").arg(expertDomain));
    }
    if (!createdAt.isValid() || !updatedAt.isValid()) {
        throw ValidationException(QStringLiteral("专家会话时间无效。"));
    }
}

void ExpertChatMessage::validate() const {
    if (id.trimmed().isEmpty() || sessionId.trimmed().isEmpty() || senderName.trimmed().isEmpty() ||
        badge.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("专家消息的编号、会话、发送者或徽标不能为空。"));
    }
    if (senderType != QStringLiteral("user") && senderType != QStringLiteral("expert") &&
        senderType != QStringLiteral("coordinator")) {
        throw ValidationException(QStringLiteral("未知的专家消息类型：%1").arg(senderType));
    }
    if (content.trimmed().isEmpty()) {
        throw ValidationException(QStringLiteral("专家消息内容不能为空。"));
    }
    if (!createdAt.isValid()) {
        throw ValidationException(QStringLiteral("专家消息时间无效。"));
    }
}

int ModelMetrics::correct() const { return truePositive + trueNegative; }
int ModelMetrics::total() const { return truePositive + trueNegative + falsePositive + falseNegative; }
double ModelMetrics::accuracy() const { return total() ? static_cast<double>(correct()) / total() : 0.0; }
double ModelMetrics::precision() const {
    const int denominator = truePositive + falsePositive;
    return denominator ? static_cast<double>(truePositive) / denominator : 0.0;
}
double ModelMetrics::recall() const {
    const int denominator = truePositive + falseNegative;
    return denominator ? static_cast<double>(truePositive) / denominator : 0.0;
}
double ModelMetrics::f1() const {
    const double p = precision();
    const double r = recall();
    return (p + r) > 0.0 ? 2.0 * p * r / (p + r) : 0.0;
}

QString riskLevelText(RiskLevel level) {
    switch (level) {
    case RiskLevel::High:
        return QStringLiteral("高风险");
    case RiskLevel::Medium:
        return QStringLiteral("中风险");
    case RiskLevel::Low:
        return QStringLiteral("低风险");
    }
    return QStringLiteral("未知");
}

QString money(double value, const QString& currency) {
    QLocale locale(QLocale::English, QLocale::UnitedStates);
    return QStringLiteral("%1 %2").arg(currency).arg(locale.toString(value, 'f', 2));
}

} // namespace craftflow

