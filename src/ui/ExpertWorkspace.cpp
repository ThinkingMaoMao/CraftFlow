#include "ui/ExpertWorkspace.h"

#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QTextBrowser>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>
#include <optional>

namespace craftflow::ui {
namespace {

QString pageStyle() {
    return QStringLiteral(R"QSS(
        QFrame#introBanner {
            background: #e9f1ff; border: 1px solid #cbddfc; border-radius: 13px;
        }
        QLabel#introTitle { color: #173861; font-size: 15px; font-weight: 750; }
        QLabel#introBody { color: #536b8c; font-size: 12px; }
        QFrame#workspacePanel {
            background: #ffffff; border: 1px solid #dfe7f1; border-radius: 14px;
        }
        QLabel#panelTitle { color: #172d4d; font-size: 15px; font-weight: 750; }
        QLabel#muted { color: #7b8ca5; }
        QTextBrowser {
            background: #f8fafd; border: 1px solid #e0e8f1; border-radius: 12px;
            color: #243956; padding: 10px;
        }
        QLineEdit, QComboBox {
            background: #ffffff; border: 1px solid #d8e2ee; border-radius: 9px;
            padding: 8px 10px; color: #203654;
        }
        QLineEdit:focus, QComboBox:focus { border: 1px solid #2f6fed; }
        QPushButton {
            background: #ffffff; border: 1px solid #d8e2ee; border-radius: 8px;
            color: #314864; padding: 7px 12px; font-weight: 600;
        }
        QPushButton:hover { background: #f1f6fd; border-color: #b9cbff; }
        QPushButton[role="primary"] { background: #2f6fed; color: white; border-color: #2f6fed; }
        QPushButton[role="accent"] { background: #ff7a45; color: white; border-color: #ff7a45; }
        QPushButton:disabled { background: #eef2f7; color: #9eacbd; border-color: #e1e8f0; }
        QTreeWidget {
            background: #ffffff; border: 1px solid #e3eaf2; border-radius: 9px;
            outline: none; padding: 4px;
        }
        QTreeWidget::item { height: 34px; border-radius: 6px; padding-left: 4px; }
        QTreeWidget::item:selected { background: #e8f0ff; color: #1d477e; }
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

QFrame* makePanel(QWidget* parent = nullptr) {
    auto* panel = new QFrame(parent);
    panel->setObjectName(QStringLiteral("workspacePanel"));
    return panel;
}

void setMemberCell(QTableWidget* table, int row, int column,
                   const QString& text, const QVariant& id = {}) {
    auto* item = new QTableWidgetItem(text);
    if (id.isValid()) {
        item->setData(Qt::UserRole, id);
    }
    table->setItem(row, column, item);
}

QColor badgeColor(const QString& badge) {
    if (badge == QStringLiteral("BUY")) return QColor("#16866f");
    if (badge == QStringLiteral("SKU")) return QColor("#e36d35");
    if (badge == QStringLiteral("IP")) return QColor("#7467f2");
    if (badge == QStringLiteral("PMO")) return QColor("#52637d");
    if (badge == QStringLiteral("USER")) return QColor("#2f6fed");
    return QColor("#2f6fed");
}

bool containsAny(const QString& text, const QStringList& keywords) {
    return std::any_of(keywords.cbegin(), keywords.cend(),
                       [&text](const QString& keyword) {
                           return text.contains(keyword, Qt::CaseInsensitive);
                       });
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

ExpertWorkspace::ExpertWorkspace(CraftFlowService& service,
                                 std::function<QString()> createProjectCallback,
                                 std::function<void()> changedCallback,
                                 std::function<void()> returnToInboxCallback,
                                 QWidget* parent)
    : QWidget(parent),
      m_service(service),
      m_createProjectCallback(std::move(createProjectCallback)),
      m_changedCallback(std::move(changedCallback)),
      m_returnToInboxCallback(std::move(returnToInboxCallback)) {
    setStyleSheet(pageStyle());
    buildInterface();
    reload();
}

void ExpertWorkspace::buildInterface() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 22, 28, 28);
    root->setSpacing(14);

    auto* intro = new QFrame;
    intro->setObjectName(QStringLiteral("introBanner"));
    auto* introLayout = new QHBoxLayout(intro);
    introLayout->setContentsMargins(18, 12, 18, 12);
    auto* introText = new QVBoxLayout;
    auto* introTitle = new QLabel(QStringLiteral("AI 行动规划 · 当前出口项目下的专家讨论与任务生成"));
    introTitle->setObjectName(QStringLiteral("introTitle"));
    auto* introBody = new QLabel(QStringLiteral(
        "左侧是当前出口项目的多个对话，每个对话可单独选择财务、采购、选品、合规专家。"
        "专家依据内置规则读取当前项目的产品规格、预算、供应商、报价和任务，不是在线大模型；把软件复制给别人后仍可离线分析，不需要 API Key。"
        "“为当前项目生成行动清单”会把建议保存为带负责人和期限的正式任务。"));
    introBody->setObjectName(QStringLiteral("introBody"));
    introBody->setWordWrap(true);
    introText->addWidget(introTitle);
    introText->addWidget(introBody);
    introLayout->addLayout(introText, 1);
    auto* localBadge = new QLabel(QStringLiteral("● 内置专家规则 · 离线可用"));
    localBadge->setStyleSheet(QStringLiteral(
        "background:#e5f7f1;color:#147d68;border-radius:11px;padding:5px 11px;font-weight:700;"));
    introLayout->addWidget(localBadge);
    root->addWidget(intro);

    auto* body = new QHBoxLayout;
    body->setSpacing(14);

    auto* left = makePanel();
    left->setFixedWidth(300);
    auto* leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(14, 14, 14, 14);
    leftLayout->setSpacing(9);
    auto* leftHeader = new QHBoxLayout;
    auto* leftTitle = new QLabel(QStringLiteral("项目与对话"));
    leftTitle->setObjectName(QStringLiteral("panelTitle"));
    auto* localHint = new QLabel(QStringLiteral("随项目自动保存"));
    localHint->setObjectName(QStringLiteral("muted"));
    leftHeader->addWidget(leftTitle);
    leftHeader->addStretch();
    leftHeader->addWidget(localHint);
    leftLayout->addLayout(leftHeader);

    auto* createRow = new QHBoxLayout;
    m_newProjectButton = new QPushButton(QStringLiteral("＋ 新建项目"));
    m_newProjectButton->setProperty("role", QStringLiteral("accent"));
    m_newConversationButton = new QPushButton(QStringLiteral("＋ 新建对话"));
    m_newConversationButton->setProperty("role", QStringLiteral("primary"));
    createRow->addWidget(m_newProjectButton);
    createRow->addWidget(m_newConversationButton);
    leftLayout->addLayout(createRow);
    auto* createHint = new QLabel(QStringLiteral(
        "点击“新建项目”可滚动选择客户询盘或正式项目，并为所选项目创建一个新对话。"
        "项目立项中的“AI 分析是否可接”会自动选择对应询盘并创建评估对话。"));
    createHint->setObjectName(QStringLiteral("muted"));
    createHint->setWordWrap(true);
    leftLayout->addWidget(createHint);

    m_sessionTree = new QTreeWidget;
    m_sessionTree->setHeaderHidden(true);
    m_sessionTree->setIndentation(16);
    m_sessionTree->setRootIsDecorated(true);
    leftLayout->addWidget(m_sessionTree, 1);

    auto* editRow = new QHBoxLayout;
    auto* rename = new QPushButton(QStringLiteral("重命名"));
    auto* remove = new QPushButton(QStringLiteral("删除对话"));
    auto* deleteProject = new QPushButton(QStringLiteral("删除当前项目"));
    editRow->addWidget(rename);
    editRow->addWidget(remove);
    editRow->addWidget(deleteProject);
    leftLayout->addLayout(editRow);

    auto* teamButton = new QPushButton;
    m_teamButtonText = new QLabel(QStringLiteral("协作团队 0/10 · 管理"));
    m_teamButtonText->setStyleSheet(QStringLiteral("color:#294766;font-weight:700;"));
    auto* teamLayout = new QHBoxLayout(teamButton);
    teamLayout->setContentsMargins(10, 5, 10, 5);
    teamLayout->addWidget(m_teamButtonText);
    leftLayout->addWidget(teamButton);
    auto* limitHint = new QLabel(QStringLiteral("1–10 人共享项目，至少保留一名启用成员"));
    limitHint->setObjectName(QStringLiteral("muted"));
    leftLayout->addWidget(limitHint);
    body->addWidget(left);

    auto* right = makePanel();
    auto* rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(16, 14, 16, 14);
    rightLayout->setSpacing(10);
    auto* chatHeader = new QHBoxLayout;
    auto* chatTitles = new QVBoxLayout;
    m_sessionTitle = new QLabel(QStringLiteral("请选择一个对话"));
    m_sessionTitle->setObjectName(QStringLiteral("panelTitle"));
    m_sessionMeta = new QLabel(QStringLiteral("每个对话独立保存专家选择与聊天内容"));
    m_sessionMeta->setObjectName(QStringLiteral("muted"));
    chatTitles->addWidget(m_sessionTitle);
    chatTitles->addWidget(m_sessionMeta);
    chatHeader->addLayout(chatTitles);
    chatHeader->addStretch();
    auto* expertLabel = new QLabel(QStringLiteral("本对话选择专家"));
    expertLabel->setObjectName(QStringLiteral("muted"));
    m_scopeCombo = new QComboBox;
    m_scopeCombo->addItem(QStringLiteral("自动组队"), static_cast<int>(ExpertDomain::Auto));
    m_scopeCombo->addItem(QStringLiteral("财务专家"), static_cast<int>(ExpertDomain::Finance));
    m_scopeCombo->addItem(QStringLiteral("采购专家"), static_cast<int>(ExpertDomain::Procurement));
    m_scopeCombo->addItem(QStringLiteral("选品专家"), static_cast<int>(ExpertDomain::ProductSelection));
    m_scopeCombo->addItem(QStringLiteral("合规专家"), static_cast<int>(ExpertDomain::Compliance));
    m_scopeCombo->setMinimumWidth(150);
    chatHeader->addWidget(expertLabel);
    chatHeader->addWidget(m_scopeCombo);
    rightLayout->addLayout(chatHeader);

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
    rightLayout->addLayout(expertStrip);

    m_transcript = new QTextBrowser;
    m_transcript->setOpenExternalLinks(false);
    rightLayout->addWidget(m_transcript, 1);

    auto* quickRow = new QHBoxLayout;
    const QStringList quickQuestions = {
        QStringLiteral("分析当前财务风险"),
        QStringLiteral("采购供应商怎么选"),
        QStringLiteral("现在优先做什么选品"),
        QStringLiteral("检查认证和版权合规")
    };
    for (const QString& question : quickQuestions) {
        auto* button = new QPushButton(question);
        connect(button, &QPushButton::clicked, this, [this, question]() { askExperts(question); });
        quickRow->addWidget(button);
    }
    auto* planButton = new QPushButton(QStringLiteral("为当前项目生成行动清单"));
    planButton->setProperty("role", QStringLiteral("accent"));
    connect(planButton, &QPushButton::clicked, this, [this]() { generateActionPlan(); });
    quickRow->addWidget(planButton);
    auto* returnButton = new QPushButton(QStringLiteral("返回项目立项"));
    connect(returnButton, &QPushButton::clicked, this, [this]() {
        if (m_returnToInboxCallback) m_returnToInboxCallback();
    });
    quickRow->addWidget(returnButton);
    quickRow->addStretch();
    rightLayout->addLayout(quickRow);

    auto* inputRow = new QHBoxLayout;
    m_questionEdit = new QLineEdit;
    m_questionEdit->setPlaceholderText(QStringLiteral("在当前对话中向所选专家提问…"));
    auto* sendButton = new QPushButton(QStringLiteral("发送给专家"));
    sendButton->setProperty("role", QStringLiteral("primary"));
    inputRow->addWidget(m_questionEdit, 1);
    inputRow->addWidget(sendButton);
    rightLayout->addLayout(inputRow);
    auto* disclaimer = new QLabel(QStringLiteral(
        "专家结论基于当前项目事实与透明规则，不替代注册会计师、律师、实验室检测或真实市场调研。"));
    disclaimer->setObjectName(QStringLiteral("muted"));
    disclaimer->setWordWrap(true);
    rightLayout->addWidget(disclaimer);
    body->addWidget(right, 1);
    root->addLayout(body, 1);

    connect(m_newProjectButton, &QPushButton::clicked, this, [this]() { addProject(); });
    connect(m_newConversationButton, &QPushButton::clicked, this, [this]() { addConversation(); });
    connect(rename, &QPushButton::clicked, this, [this]() { renameActiveSession(); });
    connect(remove, &QPushButton::clicked, this, [this]() { deleteActiveSession(); });
    connect(deleteProject, &QPushButton::clicked, this, [this]() { deleteCurrentProject(); });
    connect(teamButton, &QPushButton::clicked, this, [this]() { openTeamManager(); });
    connect(m_scopeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { updateExpertSelection(); });
    connect(m_questionEdit, &QLineEdit::returnPressed,
            this, [this]() { askExperts(m_questionEdit->text()); });
    connect(sendButton, &QPushButton::clicked,
            this, [this]() { askExperts(m_questionEdit->text()); });
    connect(m_sessionTree, &QTreeWidget::currentItemChanged, this,
            [this](QTreeWidgetItem* current, QTreeWidgetItem*) {
                if (!current) {
                    return;
                }
                const QString id = current->data(0, Qt::UserRole).toString();
                if (!id.isEmpty()) {
                    selectSession(id);
                } else {
                    const QString projectId = current->data(0, Qt::UserRole + 2).toString();
                    if (!projectId.isEmpty()) {
                        try {
                            QString sessionId;
                            for (const ExpertSession& session : m_service.expertSessions()) {
                                if (session.projectId == projectId) {
                                    sessionId = session.id;
                                    break;
                                }
                            }
                            if (sessionId.isEmpty()) {
                                const RfqOrder& project = m_service.requireOrder(projectId);
                                sessionId = m_service.addExpertSession(
                                    project.id, project.title, QStringLiteral("新对话"), 0);
                            }
                            m_activeProjectId = projectId;
                            m_activeSessionId = sessionId;
                            refreshSessions(sessionId);
                        } catch (const std::exception& error) {
                            QMessageBox::critical(this, QStringLiteral("选择项目"), QString::fromUtf8(error.what()));
                        }
                    }
                }
            });
    connect(m_sessionTree, &QTreeWidget::itemDoubleClicked, this,
            [this](QTreeWidgetItem* item, int) {
                if (item && item->data(0, Qt::UserRole).toString().isEmpty() && item->childCount() > 0) {
                    m_sessionTree->setCurrentItem(item->child(0));
                }
            });
}

void ExpertWorkspace::reload() {
    refreshSessions(m_activeSessionId);
    const int count = static_cast<int>(m_service.teamMembers().size());
    m_teamButtonText->setText(QStringLiteral("协作团队 %1/10 · 点击管理成员").arg(count));
}

void ExpertWorkspace::setActiveProject(const QString& projectId) {
    m_activeProjectId = projectId;
    if (m_activeProjectId.isEmpty()) {
        m_activeSessionId.clear();
        refreshSessions();
        return;
    }
    const auto existing = std::find_if(m_service.expertSessions().cbegin(), m_service.expertSessions().cend(),
                                       [this](const ExpertSession& session) {
                                           return session.projectId == m_activeProjectId;
                                       });
    if (existing == m_service.expertSessions().cend()) {
        try {
            const RfqOrder& project = m_service.requireOrder(m_activeProjectId);
            m_activeSessionId = m_service.addExpertSession(
                project.id, project.title, QStringLiteral("新对话"), 0);
        } catch (const std::exception&) {
            m_activeSessionId.clear();
        }
    }
    refreshSessions(m_activeSessionId);
}

void ExpertWorkspace::analyzeInquiry(const QString& projectId) {
    try {
        RfqOrder inquiry = m_service.requireOrder(projectId);
        setActiveProject(projectId);
        const QString sessionTitle = QStringLiteral("询盘是否可接评估");
        QString sessionId;
        for (const ExpertSession& session : m_service.expertSessions()) {
            if (session.projectId == projectId && session.title == sessionTitle) {
                sessionId = session.id;
                break;
            }
        }
        if (sessionId.isEmpty()) {
            sessionId = m_service.addExpertSession(
                inquiry.id, inquiry.title, sessionTitle, 0);
        }
        m_activeSessionId = sessionId;
        refreshSessions(sessionId);

        const QString question = QStringLiteral(
            "这条客户询盘是否值得接？请从产品可行性、预算与成本、供应商能力、交期、认证和版权风险综合判断。");
        const QVector<ExpertOpinion> opinions = m_engine.consult(question, ExpertDomain::Auto, m_service);
        ExpertChatMessage userMessage;
        userMessage.sessionId = sessionId;
        userMessage.senderType = QStringLiteral("user");
        userMessage.senderName = QStringLiteral("项目负责人");
        userMessage.badge = QStringLiteral("USER");
        userMessage.content = question;
        userMessage.createdAt = QDateTime::currentDateTime();
        m_service.addExpertMessage(userMessage);
        appendUserMessage(question);
        for (const ExpertOpinion& opinion : opinions) {
            ExpertChatMessage message;
            message.sessionId = sessionId;
            message.senderType = opinion.badge == QStringLiteral("PMO")
                ? QStringLiteral("coordinator") : QStringLiteral("expert");
            message.senderName = opinion.expertName;
            message.badge = opinion.badge;
            message.content = opinion.content;
            message.createdAt = QDateTime::currentDateTime();
            m_service.addExpertMessage(message);
            appendExpertMessage(opinion.expertName, opinion.badge, opinion.role, opinion.content);
        }

        QStringList issues;
        if (inquiry.buyer.trimmed().isEmpty() || inquiry.buyer == QStringLiteral("待确认客户")) {
            issues << QStringLiteral("采购方尚未确认");
        }
        if (inquiry.unitBudget <= 0.0) issues << QStringLiteral("目标预算缺失");
        if (!inquiry.targetDate.isValid() || inquiry.targetDate <= QDate::currentDate()) {
            issues << QStringLiteral("目标交期无效或已经过期");
        }
        const QString requirementText = inquiry.customization + '\n' + inquiry.notes;
        if (inquiry.category.contains(QStringLiteral("应援棒")) &&
            !(requirementText.contains(QStringLiteral("CE")) &&
              requirementText.contains(QStringLiteral("RoHS")))) {
            issues << QStringLiteral("应援棒电子认证 CE/RoHS 要求不完整");
        }
        if (inquiry.category.contains(QStringLiteral("小卡")) &&
            !containsAny(requirementText, {QStringLiteral("授权"), QStringLiteral("原创")})) {
            issues << QStringLiteral("小卡原创或肖像授权要求不明确");
        }
        if (inquiry.category.contains(QStringLiteral("派对")) &&
            !requirementText.contains(QStringLiteral("EN71"))) {
            issues << QStringLiteral("派对用品 EN71 要求未明确");
        }
        const auto recommendations = m_service.recommendSuppliers(inquiry);
        if (recommendations.empty() || recommendations.front().score < 45.0) {
            issues << QStringLiteral("当前供应商库缺少高匹配候选");
        }

        QString assessment;
        QString reason;
        if (issues.size() >= 2) {
            assessment = QStringLiteral("建议补充后再接");
            reason = issues.join(QStringLiteral("；"));
        } else if (!issues.isEmpty()) {
            assessment = QStringLiteral("建议补充后再接");
            reason = issues.join(QStringLiteral("；"));
        } else {
            assessment = QStringLiteral("建议接");
            reason = QStringLiteral("客户、预算、交期、合规要求和供应商能力未发现关键缺口");
        }
        inquiry.aiAssessment = assessment;
        inquiry.aiAssessmentReason = reason;
        m_service.updateOrder(inquiry);

        const QString finalMessage = QStringLiteral(
            "【AI 可接性结论：%1】\n%2\n\n请点击“返回项目立项”。只有结论为“建议接”的询盘，才会启用“确认询盘并立项”按钮。")
            .arg(assessment, reason);
        ExpertChatMessage decision;
        decision.sessionId = sessionId;
        decision.senderType = QStringLiteral("coordinator");
        decision.senderName = QStringLiteral("项目协调员");
        decision.badge = QStringLiteral("DEC");
        decision.content = finalMessage;
        decision.createdAt = QDateTime::currentDateTime();
        m_service.addExpertMessage(decision);
        appendExpertMessage(decision.senderName, decision.badge, QStringLiteral("询盘结论"), finalMessage);
        m_transcript->verticalScrollBar()->setValue(m_transcript->verticalScrollBar()->maximum());
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("AI 分析询盘"), QString::fromUtf8(error.what()));
    }
}

void ExpertWorkspace::refreshSessions(const QString& preferredId) {
    const QSignalBlocker blocker(m_sessionTree);
    m_sessionTree->clear();
    QTreeWidgetItem* preferredItem = nullptr;
    QTreeWidgetItem* firstSessionItem = nullptr;
    for (const RfqOrder& project : m_service.orders()) {
        auto* projectItem = new QTreeWidgetItem(m_sessionTree);
        projectItem->setText(0, project.projectType + QStringLiteral(" · ") +
                                 project.title + QStringLiteral(" · ") + project.status);
        projectItem->setData(0, Qt::UserRole + 1, QStringLiteral("project"));
        projectItem->setData(0, Qt::UserRole + 2, project.id);
        QFont projectFont = projectItem->font(0);
        projectFont.setBold(true);
        projectItem->setFont(0, projectFont);
        projectItem->setExpanded(true);
        bool hasSession = false;
        for (const ExpertSession& session : m_service.expertSessions()) {
            if (session.projectId != project.id) {
                continue;
            }
            hasSession = true;
            auto* child = new QTreeWidgetItem(projectItem);
            child->setText(0, session.title + QStringLiteral(" · ") + expertDomainLabel(
                static_cast<ExpertDomain>(session.expertDomain)));
            child->setData(0, Qt::UserRole, session.id);
            if (session.id == preferredId || (preferredId.isEmpty() && session.id == m_activeSessionId)) {
                preferredItem = child;
            }
            if (!firstSessionItem) {
                firstSessionItem = child;
            }
        }
        if (!hasSession) {
            auto* empty = new QTreeWidgetItem(projectItem);
            empty->setText(0, QStringLiteral("暂无对话 · 点击项目节点创建"));
            empty->setData(0, Qt::UserRole + 2, project.id);
        }
    }
    QTreeWidgetItem* target = preferredItem ? preferredItem : firstSessionItem;
    if (target) {
        m_sessionTree->setCurrentItem(target);
        const QString targetId = target->data(0, Qt::UserRole).toString();
        selectSession(targetId);
    } else {
        m_activeSessionId.clear();
        renderActiveSession();
    }
}

QString ExpertWorkspace::selectedProjectName() const {
    QTreeWidgetItem* item = m_sessionTree->currentItem();
    if (!item) {
        return QStringLiteral("默认项目");
    }
    if (item->parent()) {
        return item->parent()->text(0);
    }
    return item->text(0);
}

QString ExpertWorkspace::activeSessionId() const {
    return m_activeSessionId;
}

void ExpertWorkspace::selectSession(const QString& sessionId) {
    if (sessionId.isEmpty()) {
        return;
    }
    const auto it = std::find_if(m_service.expertSessions().cbegin(), m_service.expertSessions().cend(),
                                 [&sessionId](const ExpertSession& item) { return item.id == sessionId; });
    if (it == m_service.expertSessions().cend()) {
        return;
    }
    m_activeSessionId = sessionId;
    m_loadingSession = true;
    const ExpertSession session = *it;
    m_sessionTitle->setText(session.projectName + QStringLiteral(" / ") + session.title);
    m_sessionMeta->setText(QStringLiteral("创建于 %1 · 本对话独立保存专家选择与消息")
                               .arg(session.createdAt.toString(QStringLiteral("yyyy-MM-dd HH:mm"))));
    const int comboIndex = m_scopeCombo->findData(session.expertDomain);
    if (comboIndex >= 0) {
        m_scopeCombo->setCurrentIndex(comboIndex);
    }
    m_loadingSession = false;
    renderActiveSession();
}

void ExpertWorkspace::updateExpertSelection() {
    if (m_loadingSession || m_activeSessionId.isEmpty()) {
        return;
    }
    const auto it = std::find_if(m_service.expertSessions().cbegin(), m_service.expertSessions().cend(),
                                 [this](const ExpertSession& item) { return item.id == m_activeSessionId; });
    if (it == m_service.expertSessions().cend()) {
        return;
    }
    try {
        ExpertSession updated = *it;
        updated.expertDomain = m_scopeCombo->currentData().toInt();
        m_service.updateExpertSession(updated);
        QTreeWidgetItem* current = m_sessionTree->currentItem();
        if (current) {
            current->setText(0, updated.title + QStringLiteral(" · ") + expertDomainLabel(
                static_cast<ExpertDomain>(updated.expertDomain)));
        }
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("切换对话专家"), QString::fromUtf8(error.what()));
    }
}

void ExpertWorkspace::renderActiveSession() {
    m_transcript->clear();
    if (m_activeSessionId.isEmpty()) {
        m_transcript->setHtml(QStringLiteral("<p>请先新建一个项目或对话。</p>"));
        return;
    }
    const auto messages = m_service.messagesForSession(m_activeSessionId);
    if (messages.empty()) {
        const ExpertSession* session = nullptr;
        for (const ExpertSession& item : m_service.expertSessions()) {
            if (item.id == m_activeSessionId) {
                session = &item;
                break;
            }
        }
        m_transcript->setHtml(QStringLiteral(
            "<div style='line-height:155%'><p><b>%1 · 新对话已准备</b><br>"
            "当前选择的专家是 <b>%2</b>。你可以在左侧切换其他对话，也可以在本对话顶部更换专家；"
            "每个对话都会分别保存专家选择和聊天内容。</p>"
            "<p style='color:#7889a3'>例如：分析当前预算与最低报价成本，或让采购专家比较应援棒供应商。</p></div>")
            .arg(session ? session->title.toHtmlEscaped() : QStringLiteral("对话"),
                 expertDomainLabel(session ? static_cast<ExpertDomain>(session->expertDomain)
                                           : ExpertDomain::Auto)));
        return;
    }
    for (const ExpertChatMessage& message : messages) {
        if (message.senderType == QStringLiteral("user")) {
            m_transcript->append(QStringLiteral(
                "<div style='margin:10px 0 8px 80px;padding:10px 12px;background:#2f6fed;color:white;"
                "border-radius:10px'><b>%1</b><br>%2</div>")
                .arg(message.senderName.toHtmlEscaped(), message.content.toHtmlEscaped().replace('\n', QStringLiteral("<br>"))));
        } else {
            QString content = message.content.toHtmlEscaped();
            content.replace('\n', QStringLiteral("<br>"));
            const QString accent = badgeColor(message.badge).name();
            m_transcript->append(QStringLiteral(
                "<div style='margin:8px 70px 8px 0;padding:11px 13px;background:#ffffff;"
                "border-left:4px solid %1;border-radius:9px'>"
                "<span style='background:%1;color:white;border-radius:8px;padding:3px 7px;font-weight:700'>%2</span> "
                "<b>%3</b><br><br>%4</div>")
                .arg(accent, message.badge.toHtmlEscaped(), message.senderName.toHtmlEscaped(), content));
        }
    }
    m_transcript->verticalScrollBar()->setValue(m_transcript->verticalScrollBar()->maximum());
}

void ExpertWorkspace::addProject() {
    if (!m_createProjectCallback) {
        return;
    }
    const QString projectId = m_createProjectCallback();
    if (projectId.isEmpty()) {
        return;
    }
    try {
        const RfqOrder& order = m_service.requireOrder(projectId);
        const QString sessionId = m_service.addExpertSession(
            order.id, order.title, QStringLiteral("新对话"), 0);
        m_activeProjectId = projectId;
        m_activeSessionId = sessionId;
        refreshSessions(sessionId);
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("选择待立项询盘"), QString::fromUtf8(error.what()));
    }
}

void ExpertWorkspace::addConversation() {
    try {
        if (m_activeProjectId.isEmpty()) {
            QMessageBox::information(this, QStringLiteral("新建对话"),
                                     QStringLiteral("请先在“项目立项”中创建或选择一个出口项目。"));
            return;
        }
        const RfqOrder& project = m_service.requireOrder(m_activeProjectId);
        bool accepted = false;
        const QString title = QInputDialog::getText(
            this, QStringLiteral("新建对话"), QStringLiteral("对话标题"),
            QLineEdit::Normal, QStringLiteral("新对话"), &accepted).trimmed();
        if (!accepted || title.isEmpty()) {
            return;
        }
        const QString id = m_service.addExpertSession(project.id, project.title, title, 0);
        refreshSessions(id);
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("新建对话"), QString::fromUtf8(error.what()));
    }
}

void ExpertWorkspace::renameActiveSession() {
    const QString id = activeSessionId();
    if (id.isEmpty()) {
        return;
    }
    const auto it = std::find_if(m_service.expertSessions().cbegin(), m_service.expertSessions().cend(),
                                 [&id](const ExpertSession& item) { return item.id == id; });
    if (it == m_service.expertSessions().cend()) {
        return;
    }
    bool accepted = false;
    const QString title = QInputDialog::getText(
        this, QStringLiteral("重命名对话"), QStringLiteral("新的对话标题"),
        QLineEdit::Normal, it->title, &accepted).trimmed();
    if (!accepted || title.isEmpty()) {
        return;
    }
    try {
        ExpertSession updated = *it;
        updated.title = title;
        m_service.updateExpertSession(updated);
        refreshSessions(id);
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("重命名对话"), QString::fromUtf8(error.what()));
    }
}

void ExpertWorkspace::deleteActiveSession() {
    const QString id = activeSessionId();
    if (id.isEmpty()) {
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("删除对话"),
            QStringLiteral("确定删除当前对话及其全部专家消息吗？"), QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    try {
        m_service.removeExpertSession(id);
        m_activeSessionId.clear();
        refreshSessions();
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("删除对话"), QString::fromUtf8(error.what()));
    }
}

void ExpertWorkspace::deleteCurrentProject() {
    if (m_activeProjectId.isEmpty()) {
        return;
    }
    QString title = m_activeProjectId;
    try {
        title = m_service.requireOrder(m_activeProjectId).title;
    } catch (const CraftFlowException&) {}
    if (QMessageBox::warning(
            this, QStringLiteral("删除当前出口项目"),
            QStringLiteral("确定删除“%1”吗？该项目的供应商报价、交付任务、专家会话和聊天记录都会一起删除，此操作不可撤销。")
                .arg(title),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    try {
        m_service.removeOrder(m_activeProjectId);
        m_activeProjectId.clear();
        m_activeSessionId.clear();
        if (m_changedCallback) {
            m_changedCallback();
        }
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("删除当前项目"), QString::fromUtf8(error.what()));
    }
}

void ExpertWorkspace::openTeamManager() {
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("管理 1–10 人协作团队"));
    dialog.resize(780, 480);
    auto* root = new QVBoxLayout(&dialog);
    auto* title = new QLabel(QStringLiteral("共享项目团队成员"));
    title->setObjectName(QStringLiteral("panelTitle"));
    root->addWidget(title);
    auto* hint = new QLabel(QStringLiteral(
        "同一个账号下的 1–10 名成员共享本地业务数据。成员角色用于分工，不代表 GitHub 权限或系统登录凭据。"));
    hint->setObjectName(QStringLiteral("muted"));
    hint->setWordWrap(true);
    root->addWidget(hint);
    auto* capacity = new QLabel;
    capacity->setStyleSheet(QStringLiteral(
        "background:#edf3ff;color:#2d5fc5;border-radius:9px;padding:4px 9px;font-weight:700;"));
    root->addWidget(capacity, 0, Qt::AlignLeft);
    auto* table = new QTableWidget(0, 4);
    table->setHorizontalHeaderLabels({
        QStringLiteral("成员"), QStringLiteral("角色"), QStringLiteral("负责方向"), QStringLiteral("状态")
    });
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    root->addWidget(table, 1);
    auto* buttons = new QHBoxLayout;
    auto* add = new QPushButton(QStringLiteral("＋ 新增成员"));
    auto* edit = new QPushButton(QStringLiteral("编辑"));
    auto* remove = new QPushButton(QStringLiteral("移除"));
    buttons->addWidget(add);
    buttons->addWidget(edit);
    buttons->addWidget(remove);
    buttons->addStretch();
    root->addLayout(buttons);
    auto* close = new QDialogButtonBox(QDialogButtonBox::Close);
    close->button(QDialogButtonBox::Close)->setText(QStringLiteral("完成"));
    QObject::connect(close, &QDialogButtonBox::rejected, &dialog, &QDialog::accept);
    root->addWidget(close);

    std::function<void()> refresh = [&]() {
        const int count = static_cast<int>(m_service.teamMembers().size());
        const int active = static_cast<int>(std::count_if(
            m_service.teamMembers().cbegin(), m_service.teamMembers().cend(),
            [](const TeamMember& item) { return item.active; }));
        capacity->setText(QStringLiteral("%1 / 10 人 · 启用 %2").arg(count).arg(active));
        add->setEnabled(count < 10);
        table->setRowCount(0);
        for (const TeamMember& member : m_service.teamMembers()) {
            const int row = table->rowCount();
            table->insertRow(row);
            setMemberCell(table, row, 0, member.name, member.id);
            setMemberCell(table, row, 1, member.role);
            setMemberCell(table, row, 2, member.specialty);
            setMemberCell(table, row, 3, member.active ? QStringLiteral("启用") : QStringLiteral("停用"));
            table->setRowHeight(row, 40);
        }
    };
    auto selectedId = [&]() {
        if (table->currentRow() < 0) {
            return QString();
        }
        const QTableWidgetItem* item = table->item(table->currentRow(), 0);
        return item ? item->data(Qt::UserRole).toString() : QString();
    };
    QObject::connect(add, &QPushButton::clicked, &dialog, [&]() {
        try {
            const auto member = runMemberDialog(&dialog, nullptr);
            if (member) {
                m_service.addTeamMember(*member);
                refresh();
            }
        } catch (const std::exception& error) {
            QMessageBox::critical(&dialog, QStringLiteral("新增成员"), QString::fromUtf8(error.what()));
        }
    });
    QObject::connect(edit, &QPushButton::clicked, &dialog, [&]() {
        const QString id = selectedId();
        if (id.isEmpty()) {
            QMessageBox::information(&dialog, QStringLiteral("编辑成员"), QStringLiteral("请先选择一名成员。"));
            return;
        }
        try {
            const auto it = std::find_if(m_service.teamMembers().cbegin(), m_service.teamMembers().cend(),
                                         [&id](const TeamMember& item) { return item.id == id; });
            if (it == m_service.teamMembers().cend()) {
                return;
            }
            const auto member = runMemberDialog(&dialog, &*it);
            if (member) {
                m_service.updateTeamMember(*member);
                refresh();
            }
        } catch (const std::exception& error) {
            QMessageBox::critical(&dialog, QStringLiteral("编辑成员"), QString::fromUtf8(error.what()));
        }
    });
    QObject::connect(remove, &QPushButton::clicked, &dialog, [&]() {
        const QString id = selectedId();
        if (id.isEmpty()) {
            QMessageBox::information(&dialog, QStringLiteral("移除成员"), QStringLiteral("请先选择一名成员。"));
            return;
        }
        try {
            m_service.removeTeamMember(id);
            refresh();
        } catch (const std::exception& error) {
            QMessageBox::critical(&dialog, QStringLiteral("移除成员"), QString::fromUtf8(error.what()));
        }
    });
    refresh();
    dialog.exec();
    reload();
}

void ExpertWorkspace::appendUserMessage(const QString& content) {
    m_transcript->append(QStringLiteral(
        "<div style='margin:10px 0 8px 80px;padding:10px 12px;background:#2f6fed;color:white;"
        "border-radius:10px'><b>当前项目成员</b><br>%1</div>")
        .arg(content.toHtmlEscaped().replace('\n', QStringLiteral("<br>"))));
}

void ExpertWorkspace::appendExpertMessage(const QString& senderName, const QString& badge,
                                         const QString&, const QString& content) {
    QString safe = content.toHtmlEscaped();
    safe.replace('\n', QStringLiteral("<br>"));
    const QString accent = badgeColor(badge).name();
    m_transcript->append(QStringLiteral(
        "<div style='margin:8px 70px 8px 0;padding:11px 13px;background:#ffffff;"
        "border-left:4px solid %1;border-radius:9px'>"
        "<span style='background:%1;color:white;border-radius:8px;padding:3px 7px;font-weight:700'>%2</span> "
        "<b>%3</b><br><br>%4</div>")
        .arg(accent, badge.toHtmlEscaped(), senderName.toHtmlEscaped(), safe));
}

void ExpertWorkspace::askExperts(const QString& question) {
    const QString trimmed = question.trimmed();
    if (trimmed.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("专家会诊"), QStringLiteral("请先输入问题。"));
        return;
    }
    if (m_activeSessionId.isEmpty()) {
        addConversation();
        if (m_activeSessionId.isEmpty()) {
            return;
        }
    }
    try {
        const ExpertDomain domain = static_cast<ExpertDomain>(m_scopeCombo->currentData().toInt());
        const QVector<ExpertOpinion> opinions = m_engine.consult(trimmed, domain, m_service);

        ExpertChatMessage userMessage;
        userMessage.sessionId = m_activeSessionId;
        userMessage.senderType = QStringLiteral("user");
        userMessage.senderName = QStringLiteral("当前项目成员");
        userMessage.badge = QStringLiteral("USER");
        userMessage.content = trimmed;
        userMessage.createdAt = QDateTime::currentDateTime();
        m_service.addExpertMessage(userMessage);
        appendUserMessage(trimmed);

        for (const ExpertOpinion& opinion : opinions) {
            ExpertChatMessage message;
            message.sessionId = m_activeSessionId;
            message.senderType = opinion.badge == QStringLiteral("PMO")
                ? QStringLiteral("coordinator") : QStringLiteral("expert");
            message.senderName = opinion.expertName;
            message.badge = opinion.badge;
            message.content = opinion.content;
            message.createdAt = QDateTime::currentDateTime();
            m_service.addExpertMessage(message);
            appendExpertMessage(opinion.expertName, opinion.badge, opinion.role, opinion.content);
        }
        m_transcript->verticalScrollBar()->setValue(m_transcript->verticalScrollBar()->maximum());
        m_questionEdit->clear();
        m_questionEdit->setFocus();
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("专家会诊"), QString::fromUtf8(error.what()));
    }
}

void ExpertWorkspace::generateActionPlan() {
    if (m_activeProjectId.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("生成行动清单"),
                                 QStringLiteral("请先创建或选择当前出口项目。"));
        return;
    }
    try {
        const RfqOrder& project = m_service.requireOrder(m_activeProjectId);
        auto ownerForRole = [this, &project](const QString& roleKeyword) {
            for (const TeamMember& member : m_service.teamMembers()) {
                if (member.active && (member.role.contains(roleKeyword) ||
                                      member.specialty.contains(roleKeyword))) {
                    return member.name;
                }
            }
            return project.owner;
        };
        struct TaskTemplate {
            QString title;
            QString ownerRole;
            int dueOffset;
        };
        const QVector<TaskTemplate> templates = {
            {QStringLiteral("【立项】确认产品规格、目标成本与客户预算"), QStringLiteral("财务"), 1},
            {QStringLiteral("【采购】筛选至少三家候选供应商并发出 RFQ"), QStringLiteral("采购"), 3},
            {QStringLiteral("【合规】核对认证、版权、商标和电池运输要求"), QStringLiteral("合规"), 4},
            {QStringLiteral("【报价】收集报价并建立到岸成本比较"), QStringLiteral("财务"), 5},
            {QStringLiteral("【交付】制定打样、生产、质检和运输计划"), QStringLiteral("交付"), 7}
        };
        QStringList created;
        for (const TaskTemplate& task : templates) {
            const bool exists = std::any_of(
                m_service.milestones().cbegin(), m_service.milestones().cend(),
                [&project, &task](const Milestone& item) {
                    return item.orderId == project.id && item.title == task.title;
                });
            if (exists) {
                continue;
            }
            Milestone milestone;
            milestone.orderId = project.id;
            milestone.title = task.title;
            milestone.dueDate = std::min(project.targetDate,
                                         QDate::currentDate().addDays(task.dueOffset));
            milestone.status = QStringLiteral("待开始");
            milestone.owner = ownerForRole(task.ownerRole);
            milestone.source = QStringLiteral("AI 行动规划");
            m_service.addMilestone(milestone);
            created << QStringLiteral("%1（%2，%3）")
                           .arg(milestone.title, milestone.owner,
                                milestone.dueDate.toString(QStringLiteral("MM-dd")));
        }
        ExpertChatMessage userMessage;
        userMessage.sessionId = m_activeSessionId;
        userMessage.senderType = QStringLiteral("user");
        userMessage.senderName = QStringLiteral("当前项目成员");
        userMessage.badge = QStringLiteral("USER");
        userMessage.content = QStringLiteral("请为当前项目生成行动清单");
        userMessage.createdAt = QDateTime::currentDateTime();
        if (m_activeSessionId.isEmpty()) {
            m_activeSessionId = m_service.addExpertSession(
                project.id, project.title, QStringLiteral("行动规划"), 0);
        }
        userMessage.sessionId = m_activeSessionId;
        m_service.addExpertMessage(userMessage);
        appendUserMessage(userMessage.content);
        const QString result = created.isEmpty()
            ? QStringLiteral("当前项目已经存在完整的基础行动清单，没有重复创建任务。")
            : QStringLiteral("已为项目“%1”生成并保存 %2 项行动任务：\n• %3\n\n请到“交付与追踪”为这些任务更新状态和证据。")
                  .arg(project.title).arg(created.size()).arg(created.join(QStringLiteral("\n• ")));
        ExpertChatMessage coordinator;
        coordinator.sessionId = m_activeSessionId;
        coordinator.senderType = QStringLiteral("coordinator");
        coordinator.senderName = QStringLiteral("项目协调员");
        coordinator.badge = QStringLiteral("PMO");
        coordinator.content = result;
        coordinator.createdAt = QDateTime::currentDateTime();
        m_service.addExpertMessage(coordinator);
        appendExpertMessage(coordinator.senderName, coordinator.badge, QStringLiteral("任务规划"), result);
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("生成行动清单"), QString::fromUtf8(error.what()));
    }
}

} // namespace craftflow::ui

