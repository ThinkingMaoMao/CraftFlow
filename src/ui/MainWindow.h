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
class QTextBrowser;

namespace craftflow::ui {

class RankedBarsWidget;
class RiskDonutWidget;
class StatCard;
class ExpertWorkspace;
class TeamPage;
class DataImportPage;
class ClickSoundPlayer;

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
    TeamPage* m_teamPage = nullptr;
    DataImportPage* m_importPage = nullptr;
    QComboBox* m_projectCombo = nullptr;
    QLabel* m_projectContextLabel = nullptr;
    QPushButton* m_projectSearchButton = nullptr;
    QPushButton* m_refreshButton = nullptr;
    QString m_activeProjectId;
    int m_uiFontSize = 13;
    int m_glassOpacity = 86;
    ClickSoundPlayer* m_soundPlayer = nullptr;

    QLineEdit* m_orderSearch = nullptr;
    QComboBox* m_orderStatusFilter = nullptr;
    QTableWidget* m_orderTable = nullptr;
    QTextBrowser* m_inquiryDetail = nullptr;
    QLabel* m_inquiryDetailTitle = nullptr;
    QLabel* m_inquiryOwnerLabel = nullptr;
    QPushButton* m_chooseInquiryOwnerButton = nullptr;
    QPushButton* m_aiInquiryButton = nullptr;
    QPushButton* m_confirmInquiryButton = nullptr;
    QPushButton* m_openProjectButton = nullptr;

    QLineEdit* m_supplierSearch = nullptr;
    QTableWidget* m_supplierTable = nullptr;
    QComboBox* m_supplierOrderCombo = nullptr;
    QTableWidget* m_recommendationTable = nullptr;
    QLabel* m_procurementAnalysis = nullptr;
    QTextBrowser* m_candidateAnalysis = nullptr;
    QComboBox* m_candidateOwnerCombo = nullptr;
    QPushButton* m_requireQuoteButton = nullptr;
    QPushButton* m_noQuoteButton = nullptr;
    QString m_selectedCandidateSupplierId;

    QComboBox* m_quoteOrderCombo = nullptr;
    QLabel* m_quoteProjectLabel = nullptr;
    QComboBox* m_predictorCombo = nullptr;
    QTableWidget* m_quoteTable = nullptr;
    QLabel* m_quoteExplanation = nullptr;
    QTableWidget* m_milestoneTable = nullptr;
    QLineEdit* m_deliverySearch = nullptr;
    QTableWidget* m_deliveryProjectTable = nullptr;
    QLabel* m_deliveryProjectHint = nullptr;
    QPushButton* m_deliveryEditProjectButton = nullptr;
    QPushButton* m_deliveryCompleteProjectButton = nullptr;
    QTableWidget* m_deliveryTable = nullptr;
    QTextBrowser* m_deliverySummary = nullptr;
    QVector<QuoteAnalysis> m_quoteRows;

    StatCard* m_cardOrders = nullptr;
    StatCard* m_cardQuotes = nullptr;
    StatCard* m_cardRisk = nullptr;
    StatCard* m_cardMilestones = nullptr;
    RiskDonutWidget* m_riskChart = nullptr;
    RankedBarsWidget* m_rankedBars = nullptr;
    QLabel* m_aiInsight = nullptr;
    QTableWidget* m_deadlineTable = nullptr;
    QTableWidget* m_portfolioTable = nullptr;

    StatCard* m_evalAccuracy = nullptr;
    StatCard* m_evalPrecision = nullptr;
    StatCard* m_evalRecall = nullptr;
    StatCard* m_evalF1 = nullptr;
    QLabel* m_evalDatasetInfo = nullptr;
    QTableWidget* m_evalModelTable = nullptr;
    QTableWidget* m_confusionTable = nullptr;

    void buildInterface();
    void applyTheme();
    void setUiFontSize(int pixelSize);
    void setGlassOpacity(int opacityPercent);
    void buildMenus();
    QWidget* buildDashboardPage();
    QWidget* buildOrdersPage();
    QWidget* buildSuppliersPage();
    QWidget* buildQuotesPage();
    QWidget* buildDeliveryPage();
    QWidget* buildEvaluationPage();
    QWidget* buildUiSettingsPage();
    QWidget* buildMenuPage();

    void navigate(int pageIndex);
    void refreshAll();
    void refreshProjectContext();
    void refreshOrderSelectors();
    void refreshDashboard();
    void refreshOrders();
    void refreshInquiryDetail(const QString& id);
    void refreshSuppliers();
    void refreshRecommendations();
    void refreshCandidateAnalysis();
    void decideCandidateQuote(bool requireQuote);
    void refreshQuotes();
    void refreshMilestones();
    void refreshDeliveryProjects();
    void refreshDelivery();
    void selectDeliveryProject(const QString& id);
    void refreshEvaluation();

    QString selectedSupplierOrderId() const;
    QString selectedQuoteOrderId() const;
    QString selectedQuoteId() const;
    QString selectedMilestoneId() const;
    QString selectedDeliveryId() const;

    void createOrder();
    QString choosePendingInquiryForAi();
    void confirmSelectedInquiry();
    void analyzeSelectedInquiryWithAi();
    void chooseInquiryOwner();
    void openSelectedProjectDelivery();
    void editSelectedOrder();
    void deleteSelectedOrder();
    void createSupplier();
    void editSelectedSupplier();
    void deleteSelectedSupplier();
    void showSelectedSupplierDetails();
    void createQuote();
    void editSelectedQuote();
    void deleteSelectedQuote();
    void markSelectedQuoteWon();
    void rejectSelectedQuote();
    QString chooseProcurementDecisionOwner();
    void createMilestone();
    void editSelectedMilestone();
    void completeSelectedMilestone();
    void deleteSelectedMilestone();
    void createDeliveryTask();
    void editSelectedDeliveryTask();
    void completeSelectedDeliveryTask();
    void markSelectedDeliveryTaskIncomplete();
    void moveSelectedDeliveryTask(int delta);
    void deleteSelectedDeliveryTask();
    void editActiveProjectFromDelivery();
    void completeActiveProject();

    void runBuiltInEvaluation();
    void runMonthlySimulation();
    void importEvaluationData();
    void runEvaluation(const QString& path);
    void validateStoredData();
    void openStorageDirectory();
    void showError(const QString& operation, const std::exception& error);
};

} // namespace craftflow::ui

