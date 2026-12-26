#pragma once

#include "core/ExpertTeam.h"

#include <QDialog>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class QTextBrowser;

namespace craftflow::ui {

class ExpertDialog final : public QDialog {
public:
    explicit ExpertDialog(CraftFlowService& service, QWidget* parent = nullptr);

private:
    CraftFlowService& m_service;
    ExpertTeamEngine m_engine;

    QTableWidget* m_memberTable = nullptr;
    QLabel* m_capacityLabel = nullptr;
    QTextBrowser* m_transcript = nullptr;
    QComboBox* m_scopeCombo = nullptr;
    QLineEdit* m_questionEdit = nullptr;
    QPushButton* m_addMemberButton = nullptr;

    void buildInterface();
    void refreshMembers();
    void askExperts(const QString& question);
    void appendUserMessage(const QString& question);
    void appendExpertOpinion(const ExpertOpinion& opinion);
    QString selectedMemberId() const;
    void addMember();
    void editSelectedMember();
    void deleteSelectedMember();
};

} // namespace craftflow::ui

