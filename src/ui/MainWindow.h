#pragma once

#include "core/AiModels.h"
#include "core/CraftFlowService.h"
#include "core/Models.h"

#include <QMainWindow>
#include <QVector>

class QButtonGroup;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QTableWidget;

namespace craftflow::ui {

class RankedBarsWidget;
class RiskDonutWidget;
class StatCard;
class ExpertWorkspace;

class MainWindow final : public QMainWindow {
public:
    explicit MainWindow(FileRepository repository, QWidget* parent = nullptr);

private:
    CraftFlowService m_service;
    NaiveBayesRiskPredictor m_bayesModel;
    EvaluationReport m_lastReport;
    bool m_hasReport = false;
    QString m_trainingPath;

    QStackedWidget* m_pages = nullptr;
    QLabel* m_pageTitle = nullptr;
    QLabel* m_pageSubtitle = nullptr;
    QButtonGroup* m_navigationGroup = nullptr;
    QLabel* m_storageLabel = nullptr;
    ExpertWorkspace* m_expertWorkspace = nullptr;

    QLineEdit* m_orderSearch = nullptr;
    QComboBox* m_orderStatusFilter = nullptr;
    QTableWidget* m_orderTable = nullptr;

    QLineEdit* m_supplierSearch = nullptr;
    QTableWidget* m_supplierTable = nullptr;
    QComboBox* m_supplierOrderCombo = nullptr;
    QTableWidget* m_recommendationTable = nullptr;

    QComboBox* m_quoteOrderCombo = nullptr;
    QComboBox* m_predictorCombo = nullptr;
    QTableWidget* m_quoteTable = nullptr;
    QLabel* m_quoteExplanation = nullptr;
    QTableWidget* m_milestoneTable = nullptr;
    QVector<QuoteAnalysis> m_quoteRows;

    StatCard* m_cardOrders = nullptr;
    StatCard* m_cardQuotes = nullptr;
    StatCard* m_cardRisk = nullptr;
    StatCard* m_cardMilestones = nullptr;
    RiskDonutWidget* m_riskChart = nullptr;
    RankedBarsWidget* m_rankedBars = nullptr;
    QLabel* m_aiInsight = nullptr;
    QTableWidget* m_deadlineTable = nullptr;

    StatCard* m_evalAccuracy = nullptr;
    StatCard* m_evalPrecision = nullptr;
    StatCard* m_evalRecall = nullptr;
    StatCard* m_evalF1 = nullptr;
    QLabel* m_evalDatasetInfo = nullptr;
    QTableWidget* m_evalModelTable = nullptr;
    QTableWidget* m_confusionTable = nullptr;

    void buildInterface();
    void applyTheme();
    void buildMenus();
    QWidget* buildDashboardPage();
    QWidget* buildOrdersPage();
    QWidget* buildSuppliersPage();
    QWidget* buildQuotesPage();
    QWidget* buildEvaluationPage();

    void navigate(int pageIndex);
    void refreshAll();
    void refreshOrderSelectors();
    void refreshDashboard();
    void refreshOrders();
    void refreshSuppliers();
    void refreshRecommendations();
    void refreshQuotes();
    void refreshMilestones();
    void refreshEvaluation();

    QString selectedSupplierOrderId() const;
    QString selectedQuoteOrderId() const;
    QString selectedQuoteId() const;
    QString selectedMilestoneId() const;

    void createOrder();
    void editSelectedOrder();
    void deleteSelectedOrder();
    void createSupplier();
    void editSelectedSupplier();
    void deleteSelectedSupplier();
    void createQuote();
    void editSelectedQuote();
    void deleteSelectedQuote();
    void markSelectedQuoteWon();
    void createMilestone();
    void editSelectedMilestone();
    void completeSelectedMilestone();
    void deleteSelectedMilestone();

    void runBuiltInEvaluation();
    void importEvaluationData();
    void runEvaluation(const QString& path);
    void validateStoredData();
    void openStorageDirectory();
    void showError(const QString& operation, const std::exception& error);
};

} // namespace craftflow::ui

