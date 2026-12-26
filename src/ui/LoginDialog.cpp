#include "ui/LoginDialog.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QStyle>
#include <QVBoxLayout>

namespace craftflow::ui {

LoginDialog::LoginDialog(AccountService& accounts, QWidget* parent)
    : QDialog(parent), m_accounts(accounts) {
    setWindowTitle(QStringLiteral("CraftFlow 团队账号"));
    setFixedSize(520, 560);
    setStyleSheet(QStringLiteral(R"QSS(
        QDialog { background:#eef3fa; }
        QFrame#loginCard {
            background:#ffffff; border:1px solid #d9e3ef; border-radius:18px;
        }
        QLabel#brand { color:#12233f; font-size:27px; font-weight:800; letter-spacing:1px; }
        QLabel#subtitle { color:#72839b; font-size:12px; }
        QLabel#formTitle { color:#17345b; font-size:19px; font-weight:800; }
        QLabel#fieldLabel { color:#3d526d; font-weight:700; }
        QLineEdit {
            background:#f8fafd; border:1px solid #d4deea; border-radius:9px;
            padding:10px 11px; color:#1e334f; font-size:14px;
        }
        QLineEdit:focus { border:1px solid #2f6fed; background:#ffffff; }
        QLineEdit[invalid="true"] {
            border:2px solid #d84a4a; background:#fff3f3; color:#a82f2f;
        }
        QPushButton {
            background:#ffffff; border:1px solid #d4deea; border-radius:9px;
            padding:10px 14px; color:#304965; font-weight:700;
        }
        QPushButton:hover { background:#f1f6fd; }
        QPushButton[role="primary"] {
            background:#2f6fed; color:white; border-color:#2f6fed;
        }
        QPushButton[role="accent"] {
            background:#ff7a45; color:white; border-color:#ff7a45;
        }
    )QSS"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(36, 28, 36, 30);
    auto* card = new QFrame;
    card->setObjectName(QStringLiteral("loginCard"));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(32, 26, 32, 28);
    layout->setSpacing(12);

    auto* brand = new QLabel(QStringLiteral("CRAFTFLOW"));
    brand->setObjectName(QStringLiteral("brand"));
    brand->setAlignment(Qt::AlignCenter);
    auto* subtitle = new QLabel(QStringLiteral("团队账号入口"));
    subtitle->setObjectName(QStringLiteral("subtitle"));
    subtitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(brand);
    layout->addWidget(subtitle);
    layout->addSpacing(12);

    m_stack = new QStackedWidget;

    auto* choicePage = new QWidget;
    auto* choiceLayout = new QVBoxLayout(choicePage);
    choiceLayout->setContentsMargins(2, 18, 2, 18);
    choiceLayout->setSpacing(14);
    auto* choiceHint = new QLabel(QStringLiteral("请选择本次要进行的操作"));
    choiceHint->setObjectName(QStringLiteral("formTitle"));
    choiceHint->setAlignment(Qt::AlignCenter);
    auto* chooseLogin = new QPushButton(QStringLiteral("登录账号"));
    chooseLogin->setProperty("role", QStringLiteral("primary"));
    chooseLogin->setMinimumHeight(46);
    auto* chooseRegister = new QPushButton(QStringLiteral("注册账号"));
    chooseRegister->setProperty("role", QStringLiteral("accent"));
    chooseRegister->setMinimumHeight(46);
    choiceLayout->addWidget(choiceHint);
    choiceLayout->addWidget(chooseLogin);
    choiceLayout->addWidget(chooseRegister);
    choiceLayout->addStretch();
    m_stack->addWidget(choicePage);

    auto* formPage = new QWidget;
    auto* formLayout = new QVBoxLayout(formPage);
    formLayout->setContentsMargins(2, 0, 2, 0);
    formLayout->setSpacing(10);
    m_formTitle = new QLabel;
    m_formTitle->setObjectName(QStringLiteral("formTitle"));
    m_formTitle->setAlignment(Qt::AlignCenter);
    auto* userLabel = new QLabel(QStringLiteral("用户名（最多 8 个字符）"));
    userLabel->setObjectName(QStringLiteral("fieldLabel"));
    m_username = new QLineEdit;
    m_username->setMaxLength(64);
    m_username->setPlaceholderText(QStringLiteral("输入用户名"));
    auto* passLabel = new QLabel(QStringLiteral("密码（最多 8 个字符）"));
    passLabel->setObjectName(QStringLiteral("fieldLabel"));
    m_password = new QLineEdit;
    m_password->setMaxLength(64);
    m_password->setEchoMode(QLineEdit::Password);
    m_confirmPassword = new QLineEdit;
    m_confirmPassword->setMaxLength(64);
    m_confirmPassword->setEchoMode(QLineEdit::Password);
    m_confirmPassword->setPlaceholderText(QStringLiteral("再次输入密码"));
    m_status = new QLabel;
    m_status->setWordWrap(true);
    m_submitButton = new QPushButton;
    m_submitButton->setProperty("role", QStringLiteral("primary"));
    auto* backButton = new QPushButton(QStringLiteral("返回"));
    auto* buttonRow = new QHBoxLayout;
    buttonRow->addWidget(backButton);
    buttonRow->addWidget(m_submitButton, 1);
    formLayout->addWidget(m_formTitle);
    formLayout->addWidget(userLabel);
    formLayout->addWidget(m_username);
    formLayout->addWidget(passLabel);
    formLayout->addWidget(m_password);
    formLayout->addWidget(m_confirmPassword);
    formLayout->addWidget(m_status);
    formLayout->addLayout(buttonRow);
    m_stack->addWidget(formPage);
    layout->addWidget(m_stack, 1);
    root->addWidget(card);

    connect(chooseLogin, &QPushButton::clicked, this, [this]() { showLoginForm(); });
    connect(chooseRegister, &QPushButton::clicked, this, [this]() { showRegisterForm(); });
    connect(backButton, &QPushButton::clicked, this, [this]() {
        m_status->clear();
        m_confirmPassword->clear();
        m_stack->setCurrentIndex(0);
    });
    connect(m_submitButton, &QPushButton::clicked, this,
            [this]() { submitCurrentForm(); });
    connect(m_password, &QLineEdit::returnPressed, this,
            [this]() { submitCurrentForm(); });
    connect(m_username, &QLineEdit::textChanged, this,
            [this](const QString&) { validateInputsLive(); });
    connect(m_password, &QLineEdit::textChanged, this,
            [this](const QString&) { validateInputsLive(); });
    connect(m_confirmPassword, &QLineEdit::textChanged, this,
            [this](const QString&) { validateInputsLive(); });
}

QString LoginDialog::authenticatedUser() const { return m_authenticatedUser; }

void LoginDialog::showLoginForm() {
    m_registerMode = false;
    m_formTitle->setText(QStringLiteral("登录团队账号"));
    m_submitButton->setText(QStringLiteral("登录"));
    m_confirmPassword->setVisible(false);
    m_status->clear();
    m_stack->setCurrentIndex(1);
    m_username->setFocus();
    validateInputsLive();
}

void LoginDialog::showRegisterForm() {
    m_registerMode = true;
    m_formTitle->setText(QStringLiteral("注册团队账号"));
    m_submitButton->setText(QStringLiteral("完成注册"));
    m_confirmPassword->setVisible(true);
    m_status->clear();
    m_username->clear();
    m_password->clear();
    m_confirmPassword->clear();
    m_stack->setCurrentIndex(1);
    m_username->setFocus();
    validateInputsLive();
}

void LoginDialog::submitCurrentForm() {
    validateInputsLive();
    if (m_username->property("invalid").toBool() ||
        m_password->property("invalid").toBool() ||
        m_confirmPassword->property("invalid").toBool()) {
        return;
    }
    if (m_registerMode) registerAccount();
    else login();
}

void LoginDialog::validateInputsLive() {
    const bool userTooLong = m_username->text().size() > 8;
    const bool passwordTooLong = m_password->text().size() > 8;
    const bool confirmTooLong = m_confirmPassword->text().size() > 8;
    const bool mismatch = m_registerMode &&
                          !m_confirmPassword->text().isEmpty() &&
                          m_password->text() != m_confirmPassword->text();
    m_username->setProperty("invalid", userTooLong);
    m_password->setProperty("invalid", passwordTooLong || mismatch);
    m_confirmPassword->setProperty("invalid", confirmTooLong || mismatch);
    for (QLineEdit* edit : {m_username, m_password, m_confirmPassword}) {
        edit->style()->unpolish(edit);
        edit->style()->polish(edit);
    }
    QStringList problems;
    if (userTooLong) {
        problems << QStringLiteral("用户名最多 8 个字符，当前 %1 个").arg(m_username->text().size());
    }
    if (passwordTooLong) {
        problems << QStringLiteral("密码最多 8 个字符，当前 %1 个").arg(m_password->text().size());
    }
    if (confirmTooLong) {
        problems << QStringLiteral("确认密码最多 8 个字符，当前 %1 个").arg(m_confirmPassword->text().size());
    }
    if (mismatch) {
        problems << QStringLiteral("两次输入的密码不一致");
    }
    if (!problems.isEmpty()) {
        m_status->setStyleSheet(QStringLiteral("color:#c94141;font-weight:700;"));
        m_status->setText(problems.join(QStringLiteral("；")) + QStringLiteral("。"));
    } else if (m_stack->currentIndex() == 1) {
        m_status->clear();
    }
}

void LoginDialog::login() {
    try {
        auto markInvalid = [](QLineEdit* edit, bool invalid) {
            edit->setProperty("invalid", invalid);
            edit->style()->unpolish(edit);
            edit->style()->polish(edit);
        };
        if (!m_accounts.usernameExists(m_username->text())) {
            markInvalid(m_username, true);
            markInvalid(m_password, false);
            m_status->setStyleSheet(QStringLiteral("color:#c94141;font-weight:700;"));
            m_status->setText(QStringLiteral("用户名不存在，请检查用户名或先注册账号。"));
            return;
        }
        if (!m_accounts.authenticate(m_username->text(), m_password->text())) {
            markInvalid(m_username, false);
            markInvalid(m_password, true);
            m_status->setStyleSheet(QStringLiteral("color:#c94141;font-weight:700;"));
            m_status->setText(QStringLiteral("账户存在，但密码不正确，请重新输入。"));
            return;
        }
        markInvalid(m_username, false);
        markInvalid(m_password, false);
        m_authenticatedUser = m_username->text().trimmed();
        accept();
    } catch (const std::exception& error) {
        m_status->setStyleSheet(QStringLiteral("color:#c94141;font-weight:700;"));
        m_status->setText(QString::fromUtf8(error.what()));
    }
}

void LoginDialog::registerAccount() {
    try {
        if (m_password->text() != m_confirmPassword->text()) {
            throw ValidationException(QStringLiteral("两次输入的密码不一致。"));
        }
        m_accounts.registerAccount(m_username->text(), m_password->text());
        m_authenticatedUser = m_username->text().trimmed();
        accept();
    } catch (const std::exception& error) {
        const QString message = QString::fromUtf8(error.what());
        if (message.contains(QStringLiteral("用户名已经存在"))) {
            m_username->setProperty("invalid", true);
            m_username->style()->unpolish(m_username);
            m_username->style()->polish(m_username);
        }
        m_status->setStyleSheet(QStringLiteral("color:#c94141;font-weight:700;"));
        m_status->setText(message);
    }
}

} // namespace craftflow::ui

