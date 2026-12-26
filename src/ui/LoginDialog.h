#pragma once

#include "infra/AccountService.h"

#include <QDialog>

class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;

namespace craftflow::ui {

class LoginDialog final : public QDialog {
public:
    explicit LoginDialog(AccountService& accounts, QWidget* parent = nullptr);
    QString authenticatedUser() const;

private:
    AccountService& m_accounts;
    QString m_authenticatedUser;
    QLineEdit* m_username = nullptr;
    QLineEdit* m_password = nullptr;
    QLineEdit* m_confirmPassword = nullptr;
    QLabel* m_status = nullptr;
    QStackedWidget* m_stack = nullptr;
    QLabel* m_formTitle = nullptr;
    QPushButton* m_submitButton = nullptr;
    bool m_registerMode = false;

    void login();
    void registerAccount();
    void showLoginForm();
    void showRegisterForm();
    void submitCurrentForm();
    void validateInputsLive();
};

} // namespace craftflow::ui

