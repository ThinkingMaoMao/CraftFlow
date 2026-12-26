#include "core/SimulationService.h"

#include <QRandomGenerator>

#include <chrono>
#include <cmath>
#include <random>

namespace craftflow {
namespace {

QString pickMember(const std::vector<TeamMember>& members,
                   const QString& roleKeyword,
                   const QString& fallback) {
    for (const TeamMember& member : members) {
        if (member.active &&
            (member.role.contains(roleKeyword) || member.specialty.contains(roleKeyword))) {
            return member.name;
        }
    }
    return fallback;
}

void addActivity(CraftFlowService& service,
                 const QDate& date,
                 const QString& member,
                 const RfqOrder& project,
                 const QString& type,
                 const QString& title,
                 const QString& detail,
                 const QString& result,
                 SimulationReport& report) {
    TeamActivity activity;
    activity.activityDate = date;
    activity.memberName = member;
    activity.projectId = project.id;
    activity.projectTitle = project.title;
    activity.actionType = type;
    activity.title = title;
    activity.detail = detail;
    activity.result = result;
    service.addTeamActivity(activity);
    ++report.activities;
}

} // namespace

SimulationReport SimulationService::runOneMonth(CraftFlowService& service) {
    std::random_device device;
    const quint64 seed =
        (static_cast<quint64>(std::chrono::high_resolution_clock::now().time_since_epoch().count()) << 1) ^
        static_cast<quint64>(device());
    QRandomGenerator random(seed);

    const QDate today = QDate::currentDate();
    const QDate monthStart(today.year(), today.month(), 1);
    const int maxDayIndex = std::max(0, today.day() - 1);
    const QString batchId = QStringLiteral("SIM-%1-%2")
                                .arg(today.toString(QStringLiteral("yyyyMMdd")))
                                .arg(random.bounded(1000, 10000));
    auto dayAt = [&](int preferredOffset) {
        return monthStart.addDays(std::min(maxDayIndex, preferredOffset));
    };

    const std::vector<TeamMember> activeMembers = [&]() {
        std::vector<TeamMember> result;
        for (const TeamMember& member : service.teamMembers()) {
            if (member.active) result.push_back(member);
        }
        return result;
    }();
    if (activeMembers.empty()) {
        throw ValidationException(QStringLiteral("月度模拟至少需要一名启用的内部团队成员。"));
    }
    const QStringList countries = {QStringLiteral("英国"), QStringLiteral("美国"),
                                   QStringLiteral("加拿大"), QStringLiteral("德国"),
                                   QStringLiteral("法国"), QStringLiteral("澳大利亚")};
    const QStringList buyers = {QStringLiteral("Northlight Events"), QStringLiteral("Maple Fan Studio"),
                                QStringLiteral("Aurora Party Ltd"), QStringLiteral("Stage Bloom"),
                                QStringLiteral("Bright Night Events"), QStringLiteral("Lumen Fan Media")};
    struct ProductTemplate {
        QString category;
        QString spec;
        double minBudget;
        double maxBudget;
        int minQty;
        int maxQty;
    };
    const QVector<ProductTemplate> products = {
        {QStringLiteral("应援棒"),
         QStringLiteral("透明灯罩；定制灯效；私模手柄；挂绳；需确认 CE/RoHS/EN71"),
         7.0, 11.0, 500, 1800},
        {QStringLiteral("照片小卡"),
         QStringLiteral("350g 艺术卡纸；双面印刷；镭射覆膜；需确认原创插画授权"),
         0.45, 0.85, 2000, 8000},
        {QStringLiteral("派对用品"),
         QStringLiteral("主题纸帽、气球、手幅、贴纸；需确认 EN71 和商标要求"),
         4.0, 8.0, 400, 1800},
        {QStringLiteral("应援礼盒"),
         QStringLiteral("磁吸礼盒；小卡保护套；LED 挂件；定制内托；需确认授权链"),
         10.0, 16.0, 300, 1000}
    };

    SimulationReport report;
    report.batchId = batchId;
    report.simulatedDate = today;
    report.newInquiries = 4;
    report.analyzedInquiries = 3;
    report.confirmedProjects = 0;
    report.replacedProjects = service.clearMonthlySimulationData();

    for (int scenario = 0; scenario < 4; ++scenario) {
        const ProductTemplate& product = products.at(random.bounded(products.size()));
        const QString country = countries.at(random.bounded(countries.size()));
        const QString buyer = buyers.at(random.bounded(buyers.size()));
        const int quantity = product.minQty +
            static_cast<int>(random.bounded(static_cast<quint32>(product.maxQty - product.minQty + 1)));
        const double budget = product.minBudget +
            random.generateDouble() * (product.maxBudget - product.minBudget);
        const QString owner = activeMembers.at(random.bounded(static_cast<quint32>(activeMembers.size()))).name;
        const QString procurementOwner = pickMember(activeMembers, QStringLiteral("采购"), owner);
        const QString complianceOwner = pickMember(activeMembers, QStringLiteral("合规"), owner);
        const QString deliveryOwner = pickMember(activeMembers, QStringLiteral("交付"), owner);

        RfqOrder order;
        order.title = QStringLiteral("月度模拟·%1 #%2").arg(product.category).arg(batchId.right(4));
        order.projectType = QStringLiteral("客户询盘型");
        order.buyer = buyer;
        order.country = country;
        order.category = product.category;
        order.quantity = quantity;
        order.unitBudget = std::round(budget * 100.0) / 100.0;
        order.currency = QStringLiteral("USD");
        order.targetDate = today.addDays(30 + random.bounded(20));
        order.customization = product.spec;
        order.complexity = 2 + random.bounded(3);
        order.status = QStringLiteral("待确认询盘");
        order.owner = owner;
        order.source = QStringLiteral("月度模拟数据");
        order.sourceRecordId = batchId + QStringLiteral("-INQ-%1").arg(scenario + 1);
        order.notes = QStringLiteral("由课程月度模拟自动生成；所有客户、企业和交易均为虚构。");
        const QString orderId = service.addOrder(order);
        RfqOrder savedOrder = service.requireOrder(orderId);
        addActivity(service, dayAt(scenario * 3), owner, savedOrder,
                    QStringLiteral("询盘接收"), QStringLiteral("接收客户询盘"),
                    QStringLiteral("%1 的 %2 询盘，目标预算 %3 USD")
                        .arg(country, product.category).arg(savedOrder.unitBudget, 0, 'f', 2),
                    QStringLiteral("进入待确认询盘"), report);

        if (scenario == 0) {
            continue;
        }

        const QString sessionId = service.addExpertSession(
            savedOrder.id, savedOrder.title, QStringLiteral("月度模拟·询盘分析"), 0);
        ExpertChatMessage question;
        question.sessionId = sessionId;
        question.senderType = QStringLiteral("user");
        question.senderName = owner;
        question.badge = QStringLiteral("USER");
        question.content = QStringLiteral("请分析这条客户询盘是否可接，并给出产品、采购、财务和合规建议。");
        question.createdAt = QDateTime(dayAt(scenario * 3 + 1), QTime(9, 30));
        service.addExpertMessage(question);
        const QString advice = scenario == 3
            ? QStringLiteral("【AI评估：建议补充后再接】缺少正式认证文件或授权链，先向客户补充索取资料。")
            : QStringLiteral("【AI评估：建议接】采购、预算、交期和供应商能力未发现关键缺口。");
        ExpertChatMessage decision;
        decision.sessionId = sessionId;
        decision.senderType = QStringLiteral("coordinator");
        decision.senderName = QStringLiteral("项目协调员");
        decision.badge = QStringLiteral("DEC");
        decision.content = advice;
        decision.createdAt = QDateTime(dayAt(scenario * 3 + 1), QTime(11, 15));
        service.addExpertMessage(decision);
        savedOrder.aiAssessment = scenario == 3 ? QStringLiteral("建议补充后再接") : QStringLiteral("建议接");
        savedOrder.aiAssessmentReason = scenario == 3
            ? QStringLiteral("认证文件或授权链需要补充") : QStringLiteral("产品、预算和交期基本可行");
        service.updateOrder(savedOrder);
        addActivity(service, dayAt(scenario * 3 + 1), owner, savedOrder,
                    QStringLiteral("AI评估"), QStringLiteral("完成询盘可接性评估"),
                    savedOrder.aiAssessmentReason, savedOrder.aiAssessment, report);

        if (scenario == 3) {
            continue;
        }

        savedOrder.status = QStringLiteral("供应商开发");
        service.updateOrder(savedOrder);
        ++report.confirmedProjects;
        addActivity(service, dayAt(scenario * 3 + 2), owner, savedOrder,
                    QStringLiteral("项目立项"), QStringLiteral("确认询盘并创建出口项目"),
                    QStringLiteral("正式转为客户询盘型项目"), QStringLiteral("已立项"), report);

        auto recommendations = service.recommendSuppliers(savedOrder);
        if (recommendations.empty()) {
            continue;
        }
        const int candidateCount = std::min(2, static_cast<int>(recommendations.size()));
        QStringList createdQuotes;
        for (int candidateIndex = 0; candidateIndex < candidateCount; ++candidateIndex) {
            const Supplier& supplier = *recommendations.at(candidateIndex).supplier;
            service.decideSupplierQuote(savedOrder.id, supplier.id, procurementOwner,
                                        QStringLiteral("需要报价"));
            addActivity(service, dayAt(scenario * 3 + 3), procurementOwner, savedOrder,
                        QStringLiteral("供应商与采购"), QStringLiteral("要求供应商报价"),
                        QStringLiteral("供应商：%1；匹配分：%2")
                            .arg(supplier.name).arg(recommendations.at(candidateIndex).score, 0, 'f', 1),
                        QStringLiteral("需要报价"), report);

            Quotation quote;
            quote.orderId = savedOrder.id;
            quote.supplierId = supplier.id;
            quote.unitPrice = std::round(supplier.baseUnitPriceUsd *
                                         (0.92 + random.generateDouble() * 0.18) * 100.0) / 100.0;
            quote.currency = QStringLiteral("USD");
            quote.leadDays = supplier.leadDays + random.bounded(-2, 5);
            quote.minQuantity = supplier.minQuantity;
            quote.incoterm = candidateIndex == 0 ? QStringLiteral("FOB") : QStringLiteral("CIF");
            quote.validUntil = today.addDays(10 + random.bounded(10));
            quote.status = QStringLiteral("已提交");
            quote.source = QStringLiteral("月度模拟数据");
            const QString quoteId = service.addQuote(quote);
            createdQuotes << quoteId;
            ++report.quotations;
            addActivity(service, dayAt(scenario * 3 + 4), procurementOwner, savedOrder,
                        QStringLiteral("报价与成本"), QStringLiteral("收到并录入供应商正式报价"),
                        QStringLiteral("%1：单价 USD %2，交期 %3 天")
                            .arg(supplier.name).arg(quote.unitPrice, 0, 'f', 2).arg(quote.leadDays),
                        quoteId, report);
        }

        if (scenario == 1 && !createdQuotes.isEmpty()) {
            service.markQuoteWon(createdQuotes.front(), procurementOwner);
            savedOrder = service.requireOrder(orderId);
            addActivity(service, dayAt(scenario * 3 + 5), procurementOwner, savedOrder,
                        QStringLiteral("采购决策"), QStringLiteral("流程负责人采用供应商报价"),
                        QStringLiteral("采用报价：%1").arg(createdQuotes.front()),
                        QStringLiteral("已采用"), report);
            report.primaryProjectId = orderId;
            struct TaskTemplate {
                QString title;
                QString owner;
                QString status;
                QString partner;
                int dueOffset;
            };
            const QVector<TaskTemplate> tasks = {
                {QStringLiteral("核对认证、版权和产品规格"), complianceOwner, QStringLiteral("已完成"),
                 QStringLiteral("示例检测机构"), 5},
                {QStringLiteral("确认打样方案和样品"), deliveryOwner, QStringLiteral("进行中"),
                 recommendations.front().supplier->name, 9},
                {QStringLiteral("跟进生产排期和首件确认"), deliveryOwner, QStringLiteral("待开始"),
                 recommendations.front().supplier->name, 14},
                {QStringLiteral("执行出货前质量检查"), complianceOwner, QStringLiteral("待开始"),
                 QStringLiteral("验货协作方"), 19}
            };
            for (const TaskTemplate& task : tasks) {
                Milestone milestone;
                milestone.orderId = savedOrder.id;
                milestone.title = task.title;
                milestone.dueDate = monthStart.addDays(std::min(maxDayIndex, task.dueOffset));
                milestone.status = task.status;
                milestone.owner = task.owner;
                milestone.source = QStringLiteral("月度模拟数据");
                milestone.partner = task.partner;
                service.addMilestone(milestone);
                ++report.tasks;
                addActivity(service, milestone.dueDate, task.owner, savedOrder,
                            QStringLiteral("交付任务"), task.title,
                            QStringLiteral("外部协作方：%1").arg(task.partner),
                            task.status, report);
            }
        } else if (scenario == 2) {
            savedOrder.status = QStringLiteral("报价比较");
            service.updateOrder(savedOrder);
            Milestone supplierTask;
            supplierTask.orderId = savedOrder.id;
            supplierTask.title = QStringLiteral("审核候选供应商并收集正式报价");
            supplierTask.dueDate = dayAt(scenario * 3 + 4);
            supplierTask.status = QStringLiteral("进行中");
            supplierTask.owner = procurementOwner;
            supplierTask.source = QStringLiteral("月度模拟数据");
            supplierTask.partner = recommendations.front().supplier->name;
            service.addMilestone(supplierTask);
            ++report.tasks;
            addActivity(service, supplierTask.dueDate, procurementOwner, savedOrder,
                        QStringLiteral("交付任务"), supplierTask.title,
                        QStringLiteral("已收到 %1 条报价，等待流程负责人比较").arg(createdQuotes.size()),
                        QStringLiteral("进行中"), report);
            if (report.primaryProjectId.isEmpty()) {
                report.primaryProjectId = orderId;
            }
        }
    }

    return report;
}

} // namespace craftflow

