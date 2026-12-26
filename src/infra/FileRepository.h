#pragma once

#include "core/Models.h"

#include <QString>

#include <vector>

namespace craftflow {

class FileRepository {
public:
    FileRepository(QString dataDirectory, QString seedDirectory = {});

    void seedIfMissing();
    QString dataDirectory() const;
    QString filePath(const QString& fileName) const;

    std::vector<RfqOrder> loadOrders() const;
    std::vector<Supplier> loadSuppliers() const;
    std::vector<Quotation> loadQuotes() const;
    std::vector<Milestone> loadMilestones() const;
    std::vector<TeamMember> loadTeamMembers() const;
    std::vector<ExpertSession> loadExpertSessions() const;
    std::vector<ExpertChatMessage> loadExpertMessages() const;
    std::vector<ProcurementDecision> loadProcurementDecisions() const;
    std::vector<TeamActivity> loadTeamActivities() const;
    std::vector<TrainingRecord> loadTrainingRecords(const QString& path = {}) const;

    void saveOrders(const std::vector<RfqOrder>& orders) const;
    void saveSuppliers(const std::vector<Supplier>& suppliers) const;
    void saveQuotes(const std::vector<Quotation>& quotes) const;
    void saveMilestones(const std::vector<Milestone>& milestones) const;
    void saveTeamMembers(const std::vector<TeamMember>& members) const;
    void saveExpertSessions(const std::vector<ExpertSession>& sessions) const;
    void saveExpertMessages(const std::vector<ExpertChatMessage>& messages) const;
    void saveProcurementDecisions(const std::vector<ProcurementDecision>& decisions) const;
    void saveTeamActivities(const std::vector<TeamActivity>& activities) const;

private:
    QString m_dataDirectory;
    QString m_seedDirectory;

    std::vector<QStringList> readRows(const QString& path, int columns) const;
    void writeRows(const QString& path, const QStringList& header,
                   const std::vector<QStringList>& rows) const;
    static QStringList encodeRow(const QStringList& fields);
    static std::vector<QStringList> parseCsv(const QString& content, const QString& path);
};

} // namespace craftflow

