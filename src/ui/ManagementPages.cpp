#include "ui/ManagementPages.h"

#include "core/DataImportService.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QDir>
#include <QFormLayout>
#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTextBrowser>
#include <QVBoxLayout>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <optional>

namespace craftflow::ui {
namespace {

QString managementStyle() {
    return QStringLiteral(R"QSS(
        QFrame#introBanner { background: #eaf1ff; border: 1px solid #cfdef8; border-radius: 12px; }
        QLabel#introTitle { color: #173861; font-size: 14px; font-weight: 750; }
        QLabel#introBody { color: #536b8c; font-size: 12px; }
        QFrame#panel { background: #ffffff; border: 1px solid #dfe7f1; border-radius: 14px; }
        QLabel#panelTitle { color: #172d4d; font-size: 16px; font-weight: 750; }
        QLabel#muted { color: #7b8ca5; }
        QComboBox, QLineEdit {
            background: white; border: 1px solid #d8e2ee; border-radius: 8px; padding: 8px 10px;
        }
        QPushButton {
            background: white; border: 1px solid #d8e2ee; border-radius: 8px;
            color: #314864; padding: 8px 13px; font-weight: 600;
        }
        QPushButton:hover { background: #f1f6fd; }
        QPushButton[role="primary"] { background: #2f6fed; color: white; border-color: #2f6fed; }
        QPushButton:disabled { background: #eef2f7; color: #9eacbd; }
        QTableWidget {
            background: white; alternate-background-color: #f8fafd; border: none;
            selection-background-color: #e8f0ff; selection-color: #1d477e; outline: none;
        }
        QHeaderView::section {
            background: #f1f5fa; color: #62758f; border: none; padding: 8px; font-weight: 700;
        }
        QTextBrowser {
            background: #f8fafd; border: 1px solid #dfe7f1; border-radius: 10px; padding: 10px;
        }
    )QSS");
}

QFrame* introBanner(const QString& title, const QString& body) {
    auto* banner = new QFrame;
    banner->setObjectName(QStringLiteral("introBanner"));
    auto* layout = new QHBoxLayout(banner);
    layout->setContentsMargins(16, 10, 16, 10);
    auto* marker = new QLabel(QStringLiteral("说明"));
    marker->setStyleSheet(QStringLiteral(
        "background:#2f6fed;color:white;border-radius:9px;padding:4px 9px;font-weight:750;"));
    auto* text = new QVBoxLayout;
    auto* titleLabel = new QLabel(title);
    titleLabel->setObjectName(QStringLiteral("introTitle"));
    auto* bodyLabel = new QLabel(body);
    bodyLabel->setObjectName(QStringLiteral("introBody"));
    bodyLabel->setWordWrap(true);
    text->addWidget(titleLabel);
    text->addWidget(bodyLabel);
    layout->addWidget(marker, 0, Qt::AlignTop);
    layout->addLayout(text, 1);
    return banner;
}

void setCell(QTableWidget* table, int row, int column, const QString& text,
             const QVariant& id = {}) {
    auto* item = new QTableWidgetItem(text);
    if (id.isValid()) {
        item->setData(Qt::UserRole, id);
    }
    table->setItem(row, column, item);
}

std::optional<TeamMember> memberDialog(QWidget* parent, const TeamMember* existing) {
    QDialog dialog(parent);
    dialog.setWindowTitle(existing ? QStringLiteral("编辑协作成员") : QStringLiteral("新增协作成员"));
    dialog.setMinimumWidth(480);
    auto* root = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;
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

TeamPage::TeamPage(CraftFlowService& service,
                   std::function<void()> changedCallback,
                   QWidget* parent)
    : QWidget(parent), m_service(service), m_changedCallback(std::move(changedCallback)) {
    setStyleSheet(managementStyle());
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 22, 28, 28);
    root->setSpacing(14);
    root->addWidget(introBanner(
        QStringLiteral("团队与负责人 · 每一环都必须有人负责"),
        QStringLiteral("同一个账号下的 1–10 名项目成员共享本地数据。成员可以承担项目、采购、财务、选品、合规和交付职责；项目总负责人和每个节点负责人必须来自这里的团队名单。双击成员可查看对接方向、负责项目、完成率和按年度/季度分类的任务业绩。")));
    auto* panel = new QFrame;
    panel->setObjectName(QStringLiteral("panel"));
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(16, 14, 16, 16);
    auto* header = new QHBoxLayout;
    auto* title = new QLabel(QStringLiteral("共享项目团队"));
    title->setObjectName(QStringLiteral("panelTitle"));
    m_capacity = new QLabel;
    m_capacity->setStyleSheet(QStringLiteral(
        "background:#edf3ff;color:#2d5fc5;border-radius:9px;padding:4px 9px;font-weight:700;"));
    header->addWidget(title);
    header->addStretch();
    header->addWidget(m_capacity);
    layout->addLayout(header);
    m_table = new QTableWidget(0, 6);
    m_table->setHorizontalHeaderLabels({
        QStringLiteral("成员"), QStringLiteral("角色"), QStringLiteral("对接 / 负责方向"),
        QStringLiteral("负责项目"), QStringLiteral("已完成任务"), QStringLiteral("待完成任务")
    });
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(42);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    layout->addWidget(m_table, 1);
    auto* buttons = new QHBoxLayout;
    m_addButton = new QPushButton(QStringLiteral("＋ 新增成员"));
    m_addButton->setProperty("role", QStringLiteral("primary"));
    auto* edit = new QPushButton(QStringLiteral("编辑成员"));
    auto* remove = new QPushButton(QStringLiteral("移除成员"));
    buttons->addWidget(m_addButton);
    buttons->addWidget(edit);
    buttons->addWidget(remove);
    buttons->addStretch();
    layout->addLayout(buttons);
    root->addWidget(panel, 1);
    connect(m_addButton, &QPushButton::clicked, this, [this]() { addMember(); });
    connect(edit, &QPushButton::clicked, this, [this]() { editMember(); });
    connect(remove, &QPushButton::clicked, this, [this]() { removeMember(); });
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int, int) { showMemberDetails(); });
    reload();
}

void TeamPage::reload() {
    const int active = static_cast<int>(std::count_if(
        m_service.teamMembers().cbegin(), m_service.teamMembers().cend(),
        [](const TeamMember& item) { return item.active; }));
    m_capacity->setText(QStringLiteral("%1 / 10 人 · 启用 %2").arg(m_service.teamMembers().size()).arg(active));
    m_addButton->setEnabled(m_service.teamMembers().size() < 10);
    m_table->setRowCount(0);
    for (const TeamMember& member : m_service.teamMembers()) {
        const int projects = static_cast<int>(std::count_if(
            m_service.orders().cbegin(), m_service.orders().cend(),
            [&member](const RfqOrder& order) { return order.owner == member.name; }));
        const int completedTasks = static_cast<int>(std::count_if(
            m_service.milestones().cbegin(), m_service.milestones().cend(),
            [&member](const Milestone& item) {
                return item.owner == member.name && item.status == QStringLiteral("已完成");
            }));
        const int pendingTasks = static_cast<int>(std::count_if(
            m_service.milestones().cbegin(), m_service.milestones().cend(),
            [&member](const Milestone& item) {
                return item.owner == member.name && item.status != QStringLiteral("已完成");
            }));
        const int row = m_table->rowCount();
        m_table->insertRow(row);
        setCell(m_table, row, 0, member.name + (member.active ? QString() : QStringLiteral("（停用）")), member.id);
        setCell(m_table, row, 1, member.role);
        setCell(m_table, row, 2, member.specialty);
        setCell(m_table, row, 3, QString::number(projects));
        setCell(m_table, row, 4, QString::number(completedTasks));
        setCell(m_table, row, 5, QString::number(pendingTasks));
    }
}

QString TeamPage::selectedId() const {
    if (m_table->currentRow() < 0) {
        return {};
    }
    const QTableWidgetItem* item = m_table->item(m_table->currentRow(), 0);
    return item ? item->data(Qt::UserRole).toString() : QString();
}

void TeamPage::addMember() {
    try {
        const auto member = memberDialog(this, nullptr);
        if (member) {
            m_service.addTeamMember(*member);
            reload();
            if (m_changedCallback) m_changedCallback();
        }
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("新增成员"), QString::fromUtf8(error.what()));
    }
}

void TeamPage::editMember() {
    const QString id = selectedId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("编辑成员"), QStringLiteral("请先选择一名成员。"));
        return;
    }
    try {
        const auto it = std::find_if(m_service.teamMembers().cbegin(), m_service.teamMembers().cend(),
                                     [&id](const TeamMember& item) { return item.id == id; });
        if (it == m_service.teamMembers().cend()) return;
        const auto member = memberDialog(this, &*it);
        if (member) {
            m_service.updateTeamMember(*member);
            reload();
            if (m_changedCallback) m_changedCallback();
        }
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("编辑成员"), QString::fromUtf8(error.what()));
    }
}

void TeamPage::removeMember() {
    const QString id = selectedId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("移除成员"), QStringLiteral("请先选择一名成员。"));
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("移除成员"),
            QStringLiteral("确定从本地团队中移除这名成员吗？"), QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    try {
        m_service.removeTeamMember(id);
        reload();
        if (m_changedCallback) m_changedCallback();
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("移除成员"), QString::fromUtf8(error.what()));
    }
}

void TeamPage::showMemberDetails() {
    const QString id = selectedId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("成员详情"), QStringLiteral("请先选择一名成员。"));
        return;
    }
    const auto it = std::find_if(m_service.teamMembers().cbegin(), m_service.teamMembers().cend(),
                                 [&id](const TeamMember& item) { return item.id == id; });
    if (it == m_service.teamMembers().cend()) {
        return;
    }
    QStringList projects;
    for (const RfqOrder& order : m_service.orders()) {
        if (order.owner == it->name) {
            projects << QStringLiteral("• %1（%2，总负责人）").arg(order.title, order.status);
        }
    }
    QMap<QString, QPair<int, int>> quarters;
    int completed = 0;
    int total = 0;
    for (const Milestone& task : m_service.milestones()) {
        if (task.owner != it->name) continue;
        const QString quarter = QStringLiteral("%1 年 Q%2")
                                    .arg(task.dueDate.year())
                                    .arg((task.dueDate.month() - 1) / 3 + 1);
        auto& count = quarters[quarter];
        ++total;
        if (task.status == QStringLiteral("已完成")) {
            ++count.first;
            ++completed;
        } else {
            ++count.second;
        }
    }
    QStringList performance;
    for (auto quarter = quarters.cbegin(); quarter != quarters.cend(); ++quarter) {
        performance << QStringLiteral("• %1：完成 %2 项，待办 %3 项")
                           .arg(quarter.key()).arg(quarter.value().first).arg(quarter.value().second);
    }
    const double rate = total > 0 ? completed * 100.0 / total : 0.0;
    QMessageBox::information(this, QStringLiteral("团队成员详情"),
        QStringLiteral("%1（%2）\n\n角色：%3\n对接 / 负责方向：%4\n当前状态：%5\n\n"
                       "负责项目：\n%6\n\n任务业绩：完成 %7 / %8（%9%），统计来自当前项目的任务状态。\n\n"
                       "按年度和季度分类：\n%10")
            .arg(it->name, it->id, it->role, it->specialty,
                 it->active ? QStringLiteral("启用") : QStringLiteral("停用"),
                 projects.isEmpty() ? QStringLiteral("暂无作为项目总负责人的项目") : projects.join('\n'))
            .arg(completed).arg(total).arg(rate, 0, 'f', 1)
            .arg(performance.isEmpty() ? QStringLiteral("暂无任务记录") : performance.join('\n')));
}

DataImportPage::DataImportPage(CraftFlowService& service,
                               std::function<void()> importedCallback,
                               QWidget* parent)
    : QWidget(parent), m_service(service), m_importedCallback(std::move(importedCallback)) {
    setStyleSheet(managementStyle());
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 22, 28, 28);
    root->setSpacing(14);
    root->addWidget(introBanner(
        QStringLiteral("数据来源与导入 · 模拟数据可演示，真实数据可追溯"),
        QStringLiteral("系统自带课程模拟的客户询盘、供应商和报价；这里可以导入用户有权使用的阿里国际站询盘导出、CRM 项目、供应商档案和供应商报价 CSV。导入的客户询盘会先进入“待确认询盘”，负责人确认后再转为正式客户询盘型项目；模拟数据和真实导入数据分别保留来源标签。")));
    auto* configPanel = new QFrame;
    configPanel->setObjectName(QStringLiteral("panel"));
    auto* configLayout = new QVBoxLayout(configPanel);
    configLayout->setContentsMargins(18, 16, 18, 16);
    auto* title = new QLabel(QStringLiteral("选择真实数据文件"));
    title->setObjectName(QStringLiteral("panelTitle"));
    configLayout->addWidget(title);
    auto* form = new QFormLayout;
    m_typeCombo = new QComboBox;
    m_typeCombo->addItem(QStringLiteral("客户询盘 / 出口项目"), QStringLiteral("projects"));
    m_typeCombo->addItem(QStringLiteral("供应商档案"), QStringLiteral("suppliers"));
    m_typeCombo->addItem(QStringLiteral("供应商报价"), QStringLiteral("quotes"));
    m_sourceCombo = new QComboBox;
    m_sourceCombo->addItems({QStringLiteral("阿里国际站导入"), QStringLiteral("CRM导入"),
                             QStringLiteral("CSV导入"), QStringLiteral("用户授权导出")});
    form->addRow(QStringLiteral("导入到"), m_typeCombo);
    form->addRow(QStringLiteral("数据来源标签"), m_sourceCombo);
    configLayout->addLayout(form);
    m_templateHint = new QLabel;
    m_templateHint->setObjectName(QStringLiteral("muted"));
    m_templateHint->setWordWrap(true);
    configLayout->addWidget(m_templateHint);
    auto* importButton = new QPushButton(QStringLiteral("选择 CSV 并预览导入"));
    importButton->setProperty("role", QStringLiteral("primary"));
    configLayout->addWidget(importButton, 0, Qt::AlignLeft);
    auto* note = new QLabel(QStringLiteral(
        "真实商业数据来源：用户有权使用的阿里国际站询盘/客户导出、企业 CRM 导出、业务员整理的客户需求表、"
        "供应商主动提交的档案或报价表，以及后续获得官方授权的 API。CSV 必须由用户从自己有权使用的账号导出；"
        "系统不保存平台密码、Cookie，不爬取国际站后台，也不把真实客户文件提交到 Git。"));
    note->setObjectName(QStringLiteral("muted"));
    note->setWordWrap(true);
    configLayout->addWidget(note);
    root->addWidget(configPanel);
    auto* resultPanel = new QFrame;
    resultPanel->setObjectName(QStringLiteral("panel"));
    auto* resultLayout = new QVBoxLayout(resultPanel);
    resultLayout->setContentsMargins(18, 16, 18, 16);
    auto* resultTitle = new QLabel(QStringLiteral("导入结果与错误报告"));
    resultTitle->setObjectName(QStringLiteral("panelTitle"));
    m_result = new QTextBrowser;
    m_result->setHtml(QStringLiteral(
        "<p>尚未导入文件。</p><p style='color:#7889a3'>系统默认模拟数据保存在 <b>data/seed</b>，"
        "实际运行与导入后的数据保存在 <b>data/runtime</b>。</p>"));
    resultLayout->addWidget(resultTitle);
    resultLayout->addWidget(m_result, 1);
    root->addWidget(resultPanel, 1);
    connect(m_typeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { updateTemplateHint(); });
    connect(importButton, &QPushButton::clicked, this, [this]() { chooseAndImport(); });
    updateTemplateHint();
}

void DataImportPage::updateTemplateHint() {
    const QString type = m_typeCombo->currentData().toString();
    if (type == QStringLiteral("projects")) {
        m_templateHint->setText(QStringLiteral(
            "询盘模板列：source_record_id, title, buyer, country, category, quantity, unitBudget, "
            "currency, targetDate, customization, complexity, owner, status, notes, projectType"));
    } else if (type == QStringLiteral("suppliers")) {
        m_templateHint->setText(QStringLiteral(
            "供应商模板列：name, country, category, minQuantity, leadDays, onTimeRate, "
            "responseHours, baseUnitPriceUsd, certification, verified, source"));
    } else {
        m_templateHint->setText(QStringLiteral(
            "报价模板列：orderId, supplierId, unitPrice, currency, leadDays, minQuantity, "
            "incoterm, validUntil, source"));
    }
}

void DataImportPage::chooseAndImport() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("选择真实业务数据 CSV"), QString(),
        QStringLiteral("CSV 文件 (*.csv);;所有文件 (*.*)"));
    if (path.isEmpty()) {
        return;
    }
    try {
        const QDir importsDirectory(QDir(m_service.dataDirectory()).filePath(QStringLiteral("imports")));
        QDir().mkpath(importsDirectory.absolutePath());
        const QString storedName = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss_")) +
                                   QFileInfo(path).fileName();
        const QString storedPath = importsDirectory.filePath(storedName);
        std::ifstream source(std::filesystem::path(QDir::cleanPath(path).toStdWString()), std::ios::binary);
        std::ofstream destination(std::filesystem::path(QDir::cleanPath(storedPath).toStdWString()), std::ios::binary);
        if (!source || !destination) {
            throw StorageException(QStringLiteral("无法保存导入文件的本地副本：%1").arg(storedPath));
        }
        destination << source.rdbuf();
        destination.flush();
        if (!destination.good()) {
            throw StorageException(QStringLiteral("导入文件本地副本写入失败：%1").arg(storedPath));
        }
        const QString type = m_typeCombo->currentData().toString();
        ImportResult result;
        if (type == QStringLiteral("projects")) {
            result = DataImportService::importProjects(path, m_sourceCombo->currentText(), m_service);
        } else if (type == QStringLiteral("suppliers")) {
            result = DataImportService::importSuppliers(path, m_service);
        } else {
            result = DataImportService::importQuotes(path, m_service);
        }
        QString report = result.summary().toHtmlEscaped();
        report.replace('\n', QStringLiteral("<br>"));
        m_result->setHtml(QStringLiteral("<b>原始文件：</b>%1<br><b>本机归档副本：</b>%2<br><br>%3")
                              .arg(path.toHtmlEscaped(), storedPath.toHtmlEscaped(), report));
        if (m_importedCallback) {
            m_importedCallback();
        }
    } catch (const std::exception& error) {
        const auto* known = dynamic_cast<const CraftFlowException*>(&error);
        m_result->setHtml(QStringLiteral("<b style='color:#c94141'>导入失败</b><br>%1")
                              .arg((known ? known->userMessage() : QString::fromUtf8(error.what())).toHtmlEscaped()));
    }
}

} // namespace craftflow::ui

