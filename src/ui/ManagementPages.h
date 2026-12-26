#pragma once

#include "core/CraftFlowService.h"

#include <QWidget>

#include <functional>

class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;
class QTextBrowser;

namespace craftflow::ui {

class TeamPage final : public QWidget {
public:
    explicit TeamPage(CraftFlowService& service,
                      std::function<void()> changedCallback = {},
                      QWidget* parent = nullptr);
    void reload();

private:
    CraftFlowService& m_service;
    std::function<void()> m_changedCallback;
    QTableWidget* m_table = nullptr;
    QLabel* m_capacity = nullptr;
    QPushButton* m_addButton = nullptr;

    void addMember();
    void editMember();
    void removeMember();
    void showMemberDetails();
    QString selectedId() const;
};

class DataImportPage final : public QWidget {
public:
    explicit DataImportPage(CraftFlowService& service,
                            std::function<void()> importedCallback = {},
                            QWidget* parent = nullptr);

private:
    CraftFlowService& m_service;
    std::function<void()> m_importedCallback;
    QComboBox* m_typeCombo = nullptr;
    QComboBox* m_sourceCombo = nullptr;
    QLabel* m_templateHint = nullptr;
    QTextBrowser* m_result = nullptr;

    void updateTemplateHint();
    void chooseAndImport();
};

} // namespace craftflow::ui

