#include "infra/AccountService.h"

#include <QCryptographicHash>
#include <QDir>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace craftflow {
namespace {

std::filesystem::path nativePath(const QString& path) {
    return std::filesystem::path(QDir::cleanPath(path).toStdWString());
}

QStringList parseLine(const QString& line) {
    QStringList result;
    QString current;
    bool quoted = false;
    for (int i = 0; i < line.size(); ++i) {
        const QChar ch = line.at(i);
        if (quoted) {
            if (ch == '"') {
                if (i + 1 < line.size() && line.at(i + 1) == '"') {
                    current += '"';
                    ++i;
                } else {
                    quoted = false;
                }
            } else {
                current += ch;
            }
        } else if (ch == '"') {
            quoted = true;
        } else if (ch == ',') {
            result << current;
            current.clear();
        } else if (ch != '\r') {
            current += ch;
        }
    }
    result << current;
    return result;
}

QString encodeField(QString text) {
    if (text.contains(',') || text.contains('"')) {
        text.replace(QStringLiteral("\""), QStringLiteral("\"\""));
        return QStringLiteral("\"") + text + QStringLiteral("\"");
    }
    return text;
}

} // namespace

AccountService::AccountService(QString filePath) : m_filePath(std::move(filePath)) {
    load();
    if (m_accounts.empty()) {
        m_accounts.push_back({QStringLiteral("C++"), passwordHash(QStringLiteral("C++"))});
        save();
    }
}

QString AccountService::passwordHash(const QString& password) {
    const QByteArray salted = QByteArray("CraftFlow-Course-Account:") + password.toUtf8();
    return QString::fromLatin1(
        QCryptographicHash::hash(salted, QCryptographicHash::Sha256).toHex());
}

void AccountService::validateCredentials(const QString& username, const QString& password) {
    if (username.trimmed().isEmpty() || password.isEmpty()) {
        throw ValidationException(QStringLiteral("用户名和密码不能为空。"));
    }
    if (username.size() > 8 || password.size() > 8) {
        throw ValidationException(QStringLiteral("用户名和密码最多输入 8 个字符。"));
    }
    if (username.contains(',') || username.contains('\n') || username.contains('\r') ||
        password.contains('\n') || password.contains('\r')) {
        throw ValidationException(QStringLiteral("用户名或密码包含非法字符。"));
    }
}

void AccountService::load() {
    m_accounts.clear();
    std::ifstream input(nativePath(m_filePath), std::ios::binary);
    if (!input) {
        return;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    const QString content = QString::fromUtf8(buffer.str());
    for (const QString& line : content.split('\n')) {
        if (line.trimmed().isEmpty()) continue;
        const QStringList fields = parseLine(line);
        if (fields.size() != 2 || fields.first() == QStringLiteral("username")) continue;
        m_accounts.push_back({fields.at(0), fields.at(1)});
    }
    if (m_accounts.size() > 10) {
        throw ValidationException(QStringLiteral("团队账号数据超过 10 个，文件可能被异常修改。"));
    }
}

void AccountService::save() const {
    const std::filesystem::path destination = nativePath(m_filePath);
    const std::filesystem::path temporary = nativePath(m_filePath + QStringLiteral(".tmp"));
    std::error_code error;
    std::filesystem::create_directories(destination.parent_path(), error);
    std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
    if (!output) {
        throw StorageException(QStringLiteral("无法保存团队账号文件：%1").arg(m_filePath));
    }
    output << "username,passwordHash\n";
    for (const TeamAccount& account : m_accounts) {
        output << encodeField(account.username).toUtf8().toStdString() << ','
               << account.passwordHash.toLatin1().toStdString() << '\n';
    }
    output.flush();
    if (!output.good()) {
        throw StorageException(QStringLiteral("写入团队账号数据失败。"));
    }
    output.close();
    if (std::filesystem::exists(destination)) {
        std::filesystem::remove(destination, error);
    }
    std::filesystem::rename(temporary, destination, error);
    if (error) {
        throw StorageException(QStringLiteral("替换团队账号文件失败：%1")
                                   .arg(QString::fromStdString(error.message())));
    }
}

bool AccountService::authenticate(const QString& username, const QString& password) const {
    validateCredentials(username, password);
    const QString hash = passwordHash(password);
    return std::any_of(m_accounts.cbegin(), m_accounts.cend(),
                       [&](const TeamAccount& account) {
                           return account.username.compare(username.trimmed(), Qt::CaseInsensitive) == 0 &&
                                  account.passwordHash == hash;
                       });
}

bool AccountService::usernameExists(const QString& username) const {
    const QString normalized = username.trimmed();
    return std::any_of(m_accounts.cbegin(), m_accounts.cend(),
                       [&normalized](const TeamAccount& account) {
                           return account.username.compare(normalized, Qt::CaseInsensitive) == 0;
                       });
}

void AccountService::registerAccount(const QString& username, const QString& password) {
    validateCredentials(username, password);
    if (m_accounts.size() >= 10) {
        throw ValidationException(QStringLiteral("团队账号数量已经达到上限，无法继续注册。"));
    }
    const QString normalized = username.trimmed();
    if (std::any_of(m_accounts.cbegin(), m_accounts.cend(),
                    [&normalized](const TeamAccount& account) {
                        return account.username.compare(normalized, Qt::CaseInsensitive) == 0;
                    })) {
        throw ValidationException(QStringLiteral("用户名已经存在。"));
    }
    m_accounts.push_back({normalized, passwordHash(password)});
    save();
}

int AccountService::accountCount() const { return static_cast<int>(m_accounts.size()); }

} // namespace craftflow

