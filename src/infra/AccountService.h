#pragma once

#include "core/Models.h"

#include <QString>

#include <vector>

namespace craftflow {

struct TeamAccount {
    QString username;
    QString passwordHash;
};

class AccountService {
public:
    explicit AccountService(QString filePath);

    bool authenticate(const QString& username, const QString& password) const;
    bool usernameExists(const QString& username) const;
    void registerAccount(const QString& username, const QString& password);
    int accountCount() const;
    static void validateCredentials(const QString& username, const QString& password);

private:
    QString m_filePath;
    std::vector<TeamAccount> m_accounts;

    void load();
    void save() const;
    static QString passwordHash(const QString& password);
};

} // namespace craftflow

