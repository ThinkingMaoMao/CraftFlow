#include "ui/ManagementPages.h"

#include "core/ApiInquiryService.h"
#include "core/DataImportService.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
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
#include <QPainter>
#include <QPushButton>
#include <QScreen>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextBrowser>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <optional>

namespace craftflow::ui {
namespace {

QLabel* caption(const QString& text, const QString& role = QStringLiteral("muted")) {
    auto* label = new QLabel(text);
    label->setTextFormat(Qt::PlainText);
    label->setObjectName(role);
    label->setProperty("role", role);
    label->setWordWrap(true);
    return label;
}

QVBoxLayout* cardLayout(QFrame* panel) {
    panel->setObjectName(QStringLiteral("card"));
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(22, 18, 22, 20);
    layout->setSpacing(14);
    return layout;
}

QFormLayout* formLayout() {
    auto* form = new QFormLayout;
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    form->setHorizontalSpacing(24);
    form->setVerticalSpacing(12);
    return form;
}

void fitDialog(QDialog& dialog, const QSize& preferred) {
    const QSize available = dialog.screen()->availableGeometry().size();
    dialog.resize(preferred.boundedTo(available - QSize(64, 96)));
}

// Keep exact counts as accessible table text. The bar uses the same scale for every member.
class TaskProgressDelegate final : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override {
        const QSize base = QStyledItemDelegate::sizeHint(option, index);
        return QSize(qMax(142, base.width() + 76), qMax(48, base.height()));
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override {
        QStyleOptionViewItem style(option);
        initStyleOption(&style, index);
        const QString label = style.text;
        style.text.clear();
        const auto* widget = option.widget;
        auto* theme = widget ? widget->style() : QApplication::style();
        theme->drawControl(QStyle::CE_ItemViewItem, &style, painter, widget);

        painter->save();
        painter->setClipRect(style.rect);
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setFont(style.font);
        const QRect bounds = style.rect.adjusted(10, 0, -10, 0);
        const int textWidth = style.fontMetrics.horizontalAdvance(label);
        painter->setPen(QColor("#182E4D"));
        painter->drawText(bounds, Qt::AlignVCenter | Qt::AlignRight, label);
        const int total = index.data(Qt::UserRole + 1).toInt();
        const int available = bounds.width() - textWidth - 12;
        if (total > 0 && available > 10) {
            const QRectF track(bounds.left(), bounds.center().y() - 3, available, 6);
            painter->setPen(Qt::NoPen);
            painter->setBrush(QColor("#DFE8F4"));
            painter->drawRoundedRect(track, 3, 3);
            const int done = index.data(Qt::UserRole).toInt();
            if (done > 0) {
                QRectF progress(track);
                progress.setWidth(track.width() * done / total);
                painter->setBrush(QColor(done == total ? "#0C9B89" : "#2E60E8"));
                painter->drawRoundedRect(progress, 3, 3);
            }
        }
        painter->restore();
    }
};

void setCell(QTableWidget* table, int row, int column, const QString& text,
             const QVariant& id = {}) {
    auto* item = new QTableWidgetItem(text);
    item->setToolTip(text.toHtmlEscaped());
    if (column >= 3) item->setTextAlignment(Qt::AlignCenter);
    if (id.isValid()) {
        item->setData(Qt::UserRole, id);
    }
    table->setItem(row, column, item);
}

std::optional<TeamMember> memberDialog(QWidget* parent, const TeamMember* existing) {
    QDialog dialog(parent);
    dialog.setWindowTitle(existing ? QStringLiteral("编辑协作成员") : QStringLiteral("新增协作成员"));
    auto* root = new QVBoxLayout(&dialog);
    root->setContentsMargins(24, 22, 24, 22);
    root->setSpacing(18);
    auto* form = formLayout();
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
    fitDialog(dialog, QSize(520, dialog.sizeHint().height()));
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
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 22, 28, 28);
    auto* panel = new QFrame;
    auto* layout = cardLayout(panel);
    auto* header = new QHBoxLayout;
    header->setSpacing(12);
    header->addWidget(caption(QStringLiteral("团队成员"), QStringLiteral("sectionTitle")));
    m_capacity = new QLabel;
    m_capacity->setStyleSheet(QStringLiteral(
        "background:#EDF3FF;color:#2457C6;border-radius:10px;padding:5px 10px;font-weight:600;"));
    header->addWidget(m_capacity);
    header->addStretch();
    m_addButton = new QPushButton(QStringLiteral("新增成员"));
    m_addButton->setProperty("role", QStringLiteral("primary"));
    header->addWidget(m_addButton);
    layout->addLayout(header);
    layout->addWidget(caption(QStringLiteral("双击成员查看负责的项目、任务进度和每月工作记录。")));
    m_table = new QTableWidget(0, 7);
    m_table->setHorizontalHeaderLabels({
        QStringLiteral("成员"), QStringLiteral("角色"), QStringLiteral("负责方向"),
        QStringLiteral("负责项目"), QStringLiteral("已完成 / 总任务"), QStringLiteral("待办"),
        QStringLiteral("本月记录")
    });
    m_table->setItemDelegateForColumn(4, new TaskProgressDelegate(m_table));
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setShowGrid(false);
    m_table->setWordWrap(false);
    m_table->setTextElideMode(Qt::ElideRight);
    m_table->setMinimumHeight(246);
    m_table->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_table->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->verticalHeader()->setMinimumSectionSize(54);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setMinimumSectionSize(82);
    layout->addWidget(m_table, 1);
    auto* buttons = new QHBoxLayout;
    auto* details = new QPushButton(QStringLiteral("工作详情"));
    auto* edit = new QPushButton(QStringLiteral("编辑成员"));
    auto* remove = new QPushButton(QStringLiteral("移除成员"));
    remove->setProperty("role", QStringLiteral("danger"));
    buttons->addWidget(details);
    buttons->addWidget(edit);
    buttons->addStretch();
    buttons->addWidget(remove);
    layout->addLayout(buttons);
    root->addWidget(panel, 1);
    connect(m_addButton, &QPushButton::clicked, this, [this]() { addMember(); });
    connect(edit, &QPushButton::clicked, this, [this]() { editMember(); });
    connect(remove, &QPushButton::clicked, this, [this]() { removeMember(); });
    connect(details, &QPushButton::clicked, this, [this]() { showMemberDetails(); });
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int, int) { showMemberDetails(); });
    reload();
}

void TeamPage::reload() {
    const int active = static_cast<int>(std::count_if(
        m_service.teamMembers().cbegin(), m_service.teamMembers().cend(),
        [](const TeamMember& item) { return item.active; }));
    m_capacity->setText(QStringLiteral("%1 / 10 人 · 启用 %2").arg(m_service.teamMembers().size()).arg(active));
    m_addButton->setEnabled(m_service.teamMembers().size() < 10);
    const QString selected = selectedId();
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
        const QDate today = QDate::currentDate();
        const QDate monthStart(today.year(), today.month(), 1);
        const int monthlyActivities = static_cast<int>(std::count_if(
            m_service.teamActivities().cbegin(), m_service.teamActivities().cend(),
            [&member, &monthStart, &today](const TeamActivity& item) {
                return item.memberName == member.name &&
                       item.activityDate >= monthStart && item.activityDate <= today;
            }));
        const int row = m_table->rowCount();
        m_table->insertRow(row);
        setCell(m_table, row, 0, member.name + (member.active ? QString() : QStringLiteral("（停用）")), member.id);
        setCell(m_table, row, 1, member.role);
        setCell(m_table, row, 2, member.specialty);
        setCell(m_table, row, 3, QString::number(projects));
        const int totalTasks = completedTasks + pendingTasks;
        const QString progress = totalTasks == 0 ? QStringLiteral("暂无任务")
            : QStringLiteral("%1 / %2").arg(completedTasks).arg(totalTasks);
        setCell(m_table, row, 4, progress, completedTasks);
        m_table->item(row, 4)->setData(Qt::UserRole + 1, totalTasks);
        setCell(m_table, row, 5, QString::number(pendingTasks));
        setCell(m_table, row, 6, QString::number(monthlyActivities));
        if (member.id == selected) m_table->setCurrentCell(row, 0);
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
    int completed = 0;
    int total = 0;
    for (const Milestone& task : m_service.milestones()) {
        if (task.owner != it->name) continue;
        ++total;
        if (task.status == QStringLiteral("已完成")) {
            ++completed;
        }
    }
    const QDate today = QDate::currentDate();
    const QDate thisMonth(today.year(), today.month(), 1);
    QMap<QDate, QVector<TeamActivity>> history;
    history.insert(thisMonth, QVector<TeamActivity>());
    for (const TeamActivity& activity : m_service.teamActivities()) {
        const QDate day = activity.activityDate;
        if (activity.memberName == it->name && day.isValid() && day <= today)
            history[QDate(day.year(), day.month(), 1)].append(activity);
    }

    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("团队成员详情 · %1").arg(it->name));
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(22, 20, 22, 22);
    layout->setSpacing(12);
    layout->addWidget(caption(QStringLiteral("%1  ·  %2").arg(it->name, it->role),
                              QStringLiteral("sectionTitle")));
    layout->addWidget(caption(QStringLiteral("%1  ·  %2  ·  %3")
        .arg(it->id, it->active ? QStringLiteral("启用") : QStringLiteral("停用"), it->specialty)));
    auto* tabs = new QTabWidget;
    auto* monthPage = new QWidget;
    auto* monthLayout = new QVBoxLayout(monthPage);
    monthLayout->setSpacing(12);
    monthLayout->setContentsMargins(0, 12, 0, 0);
    auto* monthBar = new QHBoxLayout;
    auto* month = new QComboBox;
    month->setAccessibleName(QStringLiteral("工作记录月份"));
    for (const QDate& key : history.keys()) {
        month->insertItem(0, key.toString(QStringLiteral("yyyy 年 M 月")), key);
    }
    month->setCurrentIndex(0);
    monthBar->addWidget(month);
    monthBar->addStretch();
    auto* count = caption(QString());
    monthBar->addWidget(count);
    monthLayout->addLayout(monthBar);
    auto* timeline = new QTextBrowser;
    monthLayout->addWidget(timeline);
    const auto refreshMonth = [month, timeline, count, &history]() {
        auto& records = history[month->currentData().toDate()];
        std::stable_sort(records.begin(), records.end(),
                         [](const TeamActivity& left, const TeamActivity& right) {
                             return left.activityDate > right.activityDate;
                         });
        count->setText(QStringLiteral("%1 条记录").arg(records.size()));
        QString html;
        for (const TeamActivity& entry : records) {
            html += QStringLiteral(
                "<p style='line-height:150%;margin-bottom:16px'>"
                "<b style='color:#2E60E8'>%1</b>　<b>%2</b><br>"
                "<span style='color:#536A86'>%3  ·  %4</span><br>"
                "%5<br><b style='color:#087A6C'>%6</b></p>")
                .arg(entry.activityDate.toString(QStringLiteral("MM-dd")), entry.title.toHtmlEscaped(),
                     entry.actionType.toHtmlEscaped(), entry.projectTitle.toHtmlEscaped(),
                     entry.detail.toHtmlEscaped(), entry.result.toHtmlEscaped());
        }
        timeline->setHtml(html.isEmpty() ? QStringLiteral("<p>本月暂无工作记录。</p>") : html);
    };
    QObject::connect(month, &QComboBox::currentIndexChanged, &dialog, refreshMonth);
    refreshMonth();
    tabs->addTab(monthPage, QStringLiteral("月度记录"));

    auto* overview = new QTextBrowser;
    const auto paragraphs = [](const QStringList& items) {
        return items.isEmpty() ? QStringLiteral("暂无") : items.join(QStringLiteral("\n"))
            .toHtmlEscaped().replace('\n', QStringLiteral("<br>"));
    };
    const QString progress = total == 0 ? QStringLiteral("暂无任务")
        : QStringLiteral("已完成 %1 / %2 项（%3%）").arg(completed).arg(total)
            .arg(completed * 100.0 / total, 0, 'f', 1);
    overview->setHtml(QStringLiteral(
        "<h3>负责项目</h3><p style='line-height:160%'>%1</p>"
        "<h3>任务进度</h3><p>%2</p>")
        .arg(paragraphs(projects), progress));
    tabs->addTab(overview, QStringLiteral("项目与任务"));
    layout->addWidget(tabs, 1);
    auto* close = new QDialogButtonBox(QDialogButtonBox::Close);
    close->button(QDialogButtonBox::Close)->setText(QStringLiteral("关闭"));
    QObject::connect(close, &QDialogButtonBox::rejected, &dialog, &QDialog::accept);
    layout->addWidget(close);
    fitDialog(dialog, QSize(760, 610));
    dialog.exec();
}

DataImportPage::DataImportPage(CraftFlowService& service,
                               std::function<void()> importedCallback,
                               QWidget* parent)
    : QWidget(parent), m_service(service), m_importedCallback(std::move(importedCallback)) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 22, 28, 28);
    root->setSpacing(18);
    auto* tabs = new QTabWidget;
    tabs->setAccessibleName(QStringLiteral("数据接入方式"));
    auto* configPanel = new QFrame;
    auto* configLayout = cardLayout(configPanel);
    configLayout->addWidget(caption(QStringLiteral(
        "请选择已获授权的国际站或 CRM 导出文件、客户需求表或供应商资料。")));
    auto* form = formLayout();
    m_typeCombo = new QComboBox;
    m_typeCombo->addItem(QStringLiteral("客户询盘 / 出口项目"), QStringLiteral("projects"));
    m_typeCombo->addItem(QStringLiteral("供应商档案"), QStringLiteral("suppliers"));
    m_typeCombo->addItem(QStringLiteral("供应商报价"), QStringLiteral("quotes"));
    m_sourceCombo = new QComboBox;
    m_sourceCombo->addItems({QStringLiteral("阿里国际站导入"), QStringLiteral("CRM导入"),
                             QStringLiteral("CSV导入"), QStringLiteral("用户授权导出")});
    form->addRow(QStringLiteral("导入内容"), m_typeCombo);
    form->addRow(QStringLiteral("询盘来源"), m_sourceCombo);
    configLayout->addLayout(form);

    auto* actions = new QHBoxLayout;
    auto* importButton = new QPushButton(QStringLiteral("选择 CSV 并导入"));
    importButton->setProperty("role", QStringLiteral("primary"));
    auto* columns = new QPushButton(QStringLiteral("查看模板列"));
    columns->setCheckable(true);
    actions->addWidget(importButton);
    actions->addWidget(columns);
    actions->addStretch();
    configLayout->addLayout(actions);
    m_templateHint = caption(QString());
    m_templateHint->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    m_templateHint->hide();
    configLayout->addWidget(m_templateHint);
    connect(columns, &QPushButton::toggled, this, [this, columns](bool shown) {
        m_templateHint->setVisible(shown);
        columns->setText(shown ? QStringLiteral("收起模板列") : QStringLiteral("查看模板列"));
    });
    connect(m_typeCombo, &QComboBox::currentIndexChanged, this, [this, form](int) {
        // Supplier and quotation CSVs carry their own source column.
        form->setRowVisible(m_sourceCombo, m_typeCombo->currentData().toString() == QStringLiteral("projects"));
        updateTemplateHint();
    });
    configLayout->addStretch();
    tabs->addTab(configPanel, QStringLiteral("CSV 文件导入"));

    auto* apiPanel = new QFrame;
    auto* apiLayout = cardLayout(apiPanel);
    apiLayout->addWidget(caption(QStringLiteral(
        "默认地址会生成模拟询盘。接入真实数据时请填写授权的 HTTPS 接口，授权码不会写入文件。")));
    auto* apiForm = formLayout();
    m_apiUrl = new QLineEdit(QStringLiteral("mock://alibaba-inquiries"));
    m_apiUrl->setPlaceholderText(QStringLiteral("https://api.example.com/v1/inquiries"));
    m_apiToken = new QLineEdit;
    m_apiToken->setEchoMode(QLineEdit::Password);
    m_apiToken->setPlaceholderText(QStringLiteral("由平台提供，无需认证时可留空"));
    apiForm->addRow(QStringLiteral("接口地址"), m_apiUrl);
    apiForm->addRow(QStringLiteral("授权码"), m_apiToken);
    apiLayout->addLayout(apiForm);
    auto* apiButtons = new QHBoxLayout;
    m_apiAutoSync = new QCheckBox(QStringLiteral("每 30 秒自动同步"));
    auto* syncButton = new QPushButton(QStringLiteral("立即同步"));
    syncButton->setProperty("role", QStringLiteral("primary"));
    auto* mockButton = new QPushButton(QStringLiteral("生成模拟询盘"));
    apiButtons->addWidget(syncButton);
    apiButtons->addWidget(mockButton);
    apiButtons->addStretch();
    apiButtons->addWidget(m_apiAutoSync);
    apiLayout->addLayout(apiButtons);
    m_apiStatus = caption(QStringLiteral("尚未连接 API"));
    m_apiStatus->setStyleSheet(QStringLiteral(
        "background:rgba(225,237,254,140);color:#365680;border-radius:9px;padding:8px 12px;"));
    apiLayout->addWidget(m_apiStatus);
    apiLayout->addStretch();
    tabs->addTab(apiPanel, QStringLiteral("API 询盘同步"));
    root->addWidget(tabs);

    auto* resultPanel = new QFrame;
    auto* resultLayout = cardLayout(resultPanel);
    auto* resultHeader = new QHBoxLayout;
    resultHeader->addWidget(caption(QStringLiteral("导入结果"), QStringLiteral("sectionTitle")));
    resultHeader->addStretch();
    auto* sourceHelp = new QPushButton(QStringLiteral("数据来源与安全说明"));
    resultHeader->addWidget(sourceHelp);
    connect(sourceHelp, &QPushButton::clicked, this, [this]() {
        QDialog dialog(this);
        dialog.setWindowTitle(QStringLiteral("数据来源与安全说明"));
        auto* layout = new QVBoxLayout(&dialog);
        layout->setContentsMargins(22, 20, 22, 20);
        layout->setSpacing(14);
        auto* help = new QTextBrowser;
        help->setHtml(QStringLiteral(
            "<h3>课程演示</h3>"
            "<p>初始询盘、供应商和报价均为模拟数据。选择模拟接口可以生成测试询盘。</p>"
            "<h3>真实业务数据</h3>"
            "<p>使用已获授权的国际站或 CRM 导出文件、客户需求表、供应商资料和报价表。"
            "请按对应模板整理为 UTF-8 CSV。询盘的负责人必须是团队成员。</p>"
            "<p>API 需返回 JSON 数组，或包含 inquiries 或 data 数组的对象。"
            "请使用 HTTPS 接口。授权码由平台提供，仅在请求时使用，无需提供登录密码。</p>"
            "<h3>文件保存位置</h3>"
            "<p>模拟数据位于 data/seed，业务记录位于 data/runtime。CSV 原始副本归档到 %1。</p>"
            "<p>请妥善保管客户资料，不要将真实数据提交到公开仓库。</p>")
            .arg(QDir(m_service.dataDirectory()).filePath(QStringLiteral("imports")).toHtmlEscaped()));
        layout->addWidget(help);
        auto* close = new QDialogButtonBox(QDialogButtonBox::Close);
        close->button(QDialogButtonBox::Close)->setText(QStringLiteral("关闭"));
        connect(close, &QDialogButtonBox::rejected, &dialog, &QDialog::accept);
        layout->addWidget(close);
        fitDialog(dialog, QSize(600, 510));
        dialog.exec();
    });
    resultLayout->addLayout(resultHeader);
    m_result = new QTextBrowser;
    m_result->setMinimumHeight(106);
    m_result->setPlainText(QStringLiteral(
        "暂无导入记录。导入后，这里会显示成功条数、跳过条数以及出错的行号。"));
    resultLayout->addWidget(m_result, 1);
    root->addWidget(resultPanel, 1);

    connect(importButton, &QPushButton::clicked, this, [this]() { chooseAndImport(); });
    connect(syncButton, &QPushButton::clicked, this, [this]() { syncApi(false); });
    connect(mockButton, &QPushButton::clicked, this, [this]() {
        m_apiUrl->setText(QStringLiteral("mock://alibaba-inquiries"));
        syncApi(false);
    });
    m_apiTimer = new QTimer(this);
    m_apiTimer->setInterval(30000);
    connect(m_apiTimer, &QTimer::timeout, this, [this]() { syncApi(true); });
    connect(m_apiAutoSync, &QCheckBox::toggled, this, [this](bool enabled) {
        if (enabled) {
            m_apiTimer->start();
            m_apiStatus->setText(QStringLiteral("自动同步已开启，每 30 秒拉取一次。"));
        } else {
            m_apiTimer->stop();
            m_apiStatus->setText(QStringLiteral("自动同步已关闭。"));
        }
    });
    updateTemplateHint();
}

void DataImportPage::updateTemplateHint() {
    const QString type = m_typeCombo->currentData().toString();
    if (type == QStringLiteral("projects")) {
        m_templateHint->setText(QStringLiteral(
            "询盘模板列：source_record_id, title, buyer, country, category, quantity, unitBudget, "
            "currency, targetDate, customization, complexity, owner, status, notes, projectType; "
            "导入后先进入待确认询盘，AI 分析建议接后再确认立项"));
    } else if (type == QStringLiteral("suppliers")) {
        m_templateHint->setText(QStringLiteral(
            "供应商模板列：name, country, category, minQuantity, leadDays, historyOrders, "
            "onTimeOrders, responseHours, baseUnitPriceUsd, certification, verified, source；"
            "准时率由 historyOrders 和 onTimeOrders 自动计算，0 单表示暂无历史记录"));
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

void DataImportPage::syncApi(bool silent) {
    if (m_apiSyncing) {
        return;
    }
    m_apiSyncing = true;
    m_apiStatus->setText(QStringLiteral("正在连接 API…"));
    QCoreApplication::processEvents();
    try {
        const ApiSyncResult result = ApiInquiryService::fetchInquiries(
            QUrl(m_apiUrl->text().trimmed()), m_apiToken->text(), m_service);
        const QString importedText = result.imported.summary();
        m_apiStatus->setText(QStringLiteral("同步成功：导入 %1 条，跳过 %2 条。")
                                 .arg(result.imported.importedRows)
                                 .arg(result.imported.skippedRows));
        m_result->setHtml(QStringLiteral(
            "<b>%1</b><br><br>%2<br><br>%3")
            .arg(result.simulated ? QStringLiteral("模拟 API 询盘已接收")
                                  : QStringLiteral("真实 API 询盘拉取完成"),
                 result.message.toHtmlEscaped(),
                 importedText.toHtmlEscaped().replace('\n', QStringLiteral("<br>"))));
        if (m_importedCallback) {
            m_importedCallback();
        }
    } catch (const std::exception& error) {
        const QString message = QString::fromUtf8(error.what());
        m_apiStatus->setText(QStringLiteral("API 同步失败：%1").arg(message));
        if (!silent) {
            QMessageBox::warning(this, QStringLiteral("API 实时同步"), message);
        }
    }
    m_apiSyncing = false;
}

} // namespace craftflow::ui

