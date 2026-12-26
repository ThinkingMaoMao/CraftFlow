#pragma once

#include "core/Models.h"

#include <map>
#include <string>

namespace craftflow {

class RiskPredictor {
public:
    virtual ~RiskPredictor() = default;
    virtual QString displayName() const = 0;
    virtual bool isReady() const = 0;
    virtual void train(const std::vector<TrainingRecord>& records) = 0;
    virtual RiskResult predict(const RfqOrder& order,
                               const Quotation& quote,
                               const Supplier& supplier) const = 0;
};

class RuleRiskPredictor final : public RiskPredictor {
public:
    QString displayName() const override;
    bool isReady() const override;
    void train(const std::vector<TrainingRecord>& records) override;
    RiskResult predict(const RfqOrder& order,
                       const Quotation& quote,
                       const Supplier& supplier) const override;
};

class NaiveBayesRiskPredictor final : public RiskPredictor {
public:
    QString displayName() const override;
    bool isReady() const override;
    void train(const std::vector<TrainingRecord>& records) override;
    RiskResult predict(const RfqOrder& order,
                       const Quotation& quote,
                       const Supplier& supplier) const override;

private:
    bool m_trained = false;
    int m_positiveCount = 0;
    int m_negativeCount = 0;
    std::map<std::string, int> m_featureCounts;

    static std::vector<std::string> features(const TrainingRecord& record);
    static TrainingRecord toRecord(const RfqOrder& order,
                                   const Quotation& quote,
                                   const Supplier& supplier);
};

class DatasetEvaluator {
public:
    static EvaluationReport evaluate(const std::vector<TrainingRecord>& records,
                                     NaiveBayesRiskPredictor& trainedModel);
};

} // namespace craftflow

