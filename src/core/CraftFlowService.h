#pragma once

#include "core/AiModels.h"
#include "core/Models.h"
#include "infra/FileRepository.h"

#include <QString>

#include <vector>
#include <optional>

namespace craftflow {

class CraftFlowService {
public:
    explicit CraftFlowService(FileRepository repository);

    void load();
    void saveAll() const;
    void validateData() const;

    const std::vector<RfqOrder>& orders() const;
    const std::vector<Supplier>& suppliers() const;
    const std::vector<Quotation>& quotes() const;
    const std::vector<Milestone>& milestones() const;
    const std::vector<TeamMember>& teamMembers() const;
    const std::vector<ExpertSession>& expertSessions() const;
    const std::vector<ExpertChatMessage>& expertMessages() const;
    const std::vector<ProcurementDecision>& procurementDecisions() const;
    const std::vector<TeamActivity>& teamActivities() const;
    QString dataDirectory() const;
    std::vector<TrainingRecord> loadTrainingRecords(const QString& path = {}) const;

    const RfqOrder& requireOrder(const QString& id) const;
    const Supplier& requireSupplier(const QString& id) const;

    QString addOrder(RfqOrder order);
    void updateOrder(RfqOrder order);
    void removeOrder(const QString& id);
    int clearMonthlySimulationData();
    QString addSupplier(Supplier supplier);
    void updateSupplier(Supplier supplier);
    void removeSupplier(const QString& id);
    QString addQuote(Quotation quote);
    void updateQuote(Quotation quote);
    void removeQuote(const QString& id);
    void markQuoteWon(const QString& quoteId, const QString& decisionOwner);
    void rejectQuote(const QString& quoteId, const QString& decisionOwner);
    QString addMilestone(Milestone milestone);
    void updateMilestone(Milestone milestone);
    void removeMilestone(const QString& id);
    void moveMilestone(const QString& id, int delta);
    QString addTeamMember(TeamMember member);
    void updateTeamMember(TeamMember member);
    void removeTeamMember(const QString& id);
    QString addExpertSession(const QString& projectId, const QString& projectName,
                             const QString& title, int expertDomain);
    void updateExpertSession(ExpertSession session);
    void removeExpertSession(const QString& id);
    QString addExpertMessage(ExpertChatMessage message);
    std::vector<ExpertChatMessage> messagesForSession(const QString& sessionId) const;
    void decideSupplierQuote(const QString& orderId, const QString& supplierId,
                             const QString& processOwner, const QString& quoteDecision);
    std::optional<ProcurementDecision> procurementDecisionFor(const QString& orderId,
                                                              const QString& supplierId) const;
    QString addTeamActivity(TeamActivity activity);

    std::vector<SupplierRecommendation> recommendSuppliers(const RfqOrder& order) const;
    std::vector<QuoteAnalysis> analyzeQuotes(const QString& orderId,
                                             const RiskPredictor& predictor) const;
    EvaluationReport evaluate(const std::vector<TrainingRecord>& records,
                              NaiveBayesRiskPredictor& model) const;
    int highRiskQuoteCount() const;

private:
    void ensureEstablishedOrder(const QString& orderId, const QString& action) const;
    FileRepository m_repository;
    std::vector<RfqOrder> m_orders;
    std::vector<Supplier> m_suppliers;
    std::vector<Quotation> m_quotes;
    std::vector<Milestone> m_milestones;
    std::vector<TeamMember> m_teamMembers;
    std::vector<ExpertSession> m_expertSessions;
    std::vector<ExpertChatMessage> m_expertMessages;
    std::vector<ProcurementDecision> m_procurementDecisions;
    std::vector<TeamActivity> m_teamActivities;

    static QString newId(const QString& prefix);
    static bool sameCategory(const QString& left, const QString& right);
    static double scoreSupplier(const RfqOrder& order, const Supplier& supplier);
    static QStringList supplierReasons(const RfqOrder& order, const Supplier& supplier);
};

} // namespace craftflow

