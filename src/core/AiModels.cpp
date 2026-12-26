#include "core/AiModels.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <random>

namespace craftflow {
namespace {

TrainingRecord recordFromParts(int leadGapDays,
                               int complexity,
                               double onTimeRate,
                               double quantityMoqRatio) {
    TrainingRecord record;
    record.leadGapDays = leadGapDays;
    record.complexity = complexity;
    record.supplierOnTimeRate = onTimeRate;
    record.quantityMoqRatio = quantityMoqRatio;
    return record;
}

double clampProbability(double value) {
    return std::clamp(value, 0.03, 0.97);
}

RiskLevel levelFromProbability(double probability) {
    if (probability >= 0.60) {
        return RiskLevel::High;
    }
    if (probability >= 0.30) {
        return RiskLevel::Medium;
    }
    return RiskLevel::Low;
}

} // namespace

QString RuleRiskPredictor::displayName() const { return QStringLiteral("透明规则基线"); }
bool RuleRiskPredictor::isReady() const { return true; }
void RuleRiskPredictor::train(const std::vector<TrainingRecord>&) {}

RiskResult RuleRiskPredictor::predict(const RfqOrder& order,
                                      const Quotation& quote,
                                      const Supplier& supplier) const {
    const int availableDays = std::max(0, static_cast<int>(QDate::currentDate().daysTo(order.targetDate)));
    const int leadGap = quote.leadDays - availableDays;
    double probability = 0.16 + 0.055 * std::max(0, leadGap);
    probability += 0.055 * (order.complexity - 1);
    const double effectiveOnTimeRate = supplier.historyOrders > 0
        ? supplier.onTimeRate : 0.75;
    probability += std::max(0.0, (0.92 - effectiveOnTimeRate) * 1.8);
    if (quote.minQuantity > order.quantity) {
        probability += 0.12;
    }
    probability = clampProbability(probability);

    RiskResult result;
    result.probability = probability;
    result.level = levelFromProbability(probability);
    result.summary = result.level == RiskLevel::High
        ? QStringLiteral("规则模型识别出明确的交付缺口，建议在授单前重新协商交期。")
        : result.level == RiskLevel::Medium
            ? QStringLiteral("存在可控的延期因素，建议提前确认生产排期。")
            : QStringLiteral("当前交期与供应商履约表现处于安全区间。");
    if (leadGap > 0) {
        result.reasons << QStringLiteral("报价交期比目标日期晚 %1 天").arg(leadGap);
    }
    if (order.complexity >= 4) {
        result.reasons << QStringLiteral("定制复杂度为 %1/5，生产波动较高").arg(order.complexity);
    }
    if (supplier.historyOrders == 0) {
        result.reasons << QStringLiteral("新供应商暂无历史履约记录，按中性值估算");
    } else if (supplier.onTimeRate < 0.90) {
        result.reasons << QStringLiteral("历史准时率为 %1%").arg(supplier.onTimeRate * 100.0, 0, 'f', 1);
    }
    if (result.reasons.isEmpty()) {
        result.reasons << QStringLiteral("交期、复杂度与历史准时率均未触发预警阈值");
    }
    return result;
}

QString NaiveBayesRiskPredictor::displayName() const { return QStringLiteral("朴素贝叶斯模型"); }
bool NaiveBayesRiskPredictor::isReady() const { return m_trained; }

std::vector<std::string> NaiveBayesRiskPredictor::features(const TrainingRecord& record) {
    const std::string lead = record.leadGapDays <= 0 ? "lead:safe"
        : record.leadGapDays <= 3 ? "lead:small"
        : record.leadGapDays <= 7 ? "lead:medium"
        : "lead:large";
    const std::string complexity = record.complexity <= 2 ? "complexity:low"
        : record.complexity <= 4 ? "complexity:medium"
        : "complexity:high";
    const std::string reliability = record.supplierOnTimeRate >= 0.93 ? "reliability:high"
        : record.supplierOnTimeRate >= 0.85 ? "reliability:medium"
        : "reliability:low";
    const std::string volume = record.quantityMoqRatio >= 2.0 ? "volume:comfortable"
        : record.quantityMoqRatio >= 1.0 ? "volume:normal"
        : "volume:below_moq";
    return {lead, complexity, reliability, volume};
}

TrainingRecord NaiveBayesRiskPredictor::toRecord(const RfqOrder& order,
                                                 const Quotation& quote,
                                                 const Supplier& supplier) {
    const int availableDays = std::max(0, static_cast<int>(QDate::currentDate().daysTo(order.targetDate)));
    const double ratio = quote.minQuantity > 0
        ? static_cast<double>(order.quantity) / quote.minQuantity
        : 0.0;
    return recordFromParts(quote.leadDays - availableDays,
                           order.complexity,
                           supplier.historyOrders > 0 ? supplier.onTimeRate : 0.75,
                           ratio);
}

void NaiveBayesRiskPredictor::train(const std::vector<TrainingRecord>& records) {
    if (records.size() < 12) {
        throw ModelException(QStringLiteral("训练数据不足：至少需要 12 条已标注事实数据。"));
    }
    m_positiveCount = 0;
    m_negativeCount = 0;
    m_featureCounts.clear();
    for (const TrainingRecord& record : records) {
        if (record.complexity < 1 || record.complexity > 5 ||
            record.supplierOnTimeRate < 0.0 || record.supplierOnTimeRate > 1.0 ||
            record.quantityMoqRatio < 0.0) {
            throw ModelException(QStringLiteral("训练记录字段越界，无法训练模型。"));
        }
        record.delayed ? ++m_positiveCount : ++m_negativeCount;
        const std::string label = record.delayed ? "1" : "0";
        for (const std::string& feature : features(record)) {
            ++m_featureCounts[label + "|" + feature];
        }
    }
    if (m_positiveCount == 0 || m_negativeCount == 0) {
        throw ModelException(QStringLiteral("训练数据必须同时包含延期和准时两类样本。"));
    }
    m_trained = true;
}

RiskResult NaiveBayesRiskPredictor::predict(const RfqOrder& order,
                                            const Quotation& quote,
                                            const Supplier& supplier) const {
    if (!m_trained) {
        throw ModelException(QStringLiteral("风险模型尚未训练，请先在智能评测室运行训练。"));
    }
    const TrainingRecord record = toRecord(order, quote, supplier);
    if (record.complexity < 1 || record.complexity > 5) {
        throw ModelException(QStringLiteral("订单复杂度越界，模型无法预测。"));
    }
    double logPositive = std::log(static_cast<double>(m_positiveCount) /
                                  (m_positiveCount + m_negativeCount));
    double logNegative = std::log(static_cast<double>(m_negativeCount) /
                                  (m_positiveCount + m_negativeCount));
    const double vocabulary = 12.0;
    for (const std::string& feature : features(record)) {
        const auto positiveIt = m_featureCounts.find("1|" + feature);
        const auto negativeIt = m_featureCounts.find("0|" + feature);
        const int positiveCount = positiveIt == m_featureCounts.end() ? 0 : positiveIt->second;
        const int negativeCount = negativeIt == m_featureCounts.end() ? 0 : negativeIt->second;
        logPositive += std::log((positiveCount + 1.0) / (m_positiveCount + vocabulary));
        logNegative += std::log((negativeCount + 1.0) / (m_negativeCount + vocabulary));
    }
    const double maxLog = std::max(logPositive, logNegative);
    const double positiveWeight = std::exp(logPositive - maxLog);
    const double negativeWeight = std::exp(logNegative - maxLog);
    const double probability = clampProbability(positiveWeight / (positiveWeight + negativeWeight));

    RiskResult result;
    result.probability = probability;
    result.level = levelFromProbability(probability);
    result.summary = result.level == RiskLevel::High
        ? QStringLiteral("统计模型判断延期概率较高，建议调整交期或准备备选供应商。")
        : result.level == RiskLevel::Medium
            ? QStringLiteral("统计模型建议持续关注排产，并提前确认关键里程碑。")
            : QStringLiteral("统计模型认为当前组合的履约风险较低。");
    result.reasons << QStringLiteral("交期缺口 %1 天").arg(record.leadGapDays);
    result.reasons << (supplier.historyOrders > 0
        ? QStringLiteral("历史准时率 %1%").arg(supplier.onTimeRate * 100.0, 0, 'f', 1)
        : QStringLiteral("暂无历史履约记录，按中性值估算"));
    result.reasons << QStringLiteral("定制复杂度 %1/5").arg(order.complexity);
    result.reasons << QStringLiteral("数量/起订量比例 %1").arg(record.quantityMoqRatio, 0, 'f', 2);
    return result;
}

EvaluationReport DatasetEvaluator::evaluate(const std::vector<TrainingRecord>& records,
                                            NaiveBayesRiskPredictor& trainedModel) {
    if (records.size() < 20) {
        throw ModelException(QStringLiteral("评测数据不足：至少需要 20 条记录。"));
    }
    std::vector<TrainingRecord> shuffled = records;
    std::mt19937 generator(20261226);
    std::shuffle(shuffled.begin(), shuffled.end(), generator);
    const std::size_t trainSize = shuffled.size() * 4 / 5;
    std::vector<TrainingRecord> trainSet(shuffled.begin(), shuffled.begin() + static_cast<std::ptrdiff_t>(trainSize));
    std::vector<TrainingRecord> testSet(shuffled.begin() + static_cast<std::ptrdiff_t>(trainSize), shuffled.end());
    if (testSet.empty()) {
        throw ModelException(QStringLiteral("切分后测试集为空，无法评测。"));
    }
    trainedModel.train(trainSet);
    RuleRiskPredictor baseline;

    EvaluationReport report;
    report.recordCount = static_cast<int>(records.size());
    report.trainCount = static_cast<int>(trainSet.size());
    report.testCount = static_cast<int>(testSet.size());
    report.ruleMetrics.modelName = baseline.displayName();
    report.bayesMetrics.modelName = trainedModel.displayName();

    auto applyMetric = [](ModelMetrics& metric, bool actual, bool predicted) {
        if (actual && predicted) {
            ++metric.truePositive;
        } else if (!actual && !predicted) {
            ++metric.trueNegative;
        } else if (!actual && predicted) {
            ++metric.falsePositive;
        } else {
            ++metric.falseNegative;
        }
    };

    for (const TrainingRecord& sample : testSet) {
        const int availableDays = 30;
        RfqOrder order;
        order.targetDate = QDate::currentDate().addDays(availableDays);
        order.complexity = sample.complexity;
        order.quantity = 1000;
        Quotation quote;
        quote.leadDays = availableDays + sample.leadGapDays;
        quote.minQuantity = std::max(1, static_cast<int>(1000.0 / std::max(0.05, sample.quantityMoqRatio)));
        Supplier supplier;
        supplier.onTimeRate = sample.supplierOnTimeRate;
        const bool rulePredicted = baseline.predict(order, quote, supplier).level == RiskLevel::High;
        const bool bayesPredicted = trainedModel.predict(order, quote, supplier).level == RiskLevel::High;
        applyMetric(report.ruleMetrics, sample.delayed, rulePredicted);
        applyMetric(report.bayesMetrics, sample.delayed, bayesPredicted);
    }
    return report;
}

} // namespace craftflow

