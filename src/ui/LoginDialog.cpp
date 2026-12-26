#include "ui/LoginDialog.h"
#include "ui/ClickSoundPlayer.h"
#include "ui/LightPalette.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QScrollArea>
#include <QSettings>
#include <QPushButton>
#include <QStackedWidget>
#include <QStyle>
#include <QVBoxLayout>

namespace craftflow::ui {

LoginDialog::LoginDialog(AccountService& accounts, QWidget* parent)
    : LoginDialog(accounts, QString(), parent) {}

LoginDialog::LoginDialog(AccountService& accounts, const QString& dataDirectory, QWidget* parent)
    : QDialog(parent), m_accounts(accounts) {
    if (!dataDirectory.isEmpty()) {
        m_soundPlayer = new ClickSoundPlayer(dataDirectory, this);
        m_soundPlayer->setEnabled(
            QSettings().value(QStringLiteral("ui/clickSound"), true).toBool());
    }
    setWindowTitle(QStringLiteral("CraftFlow 团队账号"));
    installLightPalette();
    resize(820, 532);
    setMinimumSize(720, 440);
    const int opacity = qBound(65, QSettings().value(QStringLiteral("ui/glassOpacity"), 82).toInt(), 98);
    setStyleSheet(QStringLiteral(R"QSS(
        * { font-family:"Microsoft YaHei UI", "Segoe UI"; font-size:14px; color:#182e4d; }
        QDialog { background:#e5efff; border-image:url(:/ui/backdrop.svg) 0 0 0 0 stretch stretch; }
        QFrame#loginCard {
            background:rgba(255,255,255,%1); border:1px solid white; border-radius:24px;
        }
        QScrollArea, QStackedWidget, QLabel { background:transparent; border:none; }
        QLabel#brand { font-size:26px; font-weight:800; }
        QLabel#subtitle { color:#506785; font-size:14px; }
        QLabel#headline { font-weight:700; font-size:20px; }
        QLabel#formTitle { font-size:24px; font-weight:700; }
        QLabel#fieldLabel { color:#415b7b; font-size:13px; font-weight:600; }
        QLineEdit {
            background:rgba(255,255,255,210); border:1px solid #cbd9ed; border-radius:10px;
            padding:10px 12px; color:#172f51; selection-background-color:#2e60e8;
        }
        QLineEdit:focus { border-color:#2e60e8; background:white; }
        QLineEdit[invalid="true"] { border-color:#d23f52; background:#fff3f3; color:#ad2941; }
        QPushButton {
            background:rgba(255,255,255,218); border:1px solid #cedbf0; border-radius:11px;
            padding:11px 16px; color:#294e86; font-size:15px; font-weight:600;
        }
        QPushButton:hover, QPushButton:focus { background:#edf4ff; border-color:#8eaffc; }
        QPushButton[role="primary"] {
            background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #4379fa,stop:1 #294fda);
            color:white; border-color:#3262ea;
        }
        QPushButton[role="primary"]:hover { background:#2455d8; }
        QPushButton[role="primary"]:pressed { background:#1645bf; }
    )QSS").arg(opacity * 255 / 100));

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(26, 24, 24, 24);
    root->setSpacing(22);
    auto* identity = new QVBoxLayout;
    identity->setSpacing(7);
    identity->setContentsMargins(10, 14, 8, 24);
    auto* wordmark = new QHBoxLayout;
    wordmark->setSpacing(10);
    auto* icon = new QLabel;
    icon->setPixmap(QIcon(QStringLiteral(":/ui/mark.svg")).pixmap(QSize(40,40)));
    auto* brand = new QLabel(QStringLiteral("CraftFlow"));
    brand->setObjectName(QStringLiteral("brand"));
    wordmark->addWidget(icon);
    wordmark->addWidget(brand);
    wordmark->addStretch();
    identity->addLayout(wordmark);
    auto* art = new QLabel;
    art->setPixmap(QPixmap(QStringLiteral(":/ui/dispatch.svg")));
    art->setScaledContents(true);
    art->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    art->setMaximumSize(360, 300);
    identity->addStretch(1);
    identity->addWidget(art, 15);
    auto* headline = new QLabel(QStringLiteral("跨境定制订单协同"));
    headline->setObjectName(QStringLiteral("headline"));
    headline->setAlignment(Qt::AlignCenter);
    identity->addWidget(headline);
    auto* subtitle = new QLabel(QStringLiteral("从客户询盘到交付，和团队一起跟进"));
    subtitle->setObjectName(QStringLiteral("subtitle"));
    subtitle->setAlignment(Qt::AlignCenter);
    identity->addWidget(subtitle);
    identity->addStretch(1);
    root->addLayout(identity, 9);

    auto* card = new QFrame;
    card->setObjectName(QStringLiteral("loginCard"));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(30, 22, 30, 22);
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->viewport()->setAutoFillBackground(false);

    m_stack = new QStackedWidget;

    auto* choicePage = new QWidget;
    auto* choiceLayout = new QVBoxLayout(choicePage);
    choiceLayout->setContentsMargins(4, 4, 4, 4);
    choiceLayout->setSpacing(14);
    auto* choiceHint = new QLabel(QStringLiteral("欢迎使用 CraftFlow"));
    choiceHint->setObjectName(QStringLiteral("formTitle"));
    auto* choiceSub = new QLabel(QStringLiteral("登录团队账号，或注册一个新账号。"));
    choiceSub->setObjectName(QStringLiteral("subtitle"));
    choiceSub->setWordWrap(true);
    choiceLayout->addStretch();
    choiceLayout->addWidget(choiceHint);
    choiceLayout->addWidget(choiceSub);
    choiceLayout->addSpacing(20);
    auto* chooseLogin = new QPushButton(QStringLiteral("登录账号"));
    chooseLogin->setProperty("role", QStringLiteral("primary"));
    chooseLogin->setMinimumHeight(46);
    auto* chooseRegister = new QPushButton(QStringLiteral("注册账号"));
    chooseRegister->setProperty("role", QStringLiteral("accent"));
    chooseRegister->setMinimumHeight(46);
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
    formLayout->addStretch();
    auto* userLabel = new QLabel(QStringLiteral("用户名（最多 8 个字符）"));
    userLabel->setObjectName(QStringLiteral("fieldLabel"));
    m_username = new QLineEdit;
    m_username->setMaxLength(64);
    m_username->setPlaceholderText(QStringLiteral("输入用户名"));
    auto* passLabel = new QLabel(QStringLiteral("密码（最多 8 个字符）"));
    passLabel->setObjectName(QStringLiteral("fieldLabel"));
    m_password = new QLineEdit;
    m_password->setMaxLength(64);
    m_password->setPlaceholderText(QStringLiteral("输入密码"));
    m_password->setEchoMode(QLineEdit::Password);
    m_confirmPassword = new QLineEdit;
    m_confirmPassword->setMaxLength(64);
    m_confirmPassword->setEchoMode(QLineEdit::Password);
    m_confirmPassword->setPlaceholderText(QStringLiteral("再次输入密码"));
    m_status = new QLabel;
    m_status->setWordWrap(true);
    m_status->setMinimumHeight(24);
    m_status->setTextFormat(Qt::PlainText);
    m_confirmPassword->setAccessibleName(QStringLiteral("确认密码"));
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
    formLayout->addStretch();
    m_stack->addWidget(formPage);
    scroll->setWidget(m_stack);
    m_stack->setAutoFillBackground(false);
    layout->addWidget(scroll);
    root->addWidget(card, 11);
    for (auto* button : {chooseLogin, chooseRegister, backButton, m_submitButton}) {
        button->setCursor(Qt::PointingHandCursor);
        button->setAutoDefault(false);
    }
    chooseLogin->setDefault(true);

    connect(chooseLogin, &QPushButton::clicked, this, [this]() { showLoginForm(); });
    connect(chooseRegister, &QPushButton::clicked, this, [this]() { showRegisterForm(); });
    connect(backButton, &QPushButton::clicked, this, [this]() {
        m_stack->setCurrentIndex(0);
        m_password->clear();
        m_confirmPassword->clear();
        m_status->clear();
    });
    connect(m_submitButton, &QPushButton::clicked, this,
            [this]() { submitCurrentForm(); });
    connect(m_username, &QLineEdit::returnPressed, this, [this]() { m_password->setFocus(); });
    connect(m_password, &QLineEdit::returnPressed, this, [this]() {
        if (m_registerMode) m_confirmPassword->setFocus();
        else submitCurrentForm();
    });
    connect(m_confirmPassword, &QLineEdit::returnPressed, this, [this]() { submitCurrentForm(); });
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
        m_status->setText(problems.first() + QStringLiteral("。"));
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

