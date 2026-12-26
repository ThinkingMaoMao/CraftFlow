#include "core/AiModels.h"
#include "core/CraftFlowService.h"
#include "core/DataImportService.h"
#include "core/ExpertTeam.h"
#include "infra/FileRepository.h"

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
        const QString quoteId = service.addQuote(quote);
        Milestone milestone;
        milestone.orderId = orderId;
        milestone.title = QStringLiteral("打样确认");
        milestone.dueDate = QDate::currentDate().addDays(8);
        milestone.owner = QStringLiteral("王若枫");
        milestone.partner = QStringLiteral("Test Supplier");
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

        std::cout << "All CraftFlow core tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Test failure: " << error.what() << '\n';
        return 1;
    }
}

