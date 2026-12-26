#include "infra/FileRepository.h"

#include <QDate>
#include <QDir>
#include <QFileInfo>

#include <filesystem>
#include <fstream>
#include <sstream>

namespace craftflow {
namespace {

std::filesystem::path nativePath(const QString& path) {
    return std::filesystem::path(QDir::cleanPath(path).toStdWString());
}

QString pathText(const std::filesystem::path& path) {
    return QString::fromStdWString(path.wstring());
}

QString valueOrEmpty(const QStringList& row, int index) {
    if (index < 0 || index >= row.size()) {
        throw ImportException(QStringLiteral("字段索引越界：%1").arg(index));
    }
    return row.at(index).trimmed();
}

int parseInt(const QString& value, const QString& field, int line) {
    bool ok = false;
    const int result = value.toInt(&ok);
    if (!ok) {
        throw ImportException(QStringLiteral("第 %1 行的 %2 不是有效整数：%3").arg(line).arg(field, value));
    }
    return result;
}

double parseDouble(const QString& value, const QString& field, int line) {
    bool ok = false;
    const double result = value.toDouble(&ok);
    if (!ok) {
        throw ImportException(QStringLiteral("第 %1 行的 %2 不是有效数字：%3").arg(line).arg(field, value));
    }
    return result;
}

QDate parseDate(const QString& value, const QString& field, int line) {
    const QDate result = QDate::fromString(value, Qt::ISODate);
    if (!result.isValid()) {
        throw ImportException(QStringLiteral("第 %1 行的 %2 不是有效日期：%3").arg(line).arg(field, value));
    }
    return result;
}

} // namespace

FileRepository::FileRepository(QString dataDirectory, QString seedDirectory)
    : m_dataDirectory(std::move(dataDirectory)), m_seedDirectory(std::move(seedDirectory)) {}

QString FileRepository::dataDirectory() const { return m_dataDirectory; }

QString FileRepository::filePath(const QString& fileName) const {
    return QDir(m_dataDirectory).filePath(fileName);
}

void FileRepository::seedIfMissing() {
    try {
        std::filesystem::create_directories(nativePath(m_dataDirectory));
        if (m_seedDirectory.isEmpty()) {
            return;
        }
        const QStringList names = {
            QStringLiteral("orders.csv"),
            QStringLiteral("suppliers.csv"),
            QStringLiteral("quotes.csv"),
            QStringLiteral("milestones.csv"),
            QStringLiteral("team_members.csv"),
            QStringLiteral("expert_sessions.csv"),
            QStringLiteral("expert_messages.csv"),
            QStringLiteral("procurement_decisions.csv"),
            QStringLiteral("team_activities.csv"),
            QStringLiteral("risk_training.csv")
        };
        for (const QString& name : names) {
            const QString destination = filePath(name);
            if (std::filesystem::exists(nativePath(destination))) {
                continue;
            }
            const QString source = QDir(m_seedDirectory).filePath(name);
            if (!std::filesystem::exists(nativePath(source))) {
                continue;
            }
            std::ifstream input(nativePath(source), std::ios::binary);
            std::ofstream output(nativePath(destination), std::ios::binary);
            if (!input || !output) {
                throw StorageException(QStringLiteral("初始化示例数据失败，无法复制：%1").arg(name));
            }
            output << input.rdbuf();
            if (!output.good()) {
                throw StorageException(QStringLiteral("初始化示例数据写入失败：%1").arg(name));
            }
        }
    } catch (const CraftFlowException&) {
        throw;
    } catch (const std::exception& error) {
        throw StorageException(QStringLiteral("无法创建数据目录：%1").arg(QString::fromUtf8(error.what())),
                               m_dataDirectory);
    }
}

QStringList FileRepository::encodeRow(const QStringList& fields) {
    QStringList encoded;
    for (QString field : fields) {
        field.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
        if (field.contains(',') || field.contains('"') || field.contains('\n')) {
            field.replace(QStringLiteral("\""), QStringLiteral("\"\""));
            field = QStringLiteral("\"") + field + QStringLiteral("\"");
        }
        encoded << field;
    }
    return encoded;
}

std::vector<QStringList> FileRepository::parseCsv(const QString& content, const QString& path) {
    std::vector<QStringList> rows;
    QStringList row;
    QString field;
    bool quoted = false;
    const QChar bom(0xFEFF);
    int start = content.startsWith(bom) ? 1 : 0;
    for (int index = start; index < content.size(); ++index) {
        const QChar ch = content.at(index);
        if (quoted) {
            if (ch == '"') {
                if (index + 1 < content.size() && content.at(index + 1) == '"') {
                    field += '"';
                    ++index;
                } else {
                    quoted = false;
                }
            } else {
                field += ch;
            }
            continue;
        }
        if (ch == '"') {
            if (!field.isEmpty()) {
                throw ImportException(QStringLiteral("CSV 引号位置非法：%1").arg(path));
            }
            quoted = true;
        } else if (ch == ',') {
            row << field;
            field.clear();
        } else if (ch == '\n') {
            row << field;
            field.clear();
            if (!(row.size() == 1 && row.first().isEmpty())) {
                rows.push_back(row);
            }
            row.clear();
        } else if (ch != '\r') {
            field += ch;
        }
    }
    if (quoted) {
        throw ImportException(QStringLiteral("CSV 存在未闭合的引号：%1").arg(path));
    }
    if (!field.isEmpty() || !row.isEmpty()) {
        row << field;
        rows.push_back(row);
    }
    return rows;
}

std::vector<QStringList> FileRepository::readRows(const QString& path, int columns) const {
    std::ifstream input(nativePath(path), std::ios::binary);
    if (!input) {
        if (!std::filesystem::exists(nativePath(path))) {
            return {};
        }
        throw StorageException(QStringLiteral("无法打开数据文件：%1").arg(path), path);
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    if (input.bad()) {
        throw StorageException(QStringLiteral("读取数据文件失败：%1").arg(path), path);
    }
    const QString content = QString::fromUtf8(buffer.str());
    const auto parsed = parseCsv(content, path);
    if (parsed.empty()) {
        return {};
    }
    if (parsed.front().size() != columns + 1 || parsed.front().first() != QStringLiteral("CRAFTFLOW_V7")) {
        throw ImportException(QStringLiteral("文件格式或版本不匹配：%1").arg(path));
    }
    std::vector<QStringList> result;
    result.reserve(parsed.size() - 1);
    for (std::size_t index = 1; index < parsed.size(); ++index) {
        if (parsed[index].size() != columns) {
            throw ImportException(QStringLiteral("%1 第 %2 行应有 %3 列，实际为 %4 列。")
                                      .arg(path).arg(index + 1).arg(columns).arg(parsed[index].size()));
        }
        result.push_back(parsed[index]);
    }
    return result;
}

void FileRepository::writeRows(const QString& path, const QStringList& header,
                               const std::vector<QStringList>& rows) const {
    const std::filesystem::path destination = nativePath(path);
    const std::filesystem::path temporary = nativePath(path + QStringLiteral(".tmp"));
    const std::filesystem::path backup = nativePath(path + QStringLiteral(".bak"));
    try {
        std::filesystem::create_directories(destination.parent_path());
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output) {
            throw StorageException(QStringLiteral("无法打开临时文件写入：%1").arg(pathText(temporary)), path);
        }
        QStringList magicHeader;
        magicHeader << QStringLiteral("CRAFTFLOW_V7");
        for (const QString& field : header) {
            magicHeader << field;
        }
        output << encodeRow(magicHeader).join(',') .toUtf8().toStdString() << "\r\n";
        for (const auto& row : rows) {
            output << encodeRow(row).join(',').toUtf8().toStdString() << "\r\n";
        }
        output.flush();
        if (!output.good()) {
            throw StorageException(QStringLiteral("写入数据时发生错误：%1").arg(path), path);
        }
        output.close();

        if (std::filesystem::exists(backup)) {
            std::filesystem::remove(backup);
        }
        if (std::filesystem::exists(destination)) {
            std::filesystem::rename(destination, backup);
        }
        std::filesystem::rename(temporary, destination);
    } catch (const CraftFlowException&) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        if (!std::filesystem::exists(destination) && std::filesystem::exists(backup)) {
            std::filesystem::rename(backup, destination, ignored);
        }
        throw;
    } catch (const std::exception& error) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        if (!std::filesystem::exists(destination) && std::filesystem::exists(backup)) {
            std::filesystem::rename(backup, destination, ignored);
        }
        throw StorageException(QStringLiteral("保存文件失败：%1").arg(QString::fromUtf8(error.what())), path);
    }
}

std::vector<RfqOrder> FileRepository::loadOrders() const {
    const auto rows = readRows(filePath(QStringLiteral("orders.csv")), 19);
    std::vector<RfqOrder> result;
    result.reserve(rows.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const int line = static_cast<int>(i) + 2;
        RfqOrder order;
        order.id = valueOrEmpty(rows[i], 0);
        order.title = valueOrEmpty(rows[i], 1);
        order.buyer = valueOrEmpty(rows[i], 2);
        order.country = valueOrEmpty(rows[i], 3);
        order.category = valueOrEmpty(rows[i], 4);
        order.quantity = parseInt(valueOrEmpty(rows[i], 5), QStringLiteral("quantity"), line);
        order.unitBudget = parseDouble(valueOrEmpty(rows[i], 6), QStringLiteral("unitBudget"), line);
        order.currency = CurrencyConverter::normalize(valueOrEmpty(rows[i], 7));
        order.targetDate = parseDate(valueOrEmpty(rows[i], 8), QStringLiteral("targetDate"), line);
        order.customization = valueOrEmpty(rows[i], 9);
        order.complexity = parseInt(valueOrEmpty(rows[i], 10), QStringLiteral("complexity"), line);
        order.status = valueOrEmpty(rows[i], 11);
        order.notes = valueOrEmpty(rows[i], 12);
        order.owner = valueOrEmpty(rows[i], 13);
        order.source = valueOrEmpty(rows[i], 14);
        order.sourceRecordId = valueOrEmpty(rows[i], 15);
        order.projectType = valueOrEmpty(rows[i], 16);
        order.aiAssessment = valueOrEmpty(rows[i], 17);
        order.aiAssessmentReason = valueOrEmpty(rows[i], 18);
        order.validate();
        result.push_back(std::move(order));
    }
    return result;
}

std::vector<Supplier> FileRepository::loadSuppliers() const {
    const auto rows = readRows(filePath(QStringLiteral("suppliers.csv")), 14);
    std::vector<Supplier> result;
    result.reserve(rows.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const int line = static_cast<int>(i) + 2;
        Supplier supplier;
        supplier.id = valueOrEmpty(rows[i], 0);
        supplier.name = valueOrEmpty(rows[i], 1);
        supplier.country = valueOrEmpty(rows[i], 2);
        supplier.category = valueOrEmpty(rows[i], 3);
        supplier.minQuantity = parseInt(valueOrEmpty(rows[i], 4), QStringLiteral("minQuantity"), line);
        supplier.leadDays = parseInt(valueOrEmpty(rows[i], 5), QStringLiteral("leadDays"), line);
        supplier.historyOrders = parseInt(valueOrEmpty(rows[i], 6), QStringLiteral("historyOrders"), line);
        supplier.onTimeOrders = parseInt(valueOrEmpty(rows[i], 7), QStringLiteral("onTimeOrders"), line);
        supplier.onTimeRate = parseDouble(valueOrEmpty(rows[i], 8), QStringLiteral("onTimeRate"), line);
        supplier.responseHours = parseInt(valueOrEmpty(rows[i], 9), QStringLiteral("responseHours"), line);
        supplier.baseUnitPriceUsd = parseDouble(valueOrEmpty(rows[i], 10), QStringLiteral("baseUnitPriceUsd"), line);
        supplier.certification = valueOrEmpty(rows[i], 11);
        const QString verified = valueOrEmpty(rows[i], 12);
        if (verified != QStringLiteral("0") && verified != QStringLiteral("1")) {
            throw ImportException(QStringLiteral("第 %1 行的 verified 只能是 0 或 1。").arg(line));
        }
        supplier.verified = verified == QStringLiteral("1");
        supplier.source = valueOrEmpty(rows[i], 13);
        supplier.validate();
        result.push_back(std::move(supplier));
    }
    return result;
}

std::vector<Quotation> FileRepository::loadQuotes() const {
    const auto rows = readRows(filePath(QStringLiteral("quotes.csv")), 12);
    std::vector<Quotation> result;
    result.reserve(rows.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const int line = static_cast<int>(i) + 2;
        Quotation quote;
        quote.id = valueOrEmpty(rows[i], 0);
        quote.orderId = valueOrEmpty(rows[i], 1);
        quote.supplierId = valueOrEmpty(rows[i], 2);
        quote.unitPrice = parseDouble(valueOrEmpty(rows[i], 3), QStringLiteral("unitPrice"), line);
        quote.currency = CurrencyConverter::normalize(valueOrEmpty(rows[i], 4));
        quote.leadDays = parseInt(valueOrEmpty(rows[i], 5), QStringLiteral("leadDays"), line);
        quote.minQuantity = parseInt(valueOrEmpty(rows[i], 6), QStringLiteral("minQuantity"), line);
        quote.incoterm = valueOrEmpty(rows[i], 7);
        quote.validUntil = parseDate(valueOrEmpty(rows[i], 8), QStringLiteral("validUntil"), line);
        quote.status = valueOrEmpty(rows[i], 9);
        quote.source = valueOrEmpty(rows[i], 10);
        quote.decisionOwner = valueOrEmpty(rows[i], 11);
        quote.validate();
        result.push_back(std::move(quote));
    }
    return result;
}

std::vector<Milestone> FileRepository::loadMilestones() const {
    const auto rows = readRows(filePath(QStringLiteral("milestones.csv")), 8);
    std::vector<Milestone> result;
    result.reserve(rows.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const int line = static_cast<int>(i) + 2;
        Milestone milestone;
        milestone.id = valueOrEmpty(rows[i], 0);
        milestone.orderId = valueOrEmpty(rows[i], 1);
        milestone.title = valueOrEmpty(rows[i], 2);
        milestone.dueDate = parseDate(valueOrEmpty(rows[i], 3), QStringLiteral("dueDate"), line);
        milestone.status = valueOrEmpty(rows[i], 4);
        milestone.owner = valueOrEmpty(rows[i], 5);
        milestone.source = valueOrEmpty(rows[i], 6);
        milestone.partner = valueOrEmpty(rows[i], 7);
        milestone.validate();
        result.push_back(std::move(milestone));
    }
    return result;
}

std::vector<TeamMember> FileRepository::loadTeamMembers() const {
    const auto rows = readRows(filePath(QStringLiteral("team_members.csv")), 5);
    std::vector<TeamMember> result;
    result.reserve(rows.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
        TeamMember member;
        member.id = valueOrEmpty(rows[i], 0);
        member.name = valueOrEmpty(rows[i], 1);
        member.role = valueOrEmpty(rows[i], 2);
        member.specialty = valueOrEmpty(rows[i], 3);
        const QString active = valueOrEmpty(rows[i], 4);
        if (active != QStringLiteral("0") && active != QStringLiteral("1")) {
            throw ImportException(QStringLiteral("第 %1 行的 active 只能是 0 或 1。").arg(i + 2));
        }
        member.active = active == QStringLiteral("1");
        member.validate();
        result.push_back(std::move(member));
    }
    return result;
}

std::vector<ExpertSession> FileRepository::loadExpertSessions() const {
    const auto rows = readRows(filePath(QStringLiteral("expert_sessions.csv")), 7);
    std::vector<ExpertSession> result;
    result.reserve(rows.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const int line = static_cast<int>(i) + 2;
        ExpertSession session;
        session.id = valueOrEmpty(rows[i], 0);
        session.projectId = valueOrEmpty(rows[i], 1);
        session.projectName = valueOrEmpty(rows[i], 2);
        session.title = valueOrEmpty(rows[i], 3);
        session.expertDomain = parseInt(valueOrEmpty(rows[i], 4), QStringLiteral("expertDomain"), line);
        session.createdAt = QDateTime::fromString(valueOrEmpty(rows[i], 5), Qt::ISODateWithMs);
        session.updatedAt = QDateTime::fromString(valueOrEmpty(rows[i], 6), Qt::ISODateWithMs);
        session.validate();
        result.push_back(std::move(session));
    }
    return result;
}

std::vector<ExpertChatMessage> FileRepository::loadExpertMessages() const {
    const auto rows = readRows(filePath(QStringLiteral("expert_messages.csv")), 7);
    std::vector<ExpertChatMessage> result;
    result.reserve(rows.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
        ExpertChatMessage message;
        message.id = valueOrEmpty(rows[i], 0);
        message.sessionId = valueOrEmpty(rows[i], 1);
        message.senderType = valueOrEmpty(rows[i], 2);
        message.senderName = valueOrEmpty(rows[i], 3);
        message.badge = valueOrEmpty(rows[i], 4);
        message.content = valueOrEmpty(rows[i], 5);
        message.createdAt = QDateTime::fromString(valueOrEmpty(rows[i], 6), Qt::ISODateWithMs);
        message.validate();
        result.push_back(std::move(message));
    }
    return result;
}

std::vector<ProcurementDecision> FileRepository::loadProcurementDecisions() const {
    const auto rows = readRows(filePath(QStringLiteral("procurement_decisions.csv")), 6);
    std::vector<ProcurementDecision> result;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        ProcurementDecision item;
        item.id = valueOrEmpty(rows[i], 0);
        item.orderId = valueOrEmpty(rows[i], 1);
        item.supplierId = valueOrEmpty(rows[i], 2);
        item.processOwner = valueOrEmpty(rows[i], 3);
        item.quoteDecision = valueOrEmpty(rows[i], 4);
        item.updatedAt = QDateTime::fromString(valueOrEmpty(rows[i], 5), Qt::ISODateWithMs);
        item.validate();
        result.push_back(std::move(item));
    }
    return result;
}

std::vector<TeamActivity> FileRepository::loadTeamActivities() const {
    const auto rows = readRows(filePath(QStringLiteral("team_activities.csv")), 9);
    std::vector<TeamActivity> result;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const int line = static_cast<int>(i) + 2;
        TeamActivity item;
        item.id = valueOrEmpty(rows[i], 0);
        item.activityDate = parseDate(valueOrEmpty(rows[i], 1), QStringLiteral("activityDate"), line);
        item.memberName = valueOrEmpty(rows[i], 2);
        item.projectId = valueOrEmpty(rows[i], 3);
        item.projectTitle = valueOrEmpty(rows[i], 4);
        item.actionType = valueOrEmpty(rows[i], 5);
        item.title = valueOrEmpty(rows[i], 6);
        item.detail = valueOrEmpty(rows[i], 7);
        item.result = valueOrEmpty(rows[i], 8);
        item.validate();
        result.push_back(std::move(item));
    }
    return result;
}

std::vector<TrainingRecord> FileRepository::loadTrainingRecords(const QString& path) const {
    const QString selectedPath = path.isEmpty()
        ? filePath(QStringLiteral("risk_training.csv")) : path;
    const auto rows = readRows(selectedPath, 5);
    std::vector<TrainingRecord> result;
    result.reserve(rows.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const int line = static_cast<int>(i) + 2;
        TrainingRecord record;
        record.leadGapDays = parseInt(valueOrEmpty(rows[i], 0), QStringLiteral("leadGapDays"), line);
        record.complexity = parseInt(valueOrEmpty(rows[i], 1), QStringLiteral("complexity"), line);
        record.supplierOnTimeRate = parseDouble(valueOrEmpty(rows[i], 2), QStringLiteral("supplierOnTimeRate"), line);
        record.quantityMoqRatio = parseDouble(valueOrEmpty(rows[i], 3), QStringLiteral("quantityMoqRatio"), line);
        const int label = parseInt(valueOrEmpty(rows[i], 4), QStringLiteral("delayed"), line);
        if (label != 0 && label != 1) {
            throw ImportException(QStringLiteral("第 %1 行的 delayed 标签只能是 0 或 1。").arg(line));
        }
        record.delayed = label == 1;
        if (record.complexity < 1 || record.complexity > 5) {
            throw ImportException(QStringLiteral("第 %1 行的复杂度越界。").arg(line));
        }
        if (record.supplierOnTimeRate < 0.0 || record.supplierOnTimeRate > 1.0) {
            throw ImportException(QStringLiteral("第 %1 行的准时率越界。").arg(line));
        }
        result.push_back(record);
    }
    return result;
}

void FileRepository::saveOrders(const std::vector<RfqOrder>& orders) const {
    std::vector<QStringList> rows;
    for (const RfqOrder& item : orders) {
        item.validate();
        rows.push_back({item.id, item.title, item.buyer, item.country, item.category,
                        QString::number(item.quantity), QString::number(item.unitBudget, 'f', 2),
                        item.currency, item.targetDate.toString(Qt::ISODate), item.customization,
                        QString::number(item.complexity), item.status, item.notes,
                        item.owner, item.source, item.sourceRecordId, item.projectType,
                        item.aiAssessment, item.aiAssessmentReason});
    }
    writeRows(filePath(QStringLiteral("orders.csv")),
              {QStringLiteral("id"), QStringLiteral("title"), QStringLiteral("buyer"),
               QStringLiteral("country"), QStringLiteral("category"), QStringLiteral("quantity"),
               QStringLiteral("unitBudget"), QStringLiteral("currency"), QStringLiteral("targetDate"),
               QStringLiteral("customization"), QStringLiteral("complexity"), QStringLiteral("status"),
               QStringLiteral("notes"), QStringLiteral("owner"), QStringLiteral("source"),
               QStringLiteral("sourceRecordId"), QStringLiteral("projectType"),
               QStringLiteral("aiAssessment"), QStringLiteral("aiAssessmentReason")}, rows);
}

void FileRepository::saveSuppliers(const std::vector<Supplier>& suppliers) const {
    std::vector<QStringList> rows;
    for (const Supplier& item : suppliers) {
        item.validate();
        rows.push_back({item.id, item.name, item.country, item.category,
                        QString::number(item.minQuantity), QString::number(item.leadDays),
                        QString::number(item.historyOrders), QString::number(item.onTimeOrders),
                        QString::number(item.onTimeRate, 'f', 4), QString::number(item.responseHours),
                        QString::number(item.baseUnitPriceUsd, 'f', 2), item.certification,
                        item.verified ? QStringLiteral("1") : QStringLiteral("0"), item.source});
    }
    writeRows(filePath(QStringLiteral("suppliers.csv")),
              {QStringLiteral("id"), QStringLiteral("name"), QStringLiteral("country"),
               QStringLiteral("category"), QStringLiteral("minQuantity"), QStringLiteral("leadDays"),
               QStringLiteral("historyOrders"), QStringLiteral("onTimeOrders"),
               QStringLiteral("onTimeRate"), QStringLiteral("responseHours"),
               QStringLiteral("baseUnitPriceUsd"), QStringLiteral("certification"),
               QStringLiteral("verified"), QStringLiteral("source")}, rows);
}

void FileRepository::saveQuotes(const std::vector<Quotation>& quotes) const {
    std::vector<QStringList> rows;
    for (const Quotation& item : quotes) {
        item.validate();
        rows.push_back({item.id, item.orderId, item.supplierId, QString::number(item.unitPrice, 'f', 2),
                        item.currency, QString::number(item.leadDays), QString::number(item.minQuantity),
                        item.incoterm, item.validUntil.toString(Qt::ISODate), item.status,
                        item.source, item.decisionOwner});
    }
    writeRows(filePath(QStringLiteral("quotes.csv")),
              {QStringLiteral("id"), QStringLiteral("orderId"), QStringLiteral("supplierId"),
               QStringLiteral("unitPrice"), QStringLiteral("currency"), QStringLiteral("leadDays"),
               QStringLiteral("minQuantity"), QStringLiteral("incoterm"), QStringLiteral("validUntil"),
               QStringLiteral("status"), QStringLiteral("source"),
               QStringLiteral("decisionOwner")}, rows);
}

void FileRepository::saveMilestones(const std::vector<Milestone>& milestones) const {
    std::vector<QStringList> rows;
    for (const Milestone& item : milestones) {
        item.validate();
        rows.push_back({item.id, item.orderId, item.title, item.dueDate.toString(Qt::ISODate),
                        item.status, item.owner, item.source, item.partner});
    }
    writeRows(filePath(QStringLiteral("milestones.csv")),
              {QStringLiteral("id"), QStringLiteral("orderId"), QStringLiteral("title"),
               QStringLiteral("dueDate"), QStringLiteral("status"), QStringLiteral("owner"),
               QStringLiteral("source"), QStringLiteral("partner")}, rows);
}

void FileRepository::saveTeamMembers(const std::vector<TeamMember>& members) const {
    std::vector<QStringList> rows;
    for (const TeamMember& item : members) {
        item.validate();
        rows.push_back({item.id, item.name, item.role, item.specialty,
                        item.active ? QStringLiteral("1") : QStringLiteral("0")});
    }
    writeRows(filePath(QStringLiteral("team_members.csv")),
              {QStringLiteral("id"), QStringLiteral("name"), QStringLiteral("role"),
               QStringLiteral("specialty"), QStringLiteral("active")}, rows);
}

void FileRepository::saveExpertSessions(const std::vector<ExpertSession>& sessions) const {
    std::vector<QStringList> rows;
    for (const ExpertSession& item : sessions) {
        item.validate();
        rows.push_back({item.id, item.projectId, item.projectName, item.title, QString::number(item.expertDomain),
                        item.createdAt.toString(Qt::ISODateWithMs),
                        item.updatedAt.toString(Qt::ISODateWithMs)});
    }
    writeRows(filePath(QStringLiteral("expert_sessions.csv")),
              {QStringLiteral("id"), QStringLiteral("projectId"), QStringLiteral("projectName"), QStringLiteral("title"),
               QStringLiteral("expertDomain"), QStringLiteral("createdAt"),
               QStringLiteral("updatedAt")}, rows);
}

void FileRepository::saveExpertMessages(const std::vector<ExpertChatMessage>& messages) const {
    std::vector<QStringList> rows;
    for (const ExpertChatMessage& item : messages) {
        item.validate();
        rows.push_back({item.id, item.sessionId, item.senderType, item.senderName,
                        item.badge, item.content, item.createdAt.toString(Qt::ISODateWithMs)});
    }
    writeRows(filePath(QStringLiteral("expert_messages.csv")),
              {QStringLiteral("id"), QStringLiteral("sessionId"), QStringLiteral("senderType"),
               QStringLiteral("senderName"), QStringLiteral("badge"), QStringLiteral("content"),
               QStringLiteral("createdAt")}, rows);
}

void FileRepository::saveProcurementDecisions(const std::vector<ProcurementDecision>& decisions) const {
    std::vector<QStringList> rows;
    for (const ProcurementDecision& item : decisions) {
        item.validate();
        rows.push_back({item.id, item.orderId, item.supplierId, item.processOwner,
                        item.quoteDecision, item.updatedAt.toString(Qt::ISODateWithMs)});
    }
    writeRows(filePath(QStringLiteral("procurement_decisions.csv")),
              {QStringLiteral("id"), QStringLiteral("orderId"), QStringLiteral("supplierId"),
               QStringLiteral("processOwner"), QStringLiteral("quoteDecision"),
               QStringLiteral("updatedAt")}, rows);
}

void FileRepository::saveTeamActivities(const std::vector<TeamActivity>& activities) const {
    std::vector<QStringList> rows;
    for (const TeamActivity& item : activities) {
        item.validate();
        rows.push_back({item.id, item.activityDate.toString(Qt::ISODate), item.memberName,
                        item.projectId, item.projectTitle, item.actionType, item.title,
                        item.detail, item.result});
    }
    writeRows(filePath(QStringLiteral("team_activities.csv")),
              {QStringLiteral("id"), QStringLiteral("activityDate"), QStringLiteral("memberName"),
               QStringLiteral("projectId"), QStringLiteral("projectTitle"),
               QStringLiteral("actionType"), QStringLiteral("title"),
               QStringLiteral("detail"), QStringLiteral("result")}, rows);
}

} // namespace craftflow

