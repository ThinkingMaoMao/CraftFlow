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
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTableWidget>
#include <QTextBlockFormat>
#include <QTextBrowser>
#include <QTextCursor>
#include <QTextDocument>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>
#include <optional>

namespace craftflow::ui {
namespace {

QFrame* makePanel() {
    auto* panel = new QFrame;
    panel->setObjectName(QStringLiteral("card"));
    return panel;
}

QLabel* textLabel(const QString& text, const QString& role) {
    auto* label = new QLabel(text);
    label->setProperty("role", role);
    label->setObjectName(role);
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    return label;
}

void describeSession(QTreeWidgetItem* item, const ExpertSession& session) {
    const QString expert = expertDomainLabel(static_cast<ExpertDomain>(session.expertDomain));
    item->setText(0, session.title);
    item->setToolTip(0, QStringLiteral("%1 · %2").arg(session.title, expert).toHtmlEscaped());
    item->setData(0, Qt::UserRole, session.id);
    item->setData(0, Qt::UserRole + 1, session.title + QLatin1Char(' ') + expert);
}

void setMemberCell(QTableWidget* table, int row, int column,
                   const QString& text, const QVariant& id = {}) {
    auto* item = new QTableWidgetItem(text);
    item->setToolTip(text.toHtmlEscaped());
    if (id.isValid()) {
        item->setData(Qt::UserRole, id);
    }
    table->setItem(row, column, item);
}

QColor badgeColor(const QString& badge) {
    if (badge == QStringLiteral("BUY") || badge == QStringLiteral("DEC")) return QColor("#08796D");
    if (badge == QStringLiteral("SKU")) return QColor("#9D5E1C");
    if (badge == QStringLiteral("IP")) return QColor("#644DC7");
    if (badge == QStringLiteral("PMO")) return QColor("#475D77");
    return QColor("#2E60E8");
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
    dialog.setMinimumWidth(488);
    auto* root = new QVBoxLayout(&dialog);
    root->setContentsMargins(24, 22, 24, 22);
    root->setSpacing(22);
    auto* form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setSpacing(15);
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
    buttons->button(QDialogButtonBox::Save)->setProperty("role", QStringLiteral("primary"));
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
    setObjectName(QStringLiteral("pageCanvas"));
    buildInterface();
    reload();
}

void ExpertWorkspace::buildInterface() {
    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 24);

    auto* panes = new QSplitter(Qt::Horizontal);
    panes->setChildrenCollapsible(false);
    panes->setHandleWidth(16);
    panes->setStyleSheet(QStringLiteral(
        "QSplitter::handle { background: transparent; }"
        "QSplitter::handle:hover { background: rgba(46,96,232,26); border-radius: 7px; }"));
    root->addWidget(panes);

    auto* left = makePanel();
    left->setMinimumWidth(264);
    auto* leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(16, 16, 16, 16);
    leftLayout->setSpacing(12);
    auto* leftHeader = new QHBoxLayout;
    leftHeader->addWidget(textLabel(QStringLiteral("项目与对话"), QStringLiteral("sectionTitle")), 1);
    auto* manageButton = new QPushButton(QStringLiteral("管理"));
    manageButton->setAccessibleName(QStringLiteral("管理当前项目或对话"));
    auto* manageMenu = new QMenu(manageButton);
    manageMenu->addAction(QStringLiteral("重命名对话"), this, [this]() { renameActiveSession(); });
    manageMenu->addAction(QStringLiteral("删除对话"), this, [this]() { deleteActiveSession(); });
    manageMenu->addSeparator();
    manageMenu->addAction(QStringLiteral("删除当前项目"), this, [this]() { deleteCurrentProject(); });
    manageButton->setMenu(manageMenu);
    leftHeader->addWidget(manageButton);
    leftLayout->addLayout(leftHeader);

    auto* createRow = new QHBoxLayout;
    createRow->setSpacing(8);
    m_newProjectButton = new QPushButton(QStringLiteral("新建项目"));
    m_newProjectButton->setToolTip(QStringLiteral("选择已有询盘或项目，新建专家对话"));
    m_newConversationButton = new QPushButton(QStringLiteral("新建对话"));
    m_newConversationButton->setProperty("role", QStringLiteral("primary"));
    m_newConversationButton->setToolTip(QStringLiteral("在当前项目下另开一段对话"));
    createRow->addWidget(m_newProjectButton, 1);
    createRow->addWidget(m_newConversationButton, 1);
    leftLayout->addLayout(createRow);

    m_sessionSearch = new QLineEdit;
    m_sessionSearch->setClearButtonEnabled(true);
    m_sessionSearch->setPlaceholderText(QStringLiteral("搜索项目、客户或对话"));
    m_sessionSearch->setAccessibleName(QStringLiteral("搜索项目、客户或对话"));
    leftLayout->addWidget(m_sessionSearch);
    m_searchHint = textLabel(QStringLiteral("没有匹配的项目或对话"), QStringLiteral("muted"));
    m_searchHint->setVisible(false);
    leftLayout->addWidget(m_searchHint);

    m_sessionTree = new QTreeWidget;
    m_sessionTree->setHeaderHidden(true);
    m_sessionTree->setIndentation(16);
    m_sessionTree->setTextElideMode(Qt::ElideRight);
    m_sessionTree->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_sessionTree->setExpandsOnDoubleClick(false);
    m_sessionTree->setMinimumHeight(155);
    m_sessionTree->setStyleSheet(QStringLiteral(R"QSS(
        QTreeWidget {
            background: transparent; border: 0; outline: none; color: #355170;
            padding: 5px 0; show-decoration-selected: 0;
            selection-background-color: transparent; selection-color: #2052CD;
        }
        QTreeWidget::branch:selected { background: transparent; }
        QTreeWidget::item { padding: 11px 5px; border-radius: 8px; }
        QTreeWidget::item:hover { background: rgba(46,96,232,13); }
        QTreeWidget::item:selected { background: rgba(46,96,232,27); color: #2052CD; }
    )QSS"));
    leftLayout->addWidget(m_sessionTree, 1);
    m_teamButton = new QPushButton(QStringLiteral("管理团队"));
    leftLayout->addWidget(m_teamButton);
    panes->addWidget(left);

    auto* right = makePanel();
    auto* rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(20, 20, 20, 18);
    rightLayout->setSpacing(14);
    auto* chatHeader = new QHBoxLayout;
    chatHeader->setSpacing(16);
    auto* chatTitles = new QVBoxLayout;
    chatTitles->setSpacing(10);
    m_sessionTitle = textLabel({}, QStringLiteral("sectionTitle"));
    m_sessionMeta = textLabel({}, QStringLiteral("muted"));
    QSizePolicy titlePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    titlePolicy.setHeightForWidth(true);
    m_sessionTitle->setSizePolicy(titlePolicy);
    m_sessionMeta->setSizePolicy(titlePolicy);
    chatTitles->addWidget(m_sessionTitle);
    chatTitles->addWidget(m_sessionMeta);
    chatHeader->addLayout(chatTitles, 1);
    m_scopeCombo = new QComboBox;
    for (const auto domain : {ExpertDomain::Auto, ExpertDomain::Finance, ExpertDomain::Procurement,
                              ExpertDomain::ProductSelection, ExpertDomain::Compliance}) {
        m_scopeCombo->addItem(expertDomainLabel(domain), static_cast<int>(domain));
    }
    m_scopeCombo->setMinimumWidth(146);
    m_scopeCombo->setAccessibleName(QStringLiteral("本对话的专家"));
    m_scopeCombo->setToolTip(QStringLiteral("选择专家，或按问题自动组队。每个对话单独保存选择。"));
    chatHeader->addWidget(m_scopeCombo);
    rightLayout->addLayout(chatHeader);

    m_transcript = new QTextBrowser;
    m_transcript->setOpenLinks(false);
    m_transcript->setOpenExternalLinks(false);
    m_transcript->setAccessibleName(QStringLiteral("专家对话记录"));
    m_transcript->setMinimumHeight(206);
    m_transcript->setStyleSheet(QStringLiteral(
        "QTextBrowser { background: rgba(243,248,255,158); border: 1px solid rgba(208,223,246,160);"
        " border-radius: 14px; padding: 0; color: #182E4D; }"));
    m_transcript->document()->setDocumentMargin(18);
    rightLayout->addWidget(m_transcript, 1);

    auto* actionRow = new QHBoxLayout;
    actionRow->setSpacing(8);
    auto* quickButton = new QPushButton(QStringLiteral("快捷提问"));
    auto* quickMenu = new QMenu(quickButton);
    const QStringList quickQuestions = {
        QStringLiteral("分析当前财务风险"),
        QStringLiteral("采购供应商怎么选"),
        QStringLiteral("现在优先做什么选品"),
        QStringLiteral("检查认证和版权合规")
    };
    for (const QString& question : quickQuestions) {
        quickMenu->addAction(question, this, [this, question]() { askExperts(question); });
    }
    quickButton->setMenu(quickMenu);
    actionRow->addWidget(quickButton);
    auto* planButton = new QPushButton(QStringLiteral("生成行动清单"));
    planButton->setProperty("role", QStringLiteral("accent"));
    planButton->setToolTip(QStringLiteral("将当前项目的行动清单写入交付与追踪，保留已有任务"));
    connect(planButton, &QPushButton::clicked, this, [this]() { generateActionPlan(); });
    actionRow->addWidget(planButton);
    actionRow->addStretch();
    auto* returnButton = new QPushButton(QStringLiteral("返回项目立项"));
    connect(returnButton, &QPushButton::clicked, this, [this]() {
        if (m_returnToInboxCallback) m_returnToInboxCallback();
    });
    actionRow->addWidget(returnButton);
    rightLayout->addLayout(actionRow);

    auto* inputRow = new QHBoxLayout;
    inputRow->setSpacing(10);
    m_questionEdit = new QLineEdit;
    m_questionEdit->setPlaceholderText(QStringLiteral("输入问题，按回车发送"));
    m_questionEdit->setAccessibleName(QStringLiteral("向专家提问"));
    auto* sendButton = new QPushButton(QStringLiteral("发送"));
    sendButton->setProperty("role", QStringLiteral("primary"));
    sendButton->setMinimumWidth(84);
    inputRow->addWidget(m_questionEdit, 1);
    inputRow->addWidget(sendButton);
    rightLayout->addLayout(inputRow);
    auto* disclaimer = textLabel(QStringLiteral("离线规则分析  ·  专家汇总团队数据，询盘结论针对当前项目。"),
                                 QStringLiteral("muted"));
    disclaimer->setToolTip(QStringLiteral("建议仅供参考。财务、法律和认证事项请由专业人员核实。"));
    rightLayout->addWidget(disclaimer);
    panes->addWidget(right);
    panes->setStretchFactor(0, 0);
    panes->setStretchFactor(1, 1);
    panes->setSizes({312, 760});

    connect(m_sessionSearch, &QLineEdit::textChanged, this, [this]() { filterSessions(); });
    connect(m_newProjectButton, &QPushButton::clicked, this, [this]() { addProject(); });
    connect(m_newConversationButton, &QPushButton::clicked, this, [this]() { addConversation(); });
    connect(m_teamButton, &QPushButton::clicked, this, [this]() { openTeamManager(); });
    connect(m_scopeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { updateExpertSelection(); });
    connect(m_questionEdit, &QLineEdit::returnPressed,
            this, [this]() { askExperts(m_questionEdit->text()); });
    connect(sendButton, &QPushButton::clicked,
            this, [this]() { askExperts(m_questionEdit->text()); });
    connect(m_sessionTree, &QTreeWidget::currentItemChanged, this,
            [this](QTreeWidgetItem* item, QTreeWidgetItem*) {
                if (!item) return;
                const QString id = item->data(0, Qt::UserRole).toString();
                if (!id.isEmpty()) {
                    selectSession(id);
                    return;
                }
                // Follow the project in place: deleting a clicked tree node inside this
                // handler also invalidates the view's pending mouse events.
                auto* project = item->parent() ? item->parent() : item;
                project->setExpanded(true);
                for (int i = 0; i < project->childCount(); ++i) {
                    auto* child = project->child(i);
                    if (child->isHidden()) continue;
                    if (child->data(0, Qt::UserRole).toString().isEmpty()) {
                        try {
                            const auto& order = m_service.requireOrder(project->data(0, Qt::UserRole + 2).toString());
                            m_service.addExpertSession(order.id, order.title, QStringLiteral("新对话"), 0);
                            describeSession(child, m_service.expertSessions().back());
                        } catch (const std::exception& error) {
                            QMessageBox::critical(this, QStringLiteral("选择项目"), QString::fromUtf8(error.what()));
                            return;
                        }
                    }
                    if (child == item) {
                        selectSession(child->data(0, Qt::UserRole).toString());
                    } else {
                        m_sessionTree->setCurrentItem(child);
                    }
                    return;
                }
            });
}

void ExpertWorkspace::reload() {
    refreshSessions(m_activeSessionId);
}

void ExpertWorkspace::setActiveProject(const QString& projectId) {
    if (m_activeProjectId != projectId) {
        m_activeSessionId.clear();
        m_sessionSearch->clear();
    }
    m_activeProjectId = projectId;
    if (!projectId.isEmpty()) {
        const auto& sessions = m_service.expertSessions();
        const auto existing = std::find_if(sessions.cbegin(), sessions.cend(),
            [&projectId](const ExpertSession& session) { return session.projectId == projectId; });
        if (existing == sessions.cend()) {
            try {
                const auto& project = m_service.requireOrder(projectId);
                m_activeSessionId = m_service.addExpertSession(project.id, project.title, QStringLiteral("新对话"), 0);
            } catch (const std::exception&) {
                m_activeProjectId.clear();
                m_activeSessionId.clear();
            }
        }
    }
    reload();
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
        m_sessionSearch->clear();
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
        appendMessage(userMessage);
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
            appendMessage(message);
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
        appendMessage(decision);
        m_transcript->verticalScrollBar()->setValue(m_transcript->verticalScrollBar()->maximum());
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("AI 分析询盘"), QString::fromUtf8(error.what()));
    }
}

void ExpertWorkspace::refreshSessions(const QString& preferredId) {
    const QSignalBlocker blocker(m_sessionTree);
    m_teamButton->setText(QStringLiteral("管理团队  ·  %1 / 10 人").arg(m_service.teamMembers().size()));
    m_sessionTree->clear();
    QTreeWidgetItem* target = nullptr;
    for (const RfqOrder& project : m_service.orders()) {
        auto* projectItem = new QTreeWidgetItem(m_sessionTree);
        const QString description = QStringLiteral("%1 · %2 · %3\n%4 · %5")
            .arg(project.id, project.status, project.projectType, project.title, project.buyer);
        projectItem->setText(0, project.title);
        projectItem->setToolTip(0, description.toHtmlEscaped().replace('\n', QStringLiteral("<br>")));
        projectItem->setData(0, Qt::UserRole + 1, description);
        projectItem->setData(0, Qt::UserRole + 2, project.id);
        QFont projectFont;
        projectFont.setWeight(QFont::DemiBold);
        projectItem->setFont(0, projectFont);
        for (const ExpertSession& session : m_service.expertSessions()) {
            if (session.projectId != project.id) continue;
            auto* child = new QTreeWidgetItem(projectItem);
            describeSession(child, session);
            if (session.id == preferredId ||
                (!target && (m_activeProjectId.isEmpty() || project.id == m_activeProjectId))) {
                target = child;
            }
        }
        if (!projectItem->childCount()) {
            auto* empty = new QTreeWidgetItem(projectItem);
            empty->setText(0, QStringLiteral("点击新建对话"));
        }
    }
    if (target) {
        target->parent()->setExpanded(true);
        m_sessionTree->setCurrentItem(target);
        selectSession(target->data(0, Qt::UserRole).toString());
    } else {
        m_activeSessionId.clear();
        renderActiveSession();
    }
    filterSessions();
    if (target && !target->parent()->isHidden() && !target->isHidden()) {
        m_sessionTree->scrollToItem(target);
    }
}

void ExpertWorkspace::filterSessions() {
    const QSignalBlocker blocker(m_sessionTree);
    const QString query = m_sessionSearch->text().trimmed();
    int matches = 0;
    for (int i = 0; i < m_sessionTree->topLevelItemCount(); ++i) {
        auto* item = m_sessionTree->topLevelItem(i);
        const bool projectMatch = query.isEmpty() ||
            item->data(0, Qt::UserRole + 1).toString().contains(query, Qt::CaseInsensitive);
        bool showProject = projectMatch;
        for (int j = 0; j < item->childCount(); ++j) {
            auto* child = item->child(j);
            const bool showChild = projectMatch ||
                child->data(0, Qt::UserRole + 1).toString().contains(query, Qt::CaseInsensitive);
            child->setHidden(!showChild);
            if (showChild) showProject = true;
        }
        item->setHidden(!showProject);
        if (showProject) {
            ++matches;
            item->setExpanded(!query.isEmpty() || item->data(0, Qt::UserRole + 2).toString() == m_activeProjectId);
        }
    }
    m_searchHint->setVisible(matches == 0 && !query.isEmpty());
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
    m_activeProjectId = session.projectId;
    const auto& project = m_service.requireOrder(session.projectId);
    m_sessionTitle->setText(project.title);
    m_sessionTitle->setToolTip(QStringLiteral("%1 · %2 · %3")
        .arg(project.id, project.buyer, project.status).toHtmlEscaped());
    m_sessionMeta->setText(QStringLiteral("%1  ·  %2").arg(session.title, project.status));
    m_sessionMeta->setToolTip(QStringLiteral("创建于 %1 · 对话自动保存")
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
        if (current && current->data(0, Qt::UserRole).toString() == updated.id) {
            describeSession(current, updated);
        }
        if (m_transcript->document()->isEmpty()) renderActiveSession();
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("切换对话专家"), QString::fromUtf8(error.what()));
    }
}

void ExpertWorkspace::renderActiveSession() {
    m_transcript->clear();
    if (m_activeSessionId.isEmpty()) {
        m_sessionTitle->setText(m_activeProjectId.isEmpty() ? QStringLiteral("请选择一个项目")
                                                           : m_service.requireOrder(m_activeProjectId).title);
        m_sessionMeta->setText(QStringLiteral("暂无对话"));
        m_sessionTitle->setToolTip({});
        m_sessionMeta->setToolTip({});
        m_transcript->setPlaceholderText(QStringLiteral("选择左侧项目或新建对话，即可与专家讨论。"));
        return;
    }
    m_transcript->setPlaceholderText(QStringLiteral(
        "已选择%1\n\n输入问题，或从“快捷提问”中选择财务、采购、选品和合规问题。\n\n"
        "需要安排分工时，点击“生成行动清单”，可在“交付与追踪”查看任务。").arg(m_scopeCombo->currentText()));
    for (const ExpertChatMessage& message : m_service.messagesForSession(m_activeSessionId)) {
        appendMessage(message);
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
        m_sessionSearch->clear();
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
        m_sessionSearch->clear();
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
        m_sessionSearch->clear();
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
    dialog.setWindowTitle(QStringLiteral("管理协作团队"));
    dialog.resize(780, 510);
    auto* root = new QVBoxLayout(&dialog);
    root->setContentsMargins(24, 22, 24, 22);
    root->setSpacing(14);
    auto* heading = new QHBoxLayout;
    heading->addWidget(textLabel(QStringLiteral("团队成员"), QStringLiteral("sectionTitle")), 1);
    auto* capacity = new QLabel;
    capacity->setStyleSheet(QStringLiteral(
        "background:#E1F7F1;color:#08796D;border-radius:9px;padding:5px 10px;"));
    heading->addWidget(capacity);
    root->addLayout(heading);
    root->addWidget(textLabel(QStringLiteral("按成员角色分配任务，团队须保留至少一名启用成员。"),
                              QStringLiteral("muted")));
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
    table->verticalHeader()->setMinimumSectionSize(46);
    table->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->setWordWrap(true);
    table->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    root->addWidget(table, 1);
    auto* buttons = new QHBoxLayout;
    auto* add = new QPushButton(QStringLiteral("＋ 新增成员"));
    auto* edit = new QPushButton(QStringLiteral("编辑"));
    auto* remove = new QPushButton(QStringLiteral("移除"));
    add->setProperty("role", QStringLiteral("primary"));
    remove->setProperty("role", QStringLiteral("danger"));
    buttons->addWidget(add);
    buttons->addWidget(edit);
    buttons->addWidget(remove);
    buttons->addStretch();
    auto* close = new QDialogButtonBox(QDialogButtonBox::Close);
    close->button(QDialogButtonBox::Close)->setText(QStringLiteral("完成"));
    QObject::connect(close, &QDialogButtonBox::rejected, &dialog, &QDialog::accept);
    buttons->addWidget(close);
    root->addLayout(buttons);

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

void ExpertWorkspace::appendMessage(const ExpertChatMessage& message) {
    // Use native paragraph formats so saved and live messages wrap identically at
    // every font size. Inserted text is always plain, including imported values.
    const bool user = message.senderType == QStringLiteral("user");
    const bool verdict = message.badge == QStringLiteral("DEC");
    QTextCursor cursor(m_transcript->document());
    cursor.movePosition(QTextCursor::End);
    QTextBlockFormat header;
    header.setAlignment(user ? Qt::AlignRight : Qt::AlignLeft);
    header.setBottomMargin(6);
    if (!cursor.atStart()) {
        header.setTopMargin(21);
        cursor.insertBlock(header);
    } else {
        cursor.setBlockFormat(header);
    }
    QTextCharFormat author;
    author.setFontWeight(QFont::DemiBold);
    author.setForeground(badgeColor(message.badge));
    cursor.insertText(message.senderName, author);
    if (message.createdAt.isValid()) {
        QTextCharFormat time;
        time.setForeground(QColor("#5F738E"));
        cursor.insertText(QStringLiteral("   ") + message.createdAt.toString(QStringLiteral("MM-dd  HH:mm")), time);
    }
    QTextBlockFormat paragraph;
    paragraph.setLineHeight(148, QTextBlockFormat::ProportionalHeight);
    paragraph.setBottomMargin(4);
    if (user) {
        paragraph.setAlignment(Qt::AlignRight);
        paragraph.setLeftMargin(32);
    }
    QTextCharFormat body;
    body.setForeground(QColor(user ? "#204AA9" : "#182E4D"));
    const auto lines = message.content.split('\n', Qt::SkipEmptyParts);
    for (const auto& line : lines) {
        cursor.insertBlock(paragraph);
        if (verdict && line.startsWith(QStringLiteral("【"))) {
            cursor.insertText(line, author);
        } else {
            cursor.insertText(line, body);
        }
    }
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
        appendMessage(userMessage);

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
            appendMessage(message);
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
            m_sessionSearch->clear();
            refreshSessions(m_activeSessionId);
        }
        userMessage.sessionId = m_activeSessionId;
        m_service.addExpertMessage(userMessage);
        appendMessage(userMessage);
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
        appendMessage(coordinator);
        m_transcript->verticalScrollBar()->setValue(m_transcript->verticalScrollBar()->maximum());
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("生成行动清单"), QString::fromUtf8(error.what()));
    }
}

} // namespace craftflow::ui

