#include "core/ApiInquiryService.h"

#include <QDate>
#include <QEventLoop>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRandomGenerator>
#include <QTime>
#include <QTimer>
#include <QUuid>

#include <algorithm>

namespace craftflow {
namespace {

RfqOrder inquiryFromJson(const QJsonObject& object,
                         const QString& source,
                         const CraftFlowService& service) {
    RfqOrder order;
    const auto text = [&object](const char* key) {
        return object.value(QString::fromUtf8(key)).toString().trimmed();
    };
    order.sourceRecordId = text("source_record_id");
    order.title = text("title");
    order.buyer = text("buyer");
    order.country = text("country");
    order.category = text("category");
    order.quantity = object.value(QStringLiteral("quantity")).toInt();
    order.unitBudget = object.value(QStringLiteral("unitBudget")).toDouble();
    order.currency = text("currency");
    order.targetDate = QDate::fromString(text("targetDate"), Qt::ISODate);
    order.customization = text("customization");
    order.complexity = object.value(QStringLiteral("complexity")).toInt(3);
    order.status = QStringLiteral("待确认询盘");
    order.notes = text("notes");
    order.projectType = QStringLiteral("客户询盘型");
    order.source = source;
    order.owner = text("owner");
    if (order.owner.isEmpty()) {
        for (const TeamMember& member : service.teamMembers()) {
            if (member.active) {
                order.owner = member.name;
                break;
            }
        }
    }
    if (order.sourceRecordId.isEmpty()) {
        order.sourceRecordId = QStringLiteral("API-%1")
                                   .arg(QUuid::createUuid().toString(QUuid::WithoutBraces).left(8));
    }
    order.validate();
    return order;
}

} // namespace

ApiSyncResult ApiInquiryService::simulateInquiry(CraftFlowService& service) {
    ApiSyncResult result;
    result.simulated = true;
    const QStringList categories = {QStringLiteral("应援棒"), QStringLiteral("照片小卡"),
                                    QStringLiteral("派对用品"), QStringLiteral("应援礼盒")};
    const QStringList countries = {QStringLiteral("英国"), QStringLiteral("美国"),
                                   QStringLiteral("加拿大"), QStringLiteral("德国")};
    const int index = QRandomGenerator::global()->bounded(categories.size());
    RfqOrder order;
    order.sourceRecordId = QStringLiteral("MOCK-API-%1")
                               .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMddHHmmsszzz")));
    order.title = QStringLiteral("API实时模拟·%1询盘").arg(categories.at(index));
    order.buyer = QStringLiteral("API Demo Buyer");
    order.country = countries.at(QRandomGenerator::global()->bounded(countries.size()));
    order.category = categories.at(index);
    order.quantity = 300 + QRandomGenerator::global()->bounded(1200);
    order.unitBudget = order.category == QStringLiteral("照片小卡") ? 0.65 : 6.50;
    order.currency = QStringLiteral("USD");
    order.targetDate = QDate::currentDate().addDays(35);
    order.customization = order.category == QStringLiteral("应援棒")
        ? QStringLiteral("透明灯罩；蓝白灯效；定制手柄；需确认 CE/RoHS/EN71")
        : order.category == QStringLiteral("照片小卡")
            ? QStringLiteral("双面印刷；镭射覆膜；需确认原创授权")
            : QStringLiteral("定制造型、包装和合规标签");
    order.complexity = 3;
    order.status = QStringLiteral("待确认询盘");
    order.projectType = QStringLiteral("客户询盘型");
    order.source = QStringLiteral("API连接（课程模拟）");
    order.notes = QStringLiteral("用于演示实时 API 询盘接入，所有内容均为虚构。");
    for (const TeamMember& member : service.teamMembers()) {
        if (member.active) {
            order.owner = member.name;
            break;
        }
    }
    service.addOrder(order);
    result.imported.totalRows = 1;
    result.imported.importedRows = 1;
    result.message = QStringLiteral("模拟 API 已返回 1 条新询盘，并进入待确认询盘。");

    TeamActivity activity;
    activity.activityDate = QDate::currentDate();
    activity.memberName = order.owner;
    activity.projectId = order.id;
    activity.projectTitle = order.title;
    activity.actionType = QStringLiteral("API接入");
    activity.title = QStringLiteral("接收实时 API 询盘");
    activity.detail = QStringLiteral("%1 · %2 · %3").arg(order.buyer, order.country, order.category);
    activity.result = QStringLiteral("待确认询盘");
    service.addTeamActivity(activity);
    return result;
}

ApiSyncResult ApiInquiryService::fetchInquiries(const QUrl& url,
                                                const QString& token,
                                                CraftFlowService& service) {
    if (url.scheme() == QStringLiteral("mock")) {
        return simulateInquiry(service);
    }
    if (!url.isValid() ||
        (url.scheme() != QStringLiteral("https") && url.scheme() != QStringLiteral("http"))) {
        throw ValidationException(QStringLiteral("API 地址必须是有效的 http/https URL，或 mock://alibaba-inquiries。"));
    }
    if (url.scheme() == QStringLiteral("http") &&
        url.host() != QStringLiteral("localhost") && url.host() != QStringLiteral("127.0.0.1")) {
        throw ValidationException(QStringLiteral("真实 API 必须使用 HTTPS；仅本机 localhost 调试允许 HTTP。"));
    }

    QNetworkRequest request(url);
    request.setRawHeader("Accept", "application/json");
    request.setRawHeader("User-Agent", "CraftFlow-Course-API/1.0");
    if (!token.trimmed().isEmpty()) {
        request.setRawHeader("Authorization", QByteArray("Bearer ") + token.trimmed().toUtf8());
    }
    request.setTransferTimeout(15000);

    QNetworkAccessManager manager;
    QEventLoop loop;
    QTimer timeoutTimer;
    timeoutTimer.setSingleShot(true);
    QNetworkReply* reply = manager.get(request);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QObject::connect(&timeoutTimer, &QTimer::timeout, &loop, &QEventLoop::quit);
    timeoutTimer.start(16000);
    loop.exec();
    if (!timeoutTimer.isActive()) {
        reply->abort();
    }
    timeoutTimer.stop();
    if (reply->error() != QNetworkReply::NoError) {
        const QString error = reply->errorString();
        reply->deleteLater();
        throw ImportException(QStringLiteral("调用询盘 API 失败：%1").arg(error));
    }
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray body = reply->readAll();
    reply->deleteLater();
    if (status < 200 || status >= 300) {
        throw ImportException(QStringLiteral("询盘 API 返回 HTTP %1。").arg(status));
    }
    if (body.size() > 2 * 1024 * 1024) {
        throw ImportException(QStringLiteral("API 响应超过 2 MB，为防止内存异常已拒绝处理。"));
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(body, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        throw ImportException(QStringLiteral("API 响应不是合法 JSON：%1").arg(parseError.errorString()));
    }
    QJsonArray items;
    if (document.isArray()) {
        items = document.array();
    } else if (document.isObject()) {
        const QJsonObject root = document.object();
        if (root.value(QStringLiteral("inquiries")).isArray()) {
            items = root.value(QStringLiteral("inquiries")).toArray();
        } else if (root.value(QStringLiteral("data")).isArray()) {
            items = root.value(QStringLiteral("data")).toArray();
        }
    }
    if (items.isEmpty()) {
        throw ImportException(QStringLiteral("API 响应中没有 inquiries 数组或 data 数组。"));
    }

    ApiSyncResult result;
    result.imported.totalRows = items.size();
    result.message = QStringLiteral("API 请求成功，正在校验并导入询盘。");
    for (int index = 0; index < items.size(); ++index) {
        try {
            if (!items.at(index).isObject()) {
                throw ValidationException(QStringLiteral("第 %1 条不是 JSON 对象。").arg(index + 1));
            }
            RfqOrder order = inquiryFromJson(items.at(index).toObject(),
                                              QStringLiteral("API连接"), service);
            const bool duplicate = std::any_of(
                service.orders().cbegin(), service.orders().cend(),
                [&order](const RfqOrder& existing) {
                    return existing.sourceRecordId == order.sourceRecordId &&
                           existing.source == order.source;
                });
            if (duplicate) {
                ++result.imported.skippedRows;
                result.imported.errors << QStringLiteral("第 %1 条：询盘编号 %2 已存在，跳过")
                                                   .arg(index + 1).arg(order.sourceRecordId);
                continue;
            }
            const QString orderId = service.addOrder(order);
            ++result.imported.importedRows;
            TeamActivity activity;
            activity.activityDate = QDate::currentDate();
            activity.memberName = order.owner;
            activity.projectId = orderId;
            activity.projectTitle = order.title;
            activity.actionType = QStringLiteral("API接入");
            activity.title = QStringLiteral("通过 API 接收客户询盘");
            activity.detail = QStringLiteral("%1 · %2 · %3")
                                  .arg(order.buyer, order.country, order.category);
            activity.result = QStringLiteral("待确认询盘");
            service.addTeamActivity(activity);
        } catch (const std::exception& error) {
            ++result.imported.skippedRows;
            result.imported.errors << QStringLiteral("第 %1 条：%2")
                                               .arg(index + 1).arg(QString::fromUtf8(error.what()));
        }
    }
    return result;
}

} // namespace craftflow

