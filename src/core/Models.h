#pragma once

#include <QDate>
#include <QDateTime>
#include <QString>
#include <QStringList>

#include <stdexcept>
#include <vector>

namespace craftflow {

class CraftFlowException : public std::runtime_error {
public:
    explicit CraftFlowException(const QString& message, const QString& context = {});
    QString userMessage() const;
    QString context() const;

private:
    QString m_message;
    QString m_context;
};

class ValidationException final : public CraftFlowException {
public:
    using CraftFlowException::CraftFlowException;
};

class StorageException final : public CraftFlowException {
public:
    using CraftFlowException::CraftFlowException;
};

class ImportException final : public CraftFlowException {
public:
    using CraftFlowException::CraftFlowException;
};

class ModelException final : public CraftFlowException {
public:
    using CraftFlowException::CraftFlowException;
};

struct CurrencyConverter {
    static double toUsd(double amount, const QString& currency);
    static double fromUsd(double amountUsd, const QString& currency);
    static QString normalize(const QString& currency);
};

struct RfqOrder {
    QString id;
    QString title;
    QString buyer;
    QString country;
    QString category;
    int quantity = 0;
    double unitBudget = 0.0;
    QString currency = QStringLiteral("USD");
    QDate targetDate;
    QString customization;
    int complexity = 1;
    QString status = QStringLiteral("待确认询盘");
    QString projectType = QStringLiteral("客户询盘型");
    QString owner = QStringLiteral("待分配");
    QString source = QStringLiteral("用户录入");
    QString sourceRecordId;
    QString aiAssessment;
    QString aiAssessmentReason;
    QString notes;

    void validate() const;
};

struct Supplier {
    QString id;
    QString name;
    QString country;
    QString category;
    int minQuantity = 0;
    int leadDays = 0;
    int historyOrders = 0;
    int onTimeOrders = 0;
    double onTimeRate = 0.0;
    int responseHours = 0;
    double baseUnitPriceUsd = 0.0;
    QString certification;
    bool verified = false;
    QString source = QStringLiteral("用户录入");

    void validate() const;
};

struct Quotation {
    QString id;
    QString orderId;
    QString supplierId;
    double unitPrice = 0.0;
    QString currency = QStringLiteral("USD");
    int leadDays = 0;
    int minQuantity = 0;
    QString incoterm = QStringLiteral("FOB");
    QDate validUntil;
    QString status = QStringLiteral("已提交");
    QString source = QStringLiteral("用户录入");
    QString decisionOwner;

    double totalUsd(int orderQuantity) const;
    void validate() const;
};

struct Milestone {
    QString id;
    QString orderId;
    QString title;
    QDate dueDate;
    QString status = QStringLiteral("待开始");
    QString owner;
    QString source = QStringLiteral("人工创建");
    QString partner;

    void validate() const;
};

struct ProcurementDecision {
    QString id;
    QString orderId;
    QString supplierId;
    QString processOwner;
    QString quoteDecision = QStringLiteral("待确认");
    QDateTime updatedAt;

    void validate() const;
};

struct TeamActivity {
    QString id;
    QDate activityDate;
    QString memberName;
    QString projectId;
    QString projectTitle;
    QString actionType;
    QString title;
    QString detail;
    QString result;

    void validate() const;
};

struct TeamMember {
    QString id;
    QString name;
    QString role;
    QString specialty;
    bool active = true;

    void validate() const;
};

struct ExpertSession {
    QString id;
    QString projectId;
    QString projectName;
    QString title;
    int expertDomain = 0;
    QDateTime createdAt;
    QDateTime updatedAt;

    void validate() const;
};

struct ExpertChatMessage {
    QString id;
    QString sessionId;
    QString senderType;
    QString senderName;
    QString badge;
    QString content;
    QDateTime createdAt;

    void validate() const;
};

enum class RiskLevel { Low, Medium, High };

struct RiskResult {
    double probability = 0.0;
    RiskLevel level = RiskLevel::Low;
    QString summary;
    QStringList reasons;
};

struct SupplierRecommendation {
    const Supplier* supplier = nullptr;
    double score = 0.0;
    QStringList reasons;
};

struct QuoteAnalysis {
    Quotation quote;
    QString supplierName;
    double totalUsd = 0.0;
    RiskResult risk;
    double recommendationScore = 0.0;
};

struct TrainingRecord {
    int leadGapDays = 0;
    int complexity = 1;
    double supplierOnTimeRate = 0.0;
    double quantityMoqRatio = 1.0;
    bool delayed = false;
};

struct ModelMetrics {
    QString modelName;
    int truePositive = 0;
    int trueNegative = 0;
    int falsePositive = 0;
    int falseNegative = 0;

    int correct() const;
    int total() const;
    double accuracy() const;
    double precision() const;
    double recall() const;
    double f1() const;
};

struct EvaluationReport {
    int recordCount = 0;
    int trainCount = 0;
    int testCount = 0;
    ModelMetrics ruleMetrics;
    ModelMetrics bayesMetrics;
};

QString riskLevelText(RiskLevel level);
QString money(double value, const QString& currency = QStringLiteral("USD"));

} // namespace craftflow

