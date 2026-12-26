#include "core/AiModels.h"
#include "core/CraftFlowService.h"
#include "core/DataImportService.h"
#include "core/ApiInquiryService.h"
#include "core/ExpertTeam.h"
#include "core/SimulationService.h"
#include "infra/FileRepository.h"
#include "infra/AccountService.h"

#include <QDate>
#include <QTemporaryDir>

#include <iostream>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <memory>
#include <stdexcept>

using namespace craftflow;

namespace {

void expect(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename Exception, typename Function>
void expectThrows(Function function, const char* message) {
    try {
        function();
    } catch (const Exception&) {
        return;
    }
    throw std::runtime_error(message);
}

RfqOrder sampleOrder() {
    RfqOrder order;
    order.title = QStringLiteral("测试演唱会应援棒订单");
    order.buyer = QStringLiteral("Test Buyer");
    order.country = QStringLiteral("United Kingdom");
    order.category = QStringLiteral("应援棒");
    order.quantity = 600;
    order.unitBudget = 4.0;
    order.currency = QStringLiteral("USD");
    order.targetDate = QDate::currentDate().addDays(30);
    order.customization = QStringLiteral("透明灯罩、双色灯光、私模手柄和定制挂绳");
    order.complexity = 3;
    order.owner = QStringLiteral("王若枫");
    return order;
}

Supplier sampleSupplier() {
    Supplier supplier;
    supplier.name = QStringLiteral("Test Supplier");
    supplier.country = QStringLiteral("China");
    supplier.category = QStringLiteral("应援棒");
    supplier.minQuantity = 300;
    supplier.leadDays = 18;
    supplier.onTimeRate = 0.96;
    supplier.responseHours = 6;
    supplier.baseUnitPriceUsd = 2.5;
    supplier.certification = QStringLiteral("CE;RoHS");
    supplier.verified = true;
    return supplier;
}

std::vector<TrainingRecord> trainingData() {
    std::vector<TrainingRecord> data;
    for (int index = 0; index < 30; ++index) {
        data.push_back({index % 3 == 0 ? 8 : 0,
                        index % 5 + 1,
                        index % 3 == 0 ? 0.84 : 0.96,
                        index % 4 == 0 ? 0.8 : 1.4,
                        index % 3 == 0});
    }
    return data;
}

} // namespace

int main() {
    try {
        RfqOrder invalid = sampleOrder();
        invalid.quantity = -1;
        expectThrows<ValidationException>([&invalid]() { invalid.validate(); },
                                          "Negative quantity must be rejected");

        QTemporaryDir directory;
        expect(directory.isValid(), "Temporary directory must be available");
        AccountService accounts(directory.filePath(QStringLiteral("accounts.csv")));
        expect(accounts.accountCount() == 1, "Default account must be created");
        expect(accounts.authenticate(QStringLiteral("C++"), QStringLiteral("C++")),
               "Default C++ team account must authenticate");
        expect(accounts.usernameExists(QStringLiteral("C++")) &&
                   !accounts.usernameExists(QStringLiteral("missing")),
               "Username existence check must distinguish existing and missing accounts");
        expect(!accounts.authenticate(QStringLiteral("C++"), QStringLiteral("bad")),
               "Wrong password must be rejected");
        accounts.registerAccount(QStringLiteral("team2"), QStringLiteral("pass2"));
        expect(accounts.authenticate(QStringLiteral("team2"), QStringLiteral("pass2")),
               "Registered team account must authenticate");
        expectThrows<ValidationException>(
            [&accounts]() { accounts.registerAccount(QStringLiteral("123456789"), QStringLiteral("x")); },
            "Username longer than 8 characters must be rejected");
        for (int index = 3; index <= 10; ++index) {
            accounts.registerAccount(QStringLiteral("u%1").arg(index), QStringLiteral("p%1").arg(index));
        }
        expect(accounts.accountCount() == 10, "Team account capacity must be 10");
        expectThrows<ValidationException>(
            [&accounts]() { accounts.registerAccount(QStringLiteral("u11"), QStringLiteral("p11")); },
            "More than 10 team accounts must be rejected");

        FileRepository repository(directory.filePath(QStringLiteral("runtime")));
        CraftFlowService service(std::move(repository));
        service.load();

        TeamMember owner;
        owner.name = QStringLiteral("王若枫");
        owner.role = QStringLiteral("项目负责人");
        owner.specialty = QStringLiteral("采购与项目协同");
        service.addTeamMember(owner);
        const QString orderId = service.addOrder(sampleOrder());
        const QString supplierId = service.addSupplier(sampleSupplier());
        Quotation quote;
        quote.orderId = orderId;
        quote.supplierId = supplierId;
        quote.unitPrice = 2.8;
        quote.currency = QStringLiteral("USD");
        quote.leadDays = 18;
        quote.minQuantity = 300;
        quote.validUntil = QDate::currentDate().addDays(10);
        Milestone milestone;
        milestone.orderId = orderId;
        milestone.title = QStringLiteral("打样确认");
        milestone.dueDate = QDate::currentDate().addDays(8);
        milestone.owner = QStringLiteral("王若枫");
        milestone.partner = QStringLiteral("Test Supplier");
        expectThrows<ValidationException>(
            [&service, &quote]() { service.addQuote(quote); },
            "Pending inquiry must reject quotations");
        expectThrows<ValidationException>(
            [&service, &milestone]() { service.addMilestone(milestone); },
            "Pending inquiry must reject delivery milestones");
        expectThrows<ValidationException>(
            [&service, &orderId]() {
                service.decideSupplierQuote(orderId, QStringLiteral("missing"),
                                            QStringLiteral("王若枫"), QStringLiteral("需要报价"));
            },
            "Pending inquiry must reject procurement decisions");
        RfqOrder established = sampleOrder();
        established.id = orderId;
        established.status = QStringLiteral("项目立项");
        service.updateOrder(established);
        const QString quoteId = service.addQuote(quote);
        service.addMilestone(milestone);
        TeamMember collaborator;
        collaborator.name = QStringLiteral("陈凌霄");
        collaborator.role = QStringLiteral("产品与财务协同");
        collaborator.specialty = QStringLiteral("演唱会周边选品与成本分析");
        service.addTeamMember(collaborator);
        const QString sessionId = service.addExpertSession(
            orderId, QStringLiteral("测试巡演项目"), QStringLiteral("财务讨论"), 1);
        ExpertChatMessage userMessage;
        userMessage.sessionId = sessionId;
        userMessage.senderType = QStringLiteral("user");
        userMessage.senderName = QStringLiteral("测试成员");
        userMessage.badge = QStringLiteral("USER");
        userMessage.content = QStringLiteral("请分析预算");
        service.addExpertMessage(userMessage);

        FileRepository reloadedRepository(directory.filePath(QStringLiteral("runtime")));
        CraftFlowService reloaded(std::move(reloadedRepository));
        reloaded.load();
        expect(reloaded.orders().size() == 1, "Order was not persisted");
        expect(reloaded.suppliers().size() == 1, "Supplier was not persisted");
        expect(reloaded.quotes().size() == 1 && reloaded.quotes().front().id == quoteId,
               "Quote was not persisted");
        expect(reloaded.milestones().size() == 1, "Milestone was not persisted");
        expect(reloaded.teamMembers().size() == 3, "Team members were not persisted");
        expect(reloaded.expertSessions().size() == 1, "Expert sessions were not persisted");
        expect(reloaded.expertMessages().size() == 1, "Expert chat messages were not persisted");

        const QString importPath = directory.filePath(QStringLiteral("alibaba_inquiry.csv"));
        std::ofstream importFile(std::filesystem::path(importPath.toStdWString()));
        importFile << "source_record_id,title,buyer,country,category,quantity,unitBudget,currency,targetDate,customization,complexity,owner,status,notes\n";
        importFile << "ALI-DEMO-900,英国客户应援棒询盘,Demo Events,United Kingdom,应援棒,800,7.50,USD,2027-04-01,透明灯罩与蓝白灯光,3,王若枫,待报价,课程导入测试\n";
        importFile.close();
        const ImportResult importResult = DataImportService::importProjects(
            importPath, QStringLiteral("阿里国际站导入"), reloaded);
        if (importResult.importedRows != 1 || reloaded.orders().size() != 2) {
            throw std::runtime_error(importResult.summary().toStdString());
        }
        const auto imported = std::find_if(reloaded.orders().cbegin(), reloaded.orders().cend(),
                                           [](const RfqOrder& item) {
                                               return item.sourceRecordId == QStringLiteral("ALI-DEMO-900");
                                           });
        expect(imported != reloaded.orders().cend() && imported->source == QStringLiteral("阿里国际站导入"),
               "Imported project lost source provenance");

        ExpertTeamEngine engine;
        const QVector<ExpertOpinion> opinions = engine.consult(
            QStringLiteral("请分析财务、采购和版权合规风险"), ExpertDomain::Auto, reloaded);
        expect(opinions.size() >= 2, "Expert team must return multiple expert opinions");
        expect(opinions.last().badge == QStringLiteral("PMO"),
               "Coordinator must summarize the expert consultation");

        const auto records = trainingData();
        std::vector<std::unique_ptr<RiskPredictor>> predictors;
        predictors.push_back(std::make_unique<RuleRiskPredictor>());
        auto bayes = std::make_unique<NaiveBayesRiskPredictor>();
        bayes->train(records);
        predictors.push_back(std::move(bayes));
        for (const auto& predictor : predictors) {
            expect(predictor->isReady(), "Every configured predictor must be ready");
            const RiskResult result = predictor->predict(reloaded.orders().front(),
                                                         reloaded.quotes().front(),
                                                         reloaded.suppliers().front());
            expect(result.probability >= 0.0 && result.probability <= 1.0,
                   "Risk probability must be bounded");
            expect(!result.reasons.isEmpty(), "Risk result must include an explanation");
        }

        TrainingRecord outOfRange;
        outOfRange.complexity = 99;
        outOfRange.supplierOnTimeRate = 0.9;
        outOfRange.quantityMoqRatio = 1.0;
        outOfRange.delayed = true;
        auto invalidSet = records;
        invalidSet.push_back(outOfRange);
        expectThrows<ModelException>([&]() { NaiveBayesRiskPredictor model; model.train(invalidSet); },
                                     "Out-of-range model feature must throw");

        NaiveBayesRiskPredictor evaluationModel;
        const EvaluationReport report = DatasetEvaluator::evaluate(records, evaluationModel);
        expect(report.testCount > 0 && report.recordCount == 30, "Evaluation split is invalid");
        expect(evaluationModel.isReady(), "Evaluated model must remain trained");

        const int beforeApiSimulation = static_cast<int>(reloaded.orders().size());
        const ApiSyncResult apiResult = ApiInquiryService::simulateInquiry(reloaded);
        expect(apiResult.imported.importedRows == 1 &&
                   reloaded.orders().size() == beforeApiSimulation + 1,
               "Simulated realtime API inquiry was not imported");
        expect(reloaded.orders().back().source.contains(QStringLiteral("API连接")) &&
                   reloaded.orders().back().status == QStringLiteral("待确认询盘"),
               "API inquiry must enter pending inquiry with source label");

        const int beforeMonthlyOrders = static_cast<int>(reloaded.orders().size());
        const int beforeMonthlyQuotes = static_cast<int>(reloaded.quotes().size());
        const int beforeMonthlyMilestones = static_cast<int>(reloaded.milestones().size());
        const int beforeMonthlyActivities = static_cast<int>(reloaded.teamActivities().size());
        const SimulationReport firstSimulation = SimulationService::runOneMonth(reloaded);
        expect(firstSimulation.replacedProjects == 0 &&
                   firstSimulation.newInquiries == 4 && firstSimulation.analyzedInquiries == 3 &&
                   firstSimulation.confirmedProjects == 2,
               "Monthly simulation did not produce the expected inquiry and project mix");
        expect(firstSimulation.quotations > 0 && firstSimulation.tasks > 0 &&
                   firstSimulation.activities > 0,
               "Monthly simulation did not generate procurement, delivery and team records");
        expect(static_cast<int>(reloaded.orders().size()) == beforeMonthlyOrders + 4 &&
                   static_cast<int>(reloaded.quotes().size()) ==
                       beforeMonthlyQuotes + firstSimulation.quotations &&
                   static_cast<int>(reloaded.milestones().size()) ==
                       beforeMonthlyMilestones + firstSimulation.tasks &&
                   static_cast<int>(reloaded.teamActivities().size()) ==
                       beforeMonthlyActivities + firstSimulation.activities,
               "Monthly simulation totals do not match service state");

        const SimulationReport secondSimulation = SimulationService::runOneMonth(reloaded);
        expect(secondSimulation.replacedProjects == 4,
               "A new monthly simulation must replace the previous four simulated projects");
        expect(static_cast<int>(reloaded.orders().size()) == beforeMonthlyOrders + 4 &&
                   static_cast<int>(reloaded.quotes().size()) ==
                       beforeMonthlyQuotes + secondSimulation.quotations &&
                   static_cast<int>(reloaded.milestones().size()) ==
                       beforeMonthlyMilestones + secondSimulation.tasks &&
                   static_cast<int>(reloaded.teamActivities().size()) ==
                       beforeMonthlyActivities + secondSimulation.activities,
               "Repeated monthly simulation accumulated stale projects or related records");
        const int simulatedProjectCount = static_cast<int>(std::count_if(
            reloaded.orders().cbegin(), reloaded.orders().cend(), [](const RfqOrder& order) {
                return order.source == QStringLiteral("月度模拟数据");
            }));
        expect(simulatedProjectCount == 4,
               "Only the latest monthly simulation batch may remain");
        FileRepository simulatedRepository(directory.filePath(QStringLiteral("runtime")));
        CraftFlowService simulatedReload(std::move(simulatedRepository));
        simulatedReload.load();
        expect(simulatedReload.orders().size() == reloaded.orders().size() &&
                   simulatedReload.quotes().size() == reloaded.quotes().size() &&
                   simulatedReload.milestones().size() == reloaded.milestones().size() &&
                   simulatedReload.teamActivities().size() == reloaded.teamActivities().size() &&
                   simulatedReload.procurementDecisions().size() ==
                       reloaded.procurementDecisions().size(),
               "Monthly simulation changes were not persisted");

        std::cout << "All CraftFlow core tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Test failure: " << error.what() << '\n';
        return 1;
    }
}

