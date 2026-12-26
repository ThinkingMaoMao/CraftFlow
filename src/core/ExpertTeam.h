#pragma once

#include "core/CraftFlowService.h"

#include <QVector>

#include <memory>
#include <vector>

namespace craftflow {

enum class ExpertDomain {
    Auto,
    Finance,
    Procurement,
    ProductSelection,
    Compliance,
    Coordinator
};

struct ExpertOpinion {
    QString id;
    QString expertName;
    QString role;
    QString badge;
    QString content;
};

class ExpertAdvisor {
public:
    virtual ~ExpertAdvisor() = default;
    virtual ExpertDomain domain() const = 0;
    virtual QString expertName() const = 0;
    virtual QString role() const = 0;
    virtual QString badge() const = 0;
    virtual bool canAnswer(const QString& question) const = 0;
    virtual QString analyze(const QString& question, const CraftFlowService& service) const = 0;
};

class FinanceExpert final : public ExpertAdvisor {
public:
    ExpertDomain domain() const override;
    QString expertName() const override;
    QString role() const override;
    QString badge() const override;
    bool canAnswer(const QString& question) const override;
    QString analyze(const QString& question, const CraftFlowService& service) const override;
};

class ProcurementExpert final : public ExpertAdvisor {
public:
    ExpertDomain domain() const override;
    QString expertName() const override;
    QString role() const override;
    QString badge() const override;
    bool canAnswer(const QString& question) const override;
    QString analyze(const QString& question, const CraftFlowService& service) const override;
};

class ProductSelectionExpert final : public ExpertAdvisor {
public:
    ExpertDomain domain() const override;
    QString expertName() const override;
    QString role() const override;
    QString badge() const override;
    bool canAnswer(const QString& question) const override;
    QString analyze(const QString& question, const CraftFlowService& service) const override;
};

class ComplianceExpert final : public ExpertAdvisor {
public:
    ExpertDomain domain() const override;
    QString expertName() const override;
    QString role() const override;
    QString badge() const override;
    bool canAnswer(const QString& question) const override;
    QString analyze(const QString& question, const CraftFlowService& service) const override;
};

class CoordinatorExpert final : public ExpertAdvisor {
public:
    ExpertDomain domain() const override;
    QString expertName() const override;
    QString role() const override;
    QString badge() const override;
    bool canAnswer(const QString& question) const override;
    QString analyze(const QString& question, const CraftFlowService& service) const override;
};

class ExpertTeamEngine {
public:
    ExpertTeamEngine();
    QVector<ExpertOpinion> consult(const QString& question,
                                   ExpertDomain requestedDomain,
                                   const CraftFlowService& service) const;
    QVector<ExpertOpinion> consultation(const QString& question,
                                        ExpertDomain requestedDomain,
                                        const CraftFlowService& service) const;

private:
    std::vector<std::unique_ptr<ExpertAdvisor>> m_advisors;
};

QString expertDomainLabel(ExpertDomain domain);

} // namespace craftflow

