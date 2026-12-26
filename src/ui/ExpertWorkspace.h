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
                             std::function<void()> createProjectCallback = {},
                             std::function<void()> changedCallback = {},
                             QWidget* parent = nullptr);
    void setActiveProject(const QString& projectId);
    void reload();

private:
    CraftFlowService& m_service;
    ExpertTeamEngine m_engine;
    QString m_activeSessionId;
    QString m_activeProjectId;
    std::function<void()> m_createProjectCallback;
    std::function<void()> m_changedCallback;
    bool m_loadingSession = false;

    QTreeWidget* m_sessionTree = nullptr;
    QLabel* m_teamButtonText = nullptr;
    QLabel* m_sessionTitle = nullptr;
    QLabel* m_sessionMeta = nullptr;
    QComboBox* m_scopeCombo = nullptr;
    QTextBrowser* m_transcript = nullptr;
    QLineEdit* m_questionEdit = nullptr;
    QPushButton* m_newConversationButton = nullptr;
    QPushButton* m_newProjectButton = nullptr;

    void buildInterface();
    void refreshSessions(const QString& preferredId = {});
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
    void appendUserMessage(const QString& content);
    void appendExpertMessage(const QString& senderName, const QString& badge,
                             const QString& role, const QString& content);
    QString activeSessionId() const;
    QString selectedProjectName() const;
};

} // namespace craftflow::ui

