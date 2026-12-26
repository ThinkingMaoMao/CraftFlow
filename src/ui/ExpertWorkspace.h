#pragma once

#include "core/ExpertTeam.h"

#include <QWidget>

#include <functional>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTextBrowser;
class QTreeWidget;

namespace craftflow::ui {

class ExpertWorkspace final : public QWidget {
public:
    explicit ExpertWorkspace(CraftFlowService& service,
                             std::function<QString()> createProjectCallback = {},
                             std::function<void()> changedCallback = {},
                             std::function<void()> returnToInboxCallback = {},
                             QWidget* parent = nullptr);
    void setActiveProject(const QString& projectId);
    QString activeProjectId() const { return m_activeProjectId; }
    void analyzeInquiry(const QString& projectId);
    void reload();

private:
    CraftFlowService& m_service;
    ExpertTeamEngine m_engine;
    QString m_activeSessionId;
    QString m_activeProjectId;
    std::function<QString()> m_createProjectCallback;
    std::function<void()> m_changedCallback;
    std::function<void()> m_returnToInboxCallback;
    bool m_loadingSession = false;

    QTreeWidget* m_sessionTree = nullptr;
    QPushButton* m_teamButton = nullptr;
    QLineEdit* m_sessionSearch = nullptr;
    QLabel* m_searchHint = nullptr;
    QLabel* m_sessionTitle = nullptr;
    QLabel* m_sessionMeta = nullptr;
    QComboBox* m_scopeCombo = nullptr;
    QTextBrowser* m_transcript = nullptr;
    QLineEdit* m_questionEdit = nullptr;
    QPushButton* m_newConversationButton = nullptr;
    QPushButton* m_newProjectButton = nullptr;

    void buildInterface();
    void refreshSessions(const QString& preferredId = {});
    void filterSessions();
    void selectSession(const QString& sessionId);
    void renderActiveSession();
    void updateExpertSelection();
    void addProject();
    void addConversation();
    void renameActiveSession();
    void deleteActiveSession();
    void deleteCurrentProject();
    void openTeamManager();
    void askExperts(const QString& question);
    void generateActionPlan();
    void appendMessage(const ExpertChatMessage& message);
    QString activeSessionId() const;
};

} // namespace craftflow::ui

