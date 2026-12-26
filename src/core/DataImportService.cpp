#include "core/DataImportService.h"

#include <QDate>
#include <QDir>
#include <QUuid>

#include <filesystem>
#include <fstream>
#include <sstream>

namespace craftflow {

QString ImportResult::summary() const {
    QString text = QStringLiteral("读取 %1 行，成功导入 %2 行，跳过 %3 行。")
                       .arg(totalRows).arg(importedRows).arg(skippedRows);
    if (!errors.empty()) {
        text += QStringLiteral("\n\n问题：\n• ") + errors.join(QStringLiteral("\n• "));
    }
    return text;
}

QStringList DataImportService::parseCsvLine(const QString& line) {
    QStringList fields;
    QString field;
    bool quoted = false;
    for (int index = 0; index < line.size(); ++index) {
        const QChar ch = line.at(index);
        if (quoted) {
            if (ch == '"') {
                if (index + 1 < line.size() && line.at(index + 1) == '"') {
                    field += '"';
                    ++index;
                } else {
                    quoted = false;
                }
            } else {
                field += ch;
            }
        } else if (ch == '"') {
            quoted = true;
        } else if (ch == ',') {
            fields << field.trimmed();
            field.clear();
        } else {
            field += ch;
        }
    }
    fields << field.trimmed();
    return fields;
}

std::vector<QStringList> DataImportService::readCsv(const QString& path) {
    const std::filesystem::path native =
        std::filesystem::path(QDir::cleanPath(path).toStdWString());
    std::ifstream input(native, std::ios::binary);
    if (!input) {
        throw ImportException(QStringLiteral("无法打开导入文件：%1").arg(path), path);
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    if (input.bad()) {
        throw StorageException(QStringLiteral("读取导入文件失败：%1").arg(path), path);
    }
    QString content = QString::fromUtf8(buffer.str());
    if (content.startsWith(QChar(0xFEFF))) {
        content.remove(0, 1);
    }
    content.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    content.replace('\r', '\n');
    std::vector<QStringList> rows;
    for (const QString& line : content.split('\n')) {
        if (!line.trimmed().isEmpty()) {
            rows.push_back(parseCsvLine(line));
        }
    }
    if (rows.size() < 2) {
        throw ImportException(QStringLiteral("导入文件至少需要表头和一行数据。"));
    }
    return rows;
}

QString DataImportService::field(const QStringList& row,
                                 const QStringList& headers,
                                 const QString& name) {
    const int index = headers.indexOf(name, 0, Qt::CaseInsensitive);
    return index >= 0 && index < row.size() ? row.at(index) : QString();
}

ImportResult DataImportService::importProjects(const QString& path,
                                               const QString& sourceLabel,
                                               CraftFlowService& service) {
    const auto rows = readCsv(path);
    const QStringList headers = rows.front();
    const QStringList required = {
        QStringLiteral("source_record_id"), QStringLiteral("title"), QStringLiteral("buyer"),
        QStringLiteral("country"), QStringLiteral("category"), QStringLiteral("quantity"),
        QStringLiteral("unitBudget"), QStringLiteral("currency"), QStringLiteral("targetDate"),
        QStringLiteral("customization"), QStringLiteral("complexity"), QStringLiteral("owner")
    };
    for (const QString& name : required) {
        if (!headers.contains(name, Qt::CaseInsensitive)) {
            throw ImportException(QStringLiteral("项目导入模板缺少列：%1").arg(name));
        }
    }
    ImportResult result;
    result.totalRows = static_cast<int>(rows.size()) - 1;
    for (std::size_t index = 1; index < rows.size(); ++index) {
        const QStringList& row = rows[index];
        try {
            const QString sourceRecordId = field(row, headers, QStringLiteral("source_record_id"));
            const bool duplicate = !sourceRecordId.isEmpty() &&
                std::any_of(service.orders().cbegin(), service.orders().cend(),
                            [&](const RfqOrder& item) {
                                return item.sourceRecordId == sourceRecordId &&
                                       item.source == sourceLabel;
                            });
            if (duplicate) {
                ++result.skippedRows;
                result.errors << QStringLiteral("第 %1 行：询盘编号 %2 已导入，跳过")
                                         .arg(index + 1).arg(sourceRecordId);
                continue;
            }
            bool okQuantity = false;
            bool okBudget = false;
            bool okComplexity = false;
            RfqOrder order;
            order.id = QStringLiteral("IMP-") +
                       QUuid::createUuid().toString(QUuid::WithoutBraces).left(8).toUpper();
            order.sourceRecordId = sourceRecordId;
            order.title = field(row, headers, QStringLiteral("title"));
            order.buyer = field(row, headers, QStringLiteral("buyer"));
            order.country = field(row, headers, QStringLiteral("country"));
            order.category = field(row, headers, QStringLiteral("category"));
            order.quantity = field(row, headers, QStringLiteral("quantity")).toInt(&okQuantity);
            order.unitBudget = field(row, headers, QStringLiteral("unitBudget")).toDouble(&okBudget);
            order.currency = field(row, headers, QStringLiteral("currency"));
            order.targetDate = QDate::fromString(
                field(row, headers, QStringLiteral("targetDate")), Qt::ISODate);
            order.customization = field(row, headers, QStringLiteral("customization"));
            order.complexity = field(row, headers, QStringLiteral("complexity")).toInt(&okComplexity);
            order.status = field(row, headers, QStringLiteral("status"));
            if (order.status.isEmpty()) {
                order.status = QStringLiteral("待确认询盘");
            }
            order.owner = field(row, headers, QStringLiteral("owner"));
            order.notes = field(row, headers, QStringLiteral("notes"));
            order.source = sourceLabel;
            order.projectType = field(row, headers, QStringLiteral("projectType"));
            if (order.projectType.isEmpty()) {
                order.projectType = QStringLiteral("客户询盘型");
            }
            if (order.projectType != QStringLiteral("客户询盘型")) {
                throw ValidationException(QStringLiteral("课程版只导入客户询盘型项目。"));
            }
            const bool ownerIsMember = std::any_of(
                service.teamMembers().cbegin(), service.teamMembers().cend(),
                [&order](const TeamMember& member) { return member.name == order.owner; });
            if (!ownerIsMember) {
                throw ValidationException(QStringLiteral("项目负责人“%1”不是内部团队成员。")
                                              .arg(order.owner));
            }
            if (order.title.trimmed().isEmpty() || order.buyer.trimmed().isEmpty()) {
                throw ValidationException(
                    QStringLiteral("表头或字段错位：title/buyer 为空（本行读到 %1 列，表头 %2 列）。")
                        .arg(row.size()).arg(headers.size()));
            }
            if (!okQuantity || !okBudget || !okComplexity) {
                throw ValidationException(QStringLiteral("数量、预算或复杂度不是有效数字。"));
            }
            order.validate();
            service.addOrder(order);
            ++result.importedRows;
        } catch (const std::exception& error) {
            ++result.skippedRows;
            const auto* known = dynamic_cast<const CraftFlowException*>(&error);
            result.errors << QStringLiteral("第 %1 行：%2")
                                     .arg(index + 1)
                                     .arg(known ? known->userMessage() : QString::fromUtf8(error.what()));
        }
    }
    return result;
}

ImportResult DataImportService::importSuppliers(const QString& path,
                                                CraftFlowService& service) {
    const auto rows = readCsv(path);
    const QStringList headers = rows.front();
    const QStringList required = {
        QStringLiteral("name"), QStringLiteral("country"), QStringLiteral("category"),
        QStringLiteral("minQuantity"), QStringLiteral("leadDays"), QStringLiteral("historyOrders"),
        QStringLiteral("onTimeOrders"), QStringLiteral("responseHours"), QStringLiteral("baseUnitPriceUsd"),
        QStringLiteral("certification"), QStringLiteral("verified"), QStringLiteral("source")
    };
    for (const QString& name : required) {
        if (!headers.contains(name, Qt::CaseInsensitive)) {
            throw ImportException(QStringLiteral("供应商导入模板缺少列：%1").arg(name));
        }
    }
    ImportResult result;
    result.totalRows = static_cast<int>(rows.size()) - 1;
    for (std::size_t index = 1; index < rows.size(); ++index) {
        try {
            const QStringList& row = rows[index];
            const QString name = field(row, headers, QStringLiteral("name"));
            const bool duplicate = std::any_of(
                service.suppliers().cbegin(), service.suppliers().cend(),
                [&name](const Supplier& item) { return item.name.compare(name, Qt::CaseInsensitive) == 0; });
            if (duplicate) {
                ++result.skippedRows;
                result.errors << QStringLiteral("第 %1 行：供应商 %2 已存在，跳过").arg(index + 1).arg(name);
                continue;
            }
            bool okMin = false;
            bool okLead = false;
            bool okHistory = false;
            bool okOnTime = false;
            bool okResponse = false;
            bool okPrice = false;
            Supplier supplier;
            supplier.name = name;
            supplier.country = field(row, headers, QStringLiteral("country"));
            supplier.category = field(row, headers, QStringLiteral("category"));
            supplier.minQuantity = field(row, headers, QStringLiteral("minQuantity")).toInt(&okMin);
            supplier.leadDays = field(row, headers, QStringLiteral("leadDays")).toInt(&okLead);
            supplier.historyOrders = field(row, headers, QStringLiteral("historyOrders")).toInt(&okHistory);
            supplier.onTimeOrders = field(row, headers, QStringLiteral("onTimeOrders")).toInt(&okOnTime);
            supplier.onTimeRate = supplier.historyOrders > 0
                ? static_cast<double>(supplier.onTimeOrders) / supplier.historyOrders : 0.75;
            supplier.responseHours = field(row, headers, QStringLiteral("responseHours")).toInt(&okResponse);
            supplier.baseUnitPriceUsd = field(row, headers, QStringLiteral("baseUnitPriceUsd")).toDouble(&okPrice);
            supplier.certification = field(row, headers, QStringLiteral("certification"));
            supplier.verified = field(row, headers, QStringLiteral("verified")) == QStringLiteral("1");
            supplier.source = field(row, headers, QStringLiteral("source"));
            if (!okMin || !okLead || !okHistory || !okOnTime || !okResponse || !okPrice) {
                throw ValidationException(QStringLiteral("供应商数字字段格式错误。"));
            }
            supplier.validate();
            service.addSupplier(supplier);
            ++result.importedRows;
        } catch (const std::exception& error) {
            ++result.skippedRows;
            const auto* known = dynamic_cast<const CraftFlowException*>(&error);
            result.errors << QStringLiteral("第 %1 行：%2")
                                     .arg(index + 1)
                                     .arg(known ? known->userMessage() : QString::fromUtf8(error.what()));
        }
    }
    return result;
}

ImportResult DataImportService::importQuotes(const QString& path,
                                             CraftFlowService& service) {
    const auto rows = readCsv(path);
    const QStringList headers = rows.front();
    const QStringList required = {
        QStringLiteral("orderId"), QStringLiteral("supplierId"), QStringLiteral("unitPrice"),
        QStringLiteral("currency"), QStringLiteral("leadDays"), QStringLiteral("minQuantity"),
        QStringLiteral("incoterm"), QStringLiteral("validUntil"), QStringLiteral("source")
    };
    for (const QString& name : required) {
        if (!headers.contains(name, Qt::CaseInsensitive)) {
            throw ImportException(QStringLiteral("报价导入模板缺少列：%1").arg(name));
        }
    }
    ImportResult result;
    result.totalRows = static_cast<int>(rows.size()) - 1;
    for (std::size_t index = 1; index < rows.size(); ++index) {
        try {
            const QStringList& row = rows[index];
            bool okPrice = false;
            bool okLead = false;
            bool okMinimum = false;
            Quotation quote;
            quote.orderId = field(row, headers, QStringLiteral("orderId"));
            quote.supplierId = field(row, headers, QStringLiteral("supplierId"));
            quote.unitPrice = field(row, headers, QStringLiteral("unitPrice")).toDouble(&okPrice);
            quote.currency = field(row, headers, QStringLiteral("currency"));
            quote.leadDays = field(row, headers, QStringLiteral("leadDays")).toInt(&okLead);
            quote.minQuantity = field(row, headers, QStringLiteral("minQuantity")).toInt(&okMinimum);
            quote.incoterm = field(row, headers, QStringLiteral("incoterm"));
            quote.validUntil = QDate::fromString(
                field(row, headers, QStringLiteral("validUntil")), Qt::ISODate);
            quote.status = QStringLiteral("已提交");
            quote.source = field(row, headers, QStringLiteral("source"));
            if (!okPrice || !okLead || !okMinimum) {
                throw ValidationException(QStringLiteral("报价数字字段格式错误。"));
            }
            quote.validate();
            service.addQuote(quote);
            ++result.importedRows;
        } catch (const std::exception& error) {
            ++result.skippedRows;
            const auto* known = dynamic_cast<const CraftFlowException*>(&error);
            result.errors << QStringLiteral("第 %1 行：%2")
                                     .arg(index + 1)
                                     .arg(known ? known->userMessage() : QString::fromUtf8(error.what()));
        }
    }
    return result;
}

} // namespace craftflow

