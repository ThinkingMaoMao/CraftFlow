#include "ui/ExpertDialog.h"

#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollBar>
#include <QTableWidget>
#include <QTextBrowser>
#include <QVBoxLayout>

#include <algorithm>
#include <optional>

namespace craftflow::ui {
namespace {

QString dialogTheme() {
    return QStringLiteral(R"QSS(
        QDialog { background: #f3f6fb; }
        QLabel#dialogTitle { color: #10233f; font-size: 24px; font-weight: 800; }
        QLabel#dialogSubtitle { color: #71829b; font-size: 12px; }
        QFrame#panel { background: #ffffff; border: 1px solid #dfe7f1; border-radius: 14px; }
        QLabel#panelTitle { color: #172d4d; font-size: 15px; font-weight: 750; }
        QLabel#muted { color: #7b8ca5; }
        QTextBrowser {
            background: #f8fafd; border: 1px solid #e0e8f1; border-radius: 12px;
            color: #243956; padding: 10px;
        }
        QLineEdit, QComboBox {
            background: #ffffff; border: 1px solid #d8e2ee; border-radius: 9px;
            padding: 9px 10px; color: #203654;
        }
        QLineEdit:focus, QComboBox:focus { border: 1px solid #2f6fed; }
        QPushButton {
            background: #ffffff; border: 1px solid #d8e2ee; border-radius: 8px;
            color: #314864; padding: 8px 13px; font-weight: 600;
        }
        QPushButton:hover { background: #f1f6fd; border-color: #b9cbff; }
        QPushButton[role="primary"] { background: #2f6fed; color: white; border-color: #2f6fed; }
        QPushButton[role="accent"] { background: #ff7a45; color: white; border-color: #ff7a45; }
        QPushButton:disabled { background: #eef2f7; color: #9eacbd; border-color: #e1e8f0; }
        QTableWidget {
            background: #ffffff; alternate-background-color: #f8fafd; border: none;
            selection-background-color: #e8f0ff; selection-color: #1d477e; outline: none;
        }
        QHeaderView::section {
            background: #f1f5fa; color: #62758f; border: none; padding: 7px;
            font-weight: 700;
        }
    )QSS");
}

void setMemberCell(QTableWidget* table, int row, int column,
                   const QString& text, const QVariant& id = {}) {
    auto* item = new QTableWidgetItem(text);
    if (id.isValid()) {
        item->setData(Qt::UserRole, id);
    }
    table->setItem(row, column, item);
}

std::optional<TeamMember> runMemberDialog(QWidget* parent, const TeamMember* existing) {
    QDialog dialog(parent);
    dialog.setWindowTitle(existing ? QStringLiteral("编辑协作成员") : QStringLiteral("新增协作成员"));
    dialog.setMinimumWidth(480);
    auto* root = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;
    form->setSpacing(11);
    auto* name = new QLineEdit(existing ? existing->name : QString());
    auto* role = new QComboBox;
    role->setEditable(true);
    role->addItems({QStringLiteral("项目负责人"), QStringLiteral("财务协同"),
                    QStringLiteral("采购协同"), QStringLiteral("选品协同"),
                    QStringLiteral("合规协同"), QStringLiteral("交付协同")});
    role->setCurrentText(existing ? existing->role : QStringLiteral("选品协同"));
    auto* specialty = new QLineEdit(existing ? existing->specialty : QString());
    specialty->setPlaceholderText(QStringLiteral("例如：应援棒供应商开发与成本谈判"));
    auto* active = new QCheckBox(QStringLiteral("当前参与项目协作"));
    active->setChecked(existing ? existing->active : true);
    form->addRow(QStringLiteral("成员姓名"), name);
    form->addRow(QStringLiteral("团队角色"), role);
    form->addRow(QStringLiteral("负责方向"), specialty);
    form->addRow(QString(), active);
    root->addLayout(form);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("保存成员"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    root->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted) {
        return std::nullopt;
    }
    TeamMember member;
    if (existing) {
        member.id = existing->id;
    }
    member.name = name->text();
    member.role = role->currentText();
    member.specialty = specialty->text();
    member.active = active->isChecked();
    return member;
}

} // namespace

ExpertDialog::ExpertDialog(CraftFlowService& service, QWidget* parent)
    : QDialog(parent), m_service(service) {
    setWindowTitle(QStringLiteral("CraftFlow · AI 专家团队会诊"));
    resize(1280, 820);
    setMinimumSize(1080, 700);
    setStyleSheet(dialogTheme());
    buildInterface();
    refreshMembers();
}

void ExpertDialog::buildInterface() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 22);
    root->setSpacing(14);

    auto* heading = new QHBoxLayout;
    auto* titles = new QVBoxLayout;
    auto* title = new QLabel(QStringLiteral("AI 专家团队会诊"));
    title->setObjectName(QStringLiteral("dialogTitle"));
    auto* subtitle = new QLabel(QStringLiteral(
        "1–10 人共享项目协作 · 财务 / 采购 / 选品 / 合规专家读取当前 CraftFlow 事实数据后给出协同建议"));
    subtitle->setObjectName(QStringLiteral("dialogSubtitle"));
    titles->addWidget(title);
    titles->addWidget(subtitle);
    heading->addLayout(titles);
    heading->addStretch();
    auto* localBadge = new QLabel(QStringLiteral("● 本地分析 · 不上传订单与报价"));
    localBadge->setStyleSheet(QStringLiteral(
        "background:#e5f7f1;color:#147d68;border-radius:11px;padding:5px 12px;font-weight:700;"));
    heading->addWidget(localBadge);
    root->addLayout(heading);

    auto* body = new QHBoxLayout;
    body->setSpacing(14);

    auto* teamPanel = new QFrame;
    teamPanel->setObjectName(QStringLiteral("panel"));
    teamPanel->setFixedWidth(305);
    auto* teamLayout = new QVBoxLayout(teamPanel);
    teamLayout->setContentsMargins(14, 14, 14, 14);
    teamLayout->setSpacing(9);
    auto* teamHeader = new QHBoxLayout;
    auto* teamTitle = new QLabel(QStringLiteral("协作团队"));
    teamTitle->setObjectName(QStringLiteral("panelTitle"));
    m_capacityLabel = new QLabel;
    m_capacityLabel->setStyleSheet(QStringLiteral(
        "background:#edf3ff;color:#2d5fc5;border-radius:9px;padding:3px 8px;font-weight:700;"));
    teamHeader->addWidget(teamTitle);
    teamHeader->addStretch();
    teamHeader->addWidget(m_capacityLabel);
    teamLayout->addLayout(teamHeader);
    auto* teamHint = new QLabel(QStringLiteral("同一个账号下由 1–10 名成员共享数据，成员可分工财务、采购、选品和交付。"));
    teamHint->setObjectName(QStringLiteral("muted"));
    teamHint->setWordWrap(true);
    teamLayout->addWidget(teamHint);
    m_memberTable = new QTableWidget(0, 3);
    m_memberTable->setHorizontalHeaderLabels(
        {QStringLiteral("成员"), QStringLiteral("角色"), QStringLiteral("负责方向")});
    m_memberTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_memberTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_memberTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_memberTable->setAlternatingRowColors(true);
    m_memberTable->setShowGrid(false);
    m_memberTable->verticalHeader()->setVisible(false);
    m_memberTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_memberTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_memberTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    teamLayout->addWidget(m_memberTable, 1);
    auto* memberButtons = new QHBoxLayout;
    m_addMemberButton = new QPushButton(QStringLiteral("＋ 成员"));
    auto* editMember = new QPushButton(QStringLiteral("编辑"));
    auto* deleteMember = new QPushButton(QStringLiteral("移除"));
    memberButtons->addWidget(m_addMemberButton);
    memberButtons->addWidget(editMember);
    memberButtons->addWidget(deleteMember);
    teamLayout->addLayout(memberButtons);
    auto* limitHint = new QLabel(QStringLiteral("容量限制：最多 10 人，至少保留 1 名启用成员。"));
    limitHint->setObjectName(QStringLiteral("muted"));
    limitHint->setWordWrap(true);
    teamLayout->addWidget(limitHint);
    body->addWidget(teamPanel);

    auto* chatPanel = new QFrame;
    chatPanel->setObjectName(QStringLiteral("panel"));
    auto* chatLayout = new QVBoxLayout(chatPanel);
    chatLayout->setContentsMargins(16, 14, 16, 14);
    chatLayout->setSpacing(10);
    auto* expertStrip = new QHBoxLayout;
    const QList<QPair<QString, QString>> experts = {
        {QStringLiteral("FIN 财务"), QStringLiteral("#edf3ff")},
        {QStringLiteral("BUY 采购"), QStringLiteral("#e8f7f2")},
        {QStringLiteral("SKU 选品"), QStringLiteral("#fff1e8")},
        {QStringLiteral("IP 合规"), QStringLiteral("#f2efff")},
        {QStringLiteral("PMO 协调"), QStringLiteral("#eef2f7")}
    };
    for (const auto& item : experts) {
        auto* label = new QLabel(item.first);
        label->setStyleSheet(QStringLiteral(
            "background:%1;color:#29415f;border-radius:10px;padding:5px 10px;font-weight:700;").arg(item.second));
        expertStrip->addWidget(label);
    }
    expertStrip->addStretch();
    auto* scopeLabel = new QLabel(QStringLiteral("会诊范围"));
    scopeLabel->setObjectName(QStringLiteral("muted"));
    m_scopeCombo = new QComboBox;
    m_scopeCombo->addItem(QStringLiteral("自动组队"), static_cast<int>(ExpertDomain::Auto));
    m_scopeCombo->addItem(QStringLiteral("财务专家"), static_cast<int>(ExpertDomain::Finance));
    m_scopeCombo->addItem(QStringLiteral("采购专家"), static_cast<int>(ExpertDomain::Procurement));
    m_scopeCombo->addItem(QStringLiteral("选品专家"), static_cast<int>(ExpertDomain::ProductSelection));
    m_scopeCombo->addItem(QStringLiteral("合规专家"), static_cast<int>(ExpertDomain::Compliance));
    expertStrip->addWidget(scopeLabel);
    expertStrip->addWidget(m_scopeCombo);
    chatLayout->addLayout(expertStrip);

    m_transcript = new QTextBrowser;
    m_transcript->setOpenExternalLinks(false);
    m_transcript->setHtml(QStringLiteral(
        "<div style='line-height:155%'>"
        "<p><b>项目协调员 · 会诊室已开启</b><br>"
        "这是一个本地多专家协同引擎：它会读取 CraftFlow 中当前的订单、供应商、报价、交付节点和团队名单，"
        "再让相关专家分别发表意见。数据不会发送到外部网络。</p>"
        "<p style='color:#7889a3'>你可以问：“分析当前订单的财务风险”“哪家供应商更稳妥”"
        "“下一批应援周边应该优先选什么”或“检查认证和版权问题”。</p></div>"));
    chatLayout->addWidget(m_transcript, 1);

    auto* quickRow = new QHBoxLayout;
    const QStringList quickQuestions = {
        QStringLiteral("分析财务风险"),
        QStringLiteral("采购供应商怎么选"),
        QStringLiteral("优先做什么选品"),
        QStringLiteral("检查认证和版权")
    };
    for (const QString& question : quickQuestions) {
        auto* button = new QPushButton(question);
        connect(button, &QPushButton::clicked, this, [this, question]() { askExperts(question); });
        quickRow->addWidget(button);
    }
    quickRow->addStretch();
    chatLayout->addLayout(quickRow);

    auto* inputRow = new QHBoxLayout;
    m_questionEdit = new QLineEdit;
    m_questionEdit->setPlaceholderText(QStringLiteral("向专家团队提问，例如：应援棒项目现在最该先解决什么问题？"));
    auto* sendButton = new QPushButton(QStringLiteral("发起会诊"), nullptr);
    sendButton->setProperty("role", QStringLiteral("primary"));
    inputRow->addWidget(m_questionEdit, 1);
    inputRow->addWidget(sendButton);
    chatLayout->addLayout(inputRow);
    auto* disclaimer = new QLabel(QStringLiteral(
        "提示：专家结论基于当前项目数据与透明规则，不替代注册会计师、律师、实验室检测或真实市场调研。"));
    disclaimer->setObjectName(QStringLiteral("muted"));
    disclaimer->setWordWrap(true);
    chatLayout->addWidget(disclaimer);
    body->addWidget(chatPanel, 1);
    root->addLayout(body, 1);

    connect(sendButton, &QPushButton::clicked, this, [this]() { askExperts(m_questionEdit->text()); });
    connect(m_questionEdit, &QLineEdit::returnPressed, this, [this]() { askExperts(m_questionEdit->text()); });
    connect(m_addMemberButton, &QPushButton::clicked, this, [this]() { addMember(); });
    connect(editMember, &QPushButton::clicked, this, [this]() { editSelectedMember(); });
    connect(deleteMember, &QPushButton::clicked, this, [this]() { deleteSelectedMember(); });
    connect(m_memberTable, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { editSelectedMember(); });
}

void ExpertDialog::refreshMembers() {
    const int count = static_cast<int>(m_service.teamMembers().size());
    const int active = static_cast<int>(std::count_if(
        m_service.teamMembers().cbegin(), m_service.teamMembers().cend(),
        [](const TeamMember& item) { return item.active; }));
    m_capacityLabel->setText(QStringLiteral("%1 / 10 人 · 启用 %2").arg(count).arg(active));
    m_addMemberButton->setEnabled(count < 10);
    m_memberTable->setRowCount(0);
    for (const TeamMember& member : m_service.teamMembers()) {
        const int row = m_memberTable->rowCount();
        m_memberTable->insertRow(row);
        setMemberCell(m_memberTable, row, 0, member.name + (member.active ? QString() : QStringLiteral("（停用）")),
                      member.id);
        setMemberCell(m_memberTable, row, 1, member.role);
        setMemberCell(m_memberTable, row, 2, member.specialty);
        m_memberTable->setRowHeight(row, 42);
    }
    m_memberTable->resizeColumnToContents(0);
    m_memberTable->resizeColumnToContents(1);
    m_memberTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
}

QString ExpertDialog::selectedMemberId() const {
    if (m_memberTable->currentRow() < 0) {
        return {};
    }
    const QTableWidgetItem* item = m_memberTable->item(m_memberTable->currentRow(), 0);
    return item ? item->data(Qt::UserRole).toString() : QString();
}

void ExpertDialog::addMember() {
    try {
        const auto member = runMemberDialog(this, nullptr);
        if (!member) {
            return;
        }
        m_service.addTeamMember(*member);
        refreshMembers();
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("新增团队成员"), QString::fromUtf8(error.what()));
    }
}

void ExpertDialog::editSelectedMember() {
    const QString id = selectedMemberId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("编辑团队成员"), QStringLiteral("请先选择一名成员。"));
        return;
    }
    try {
        const auto it = std::find_if(m_service.teamMembers().cbegin(), m_service.teamMembers().cend(),
                                     [&id](const TeamMember& item) { return item.id == id; });
        if (it == m_service.teamMembers().cend()) {
            throw ValidationException(QStringLiteral("选择的团队成员已经不存在。"));
        }
        const auto edited = runMemberDialog(this, &*it);
        if (!edited) {
            return;
        }
        m_service.updateTeamMember(*edited);
        refreshMembers();
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("编辑团队成员"), QString::fromUtf8(error.what()));
    }
}

void ExpertDialog::deleteSelectedMember() {
    const QString id = selectedMemberId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("移除团队成员"), QStringLiteral("请先选择一名成员。"));
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("移除团队成员"),
            QStringLiteral("确定从本地协作团队中移除这名成员吗？"), QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    try {
        m_service.removeTeamMember(id);
        refreshMembers();
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("移除团队成员"), QString::fromUtf8(error.what()));
    }
}

void ExpertDialog::appendUserMessage(const QString& question) {
    m_transcript->append(QStringLiteral(
        "<div style='margin:10px 0 8px 80px;padding:10px 12px;background:#2f6fed;color:white;"
        "border-radius:10px'><b>项目成员</b><br>%1</div>").arg(question.toHtmlEscaped()));
}

void ExpertDialog::appendExpertOpinion(const ExpertOpinion& opinion) {
    QColor accent("#2f6fed");
    if (opinion.badge == QStringLiteral("FIN")) accent = QColor("#2f6fed");
    if (opinion.badge == QStringLiteral("BUY")) accent = QColor("#16866f");
    if (opinion.badge == QStringLiteral("SKU")) accent = QColor("#e36d35");
    if (opinion.badge == QStringLiteral("IP")) accent = QColor("#7467f2");
    if (opinion.badge == QStringLiteral("PMO")) accent = QColor("#52637d");
    QString content = opinion.content.toHtmlEscaped();
    content.replace('\n', QStringLiteral("<br>"));
    m_transcript->append(QStringLiteral(
        "<div style='margin:8px 70px 8px 0;padding:11px 13px;background:#ffffff;"
        "border-left:4px solid %1;border-radius:9px'>"
        "<span style='background:%1;color:white;border-radius:8px;padding:3px 7px;font-weight:700'>%2</span> "
        "<b>%3</b> <span style='color:#8190a7'>· %4</span><br><br>%5</div>")
        .arg(accent.name(), opinion.badge.toHtmlEscaped(), opinion.expertName.toHtmlEscaped(),
             opinion.role.toHtmlEscaped(), content));
}

void ExpertDialog::askExperts(const QString& question) {
    const QString trimmed = question.trimmed();
    if (trimmed.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("专家会诊"), QStringLiteral("请先输入要分析的问题。"));
        return;
    }
    try {
        const auto domain = static_cast<ExpertDomain>(m_scopeCombo->currentData().toInt());
        const QVector<ExpertOpinion> opinions = m_engine.consult(trimmed, domain, m_service);
        appendUserMessage(trimmed);
        for (const ExpertOpinion& opinion : opinions) {
            appendExpertOpinion(opinion);
        }
        m_transcript->verticalScrollBar()->setValue(m_transcript->verticalScrollBar()->maximum());
        m_questionEdit->clear();
        m_questionEdit->setFocus();
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("专家会诊"), QString::fromUtf8(error.what()));
    }
}

} // namespace craftflow::ui

