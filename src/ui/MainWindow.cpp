#include "ui/MainWindow.h"

#include "core/SimulationService.h"
#include "ui/ClickSoundPlayer.h"
#include "ui/Components.h"
#include "ui/ExpertWorkspace.h"
#include "ui/ManagementPages.h"

#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QCompleter>
#include <QDate>
#include <QDateEdit>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QIcon>
#include <QGuiApplication>
#include <QSizePolicy>
#include <QScreen>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QSet>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QSplitter>
#include <QStackedWidget>
#include <QStyledItemDelegate>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTabWidget>
#include <QTextEdit>
#include <QTextBrowser>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>

namespace craftflow::ui {
namespace {

const QStringList pageTitles = {
    QStringLiteral("项目总览"), QStringLiteral("项目立项"), QStringLiteral("AI 行动规划"),
    QStringLiteral("供应商与采购"), QStringLiteral("交付与追踪"),
    QStringLiteral("团队与负责人"), QStringLiteral("数据来源与导入"), QStringLiteral("菜单")
};

// Each 24-unit tile has the same optical centre, regardless of the installed fonts.
QIcon navigationIcon(const QPixmap& strip, int index) {
    const int size = strip.height();
    const QPixmap tile = strip.copy(index * size, 0, size, size);
    QPixmap active = tile;
    QPainter painter(&active);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(active.rect(), Qt::white);
    painter.end();
    QIcon result;
    result.addPixmap(tile, QIcon::Normal, QIcon::Off);
    result.addPixmap(active, QIcon::Normal, QIcon::On);
    return result;
}

QString pageStyles(int baseFontSize, int glassPercent) {
    const int glassAlpha = std::clamp(glassPercent, 65, 98) * 255 / 100;
    return QStringLiteral(R"QSS(
        * { font-family: "Microsoft YaHei UI", "Segoe UI"; font-size: %1px; color: #182e4d; }
        QMainWindow { background:#e9f2ff; }
        QWidget#root { border-image: url(:/ui/backdrop.svg) 0 0 0 0 stretch stretch; }
        QStackedWidget, QSplitter, QScrollArea, QAbstractScrollArea, QWidget#pageCanvas, QWidget#evalViewport,
        QWidget#qt_scrollarea_viewport {
            border:none; background:transparent;
        }
        QSplitter::handle { background:transparent; }
        QSplitter::handle:hover { background:#b9d1fb; }
        QFrame#sidebar {
            background:qlineargradient(x1:0,y1:0,x2:0.6,y2:1,stop:0 rgba(255,255,255,220),stop:1 rgba(244,250,255,175));
            border-right:1px solid rgba(255,255,255,215);
        }
        QLabel#brand { color:#15325b; font-family:"Segoe UI"; font-size:22px; font-weight:700; }
        QLabel#brandSub { color:#597092; font-size: %3px; }
        QPushButton#navButton {
            color:#435e80; background:transparent; border:1px solid transparent; border-radius:12px;
            text-align:left; padding:10px 12px; font-weight:500;
        }
        QPushButton#navButton:hover { background:rgba(255,255,255,190); color:#234d99; }
        QPushButton#navButton:checked {
            background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #376df0,stop:1 #254dd7);
            color:white; font-weight:600;
        }
        QLabel#storageLabel { color:#127563; background:rgba(228,248,245,185); font-size:%3px;
            border:1px solid #c9ede9; border-radius:10px; padding:10px; }
        QWidget#topbar { background:rgba(255,255,255,135); border-bottom:1px solid rgba(255,255,255,210); }
        QLabel#pageTitle { color:#142f54; font-size:%4px; font-weight:700; }
        QLabel#pageSubtitle { color:#506785; font-size:%3px; }
        QFrame#card, QFrame#statCard {
            background:rgba(255,255,255,%2); border:1px solid rgba(255,255,255,246); border-radius:17px;
        }
        QFrame#introBanner { background:rgba(242,248,255,178); border:1px solid rgba(255,255,255,222); border-radius:14px; }
        QLabel#introTitle { color:#1e437d; font-size:%1px; font-weight:600; }
        QLabel#introBody, QLabel#statHint { color:#536c8c; font-size:%3px; }
        QLabel#statTitle { color:#445c7c; font-weight:600; }
        QLabel#statValue { font-size:30px; font-weight:700; }
        QLabel#sectionTitle, QLabel[role="sectionTitle"] { color:#182e4d; font-size:%5px; font-weight:700; }
        QLabel#muted, QLabel[role="muted"] { color:#506887; font-size:%3px; }
        QPushButton {
            border:1px solid #d2dff0; border-radius:10px; background:rgba(255,255,255,206);
            color:#304c70; padding:8px 14px; font-weight:600;
        }
        QPushButton:hover, QPushButton:focus { background:#f0f6ff; border-color:#92b1ed; }
        QPushButton:pressed { background:#deebfd; }
        QPushButton[role="primary"] { background:#2e60e8; color:white; border-color:#2e60e8; }
        QPushButton[role="primary"]:hover, QPushButton[role="primary"]:pressed { background:#214fcf; }
        QPushButton[role="accent"] { background:#087f77; color:white; border-color:#087f77; }
        QPushButton[role="accent"]:hover, QPushButton[role="accent"]:pressed { background:#056d65; }
        QPushButton[role="danger"] { color:#b9384e; }
        QPushButton[role="danger"]:hover { background:#fff3f4; border-color:#eaafbb; }
        QPushButton:disabled, QPushButton[role]:disabled { color:#8798ae; background:#edf2f8; border-color:#e4e9f0; }
        QLineEdit, QComboBox, QDateEdit, QSpinBox, QDoubleSpinBox, QTextEdit, QListWidget {
            background:rgba(255,255,255,209); border:1px solid #cfddf0; border-radius:10px;
            padding:8px 10px; selection-background-color:#2e60e8; selection-color:white;
        }
        QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QSpinBox:focus,
        QDoubleSpinBox:focus, QTextEdit:focus { border-color:#6292f0; background:#fff; }
        QComboBox::drop-down, QDateEdit::drop-down { border:none; width:30px; }
        QComboBox::down-arrow, QDateEdit::down-arrow { image:url(:/ui/dropdown.svg); width:14px; height:14px; }
        QComboBox QAbstractItemView, QCalendarWidget QAbstractItemView {
            background:white; border:1px solid #dbe4ef; outline:none; selection-background-color:#e5efff; selection-color:#1a489e;
        }
        QToolTip { color:#23426a; background:#fff; border:1px solid #cedef1; padding:6px; }
        QTextBrowser { background:rgba(248,251,255,180); border-color:#e4edf9; padding:10px 12px; }
        QTableWidget {
            background:rgba(255,255,255,122); alternate-background-color:rgba(239,246,255,130); border:none;
            gridline-color:transparent; selection-background-color:#dfeaff;
            selection-color:#193b72; outline:none;
        }
        QTableWidget::item { padding:3px 9px; border-bottom:1px solid #e8eff9; }
        QTableWidget::item:hover { background:#e9f3ff; }
        QHeaderView, QTableCornerButton::section { background:#edf4fc; border:none; }
        QHeaderView::section {
            background:#edf4fc; color:#486382; border:none; border-bottom:1px solid #e2e9f2;
            padding:9px; font-weight:600;
        }
        QScrollBar:vertical { width:10px; background:transparent; }
        QScrollBar:horizontal { height:10px; background:transparent; }
        QScrollBar::handle { background:#b7cbe4; border-radius:5px; min-height:32px; min-width:32px; }
        QScrollBar::handle:hover { background:#87a9d8; }
        QScrollBar::add-line, QScrollBar::sub-line { height:0; width:0; }
        QScrollBar::add-page, QScrollBar::sub-page { background:transparent; }
        QScrollArea > QWidget > QWidget { background:transparent; }
        QSlider::groove:horizontal {
            height: 6px; background: #dce5f0; border-radius: 3px;
        }
        QSlider::sub-page:horizontal { background: #2f6fed; border-radius: 3px; }
        QSlider::handle:horizontal {
            width: 18px; margin: -6px 0; border-radius: 9px;
            background: #ffffff; border: 2px solid #2f6fed;
        }
        QCheckBox { color: #344b68; spacing: 10px; font-weight: 600; }
        QCheckBox::indicator { width:44px; height:24px; image:url(:/ui/switchOff.svg); }
        QCheckBox::indicator:checked { image:url(:/ui/switchOn.svg); }
        QDialog { background:qlineargradient(x1:0,y1:0,x2:0.65,y2:1,stop:0 #e7f2ff,stop:0.55 #f6faff,stop:1 #e8f7f8); }
        QDialogButtonBox QPushButton { min-width:72px; }
        QPushButton:default { background:#2e60e8; color:white; border-color:#2e60e8; }
        QGroupBox { font-weight: 700; border: 1px solid #dfe7f0; border-radius: 10px; margin-top: 12px; padding-top: 12px; }
        QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; }
        QTabWidget::pane { border:none; background:transparent; }
        QTabBar::base { border:none; background:transparent; }
        QTabBar::tab {
            background: rgba(255,255,255,170); color: #687b95; border: 1px solid rgba(255,255,255,210);
            border-bottom: none; border-top-left-radius: 10px; border-top-right-radius: 10px;
            padding: 10px 18px; margin-right: 5px; font-weight: 650;
        }
        QTabBar::tab:selected { background: rgba(255,255,255,238); color: #245ed1; }
        QTabBar::tab:hover:!selected { background: rgba(255,255,255,215); color: #314d70; }
        QMenuBar { background: #ffffff; color: #314560; border-bottom: 1px solid #e5ebf3; }
        QMenuBar::item:selected { background: #edf3fb; }
        QMenu { background: #ffffff; border: 1px solid #dce5ef; padding: 6px; }
        QMenu::item { padding: 8px 28px 8px 12px; border-radius: 5px; }
        QMenu::item:selected { background: #edf3fb; }
    )QSS").arg(baseFontSize).arg(glassAlpha).arg(std::max(12,baseFontSize-1))
           .arg(baseFontSize+10).arg(baseFontSize+3);
}

QFrame* makeCard(QWidget* parent = nullptr) {
    auto* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("card"));
    return card;
}

QWidget* makeScrollablePage(QWidget* content) {
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setAutoFillBackground(false);
    scroll->viewport()->setAutoFillBackground(false);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    content->setAutoFillBackground(false);
    scroll->setWidget(content);
    return scroll;
}

QScrollArea* makeFormScroll(QWidget* content) {
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setAutoFillBackground(false);
    scroll->viewport()->setAutoFillBackground(false);
    content->setAutoFillBackground(false);
    content->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    const auto* screen = QGuiApplication::primaryScreen();
    scroll->setMinimumHeight(250);
    scroll->setMaximumHeight(screen ? qMax(260, screen->availableGeometry().height() * 68 / 100) : 560);
    scroll->setWidget(content);
    return scroll;
}

QFrame* makePageIntro(const QString& title, const QString& body, QWidget* parent = nullptr) {
    auto* banner = new QFrame(parent);
    banner->setObjectName(QStringLiteral("introBanner"));
    auto* layout = new QHBoxLayout(banner);
    layout->setContentsMargins(16, 13, 16, 13);
    layout->setSpacing(12);
    auto* marker = new QLabel(QStringLiteral("说明"));
    marker->setAlignment(Qt::AlignCenter);
    marker->setStyleSheet(QStringLiteral(
        "background:#2f6fed;color:white;border-radius:9px;padding:4px 9px;font-weight:750;"));
    auto* textLayout = new QVBoxLayout;
    textLayout->setSpacing(6);
    auto* titleLabel = new QLabel(title);
    titleLabel->setWordWrap(true);
    titleLabel->setObjectName(QStringLiteral("introTitle"));
    auto* bodyLabel = new QLabel(body);
    bodyLabel->setObjectName(QStringLiteral("introBody"));
    bodyLabel->setWordWrap(true);
    textLayout->addWidget(titleLabel);
    textLayout->addWidget(bodyLabel);
    layout->addWidget(marker, 0, Qt::AlignTop);
    layout->addLayout(textLayout, 1);
    return banner;
}

QPushButton* makeButton(const QString& text, const QString& role = {}, QWidget* parent = nullptr) {
    auto* button = new QPushButton(text, parent);
    if (!role.isEmpty()) {
        button->setProperty("role", role);
    }
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QTableWidget* makeTable(const QStringList& headers, QWidget* parent = nullptr) {
    auto* table = new QTableWidget(0, headers.size(), parent);
    table->setHorizontalHeaderLabels(headers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setWordWrap(false);
    table->setTextElideMode(Qt::ElideRight);
    table->setShowGrid(false);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(44);
    table->horizontalHeader()->setHighlightSections(false);
    table->horizontalHeader()->setStretchLastSection(true);
    if (headers.size() > 0) {
        table->horizontalHeader()->setSectionResizeMode(headers.size() - 1, QHeaderView::Stretch);
    }
    return table;
}

void setTableItem(QTableWidget* table, int row, int column, const QString& text,
                  const QVariant& userData = {}, const QString& tone = {}) {
    auto* item = new QTableWidgetItem(text);
    item->setToolTip(text);
    if (userData.isValid()) {
        item->setData(Qt::UserRole, userData);
    }
    if (!tone.isEmpty()) {
        const QColor color = tone == QStringLiteral("green") ? QColor("#16866f")
            : tone == QStringLiteral("red") ? QColor("#c94141")
            : tone == QStringLiteral("orange") ? QColor("#c75b27")
            : QColor("#2d5fc5");
        item->setForeground(color);
        QFont font = item->font();
        font.setBold(true);
        item->setFont(font);
    }
    table->setItem(row, column, item);
}

void finishTableColumns(QTableWidget* table) {
    table->resizeColumnsToContents();
    auto* header = table->horizontalHeader();
    for (int column = 0; column + 1 < header->count(); ++column) {
        header->setSectionResizeMode(column, QHeaderView::ResizeToContents);
    }
    if (header->count() > 0) {
        header->setSectionResizeMode(header->count() - 1, QHeaderView::Stretch);
    }
}

QString severityTone(RiskLevel level) {
    return level == RiskLevel::High ? QStringLiteral("red")
         : level == RiskLevel::Medium ? QStringLiteral("orange")
         : QStringLiteral("green");
}

QString selectedId(const QTableWidget* table) {
    if (!table || table->currentRow() < 0) {
        return {};
    }
    const QTableWidgetItem* item = table->item(table->currentRow(), 0);
    return item ? item->data(Qt::UserRole).toString() : QString();
}

void configureCombo(QComboBox* combo) {
    combo->setMinimumHeight(36);
    combo->setMinimumWidth(160);
    combo->setMinimumContentsLength(14);
    combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
}

// Keep the full string available to the completer. At rest show only the project
// name and identifier, eliding at character boundaries instead of clipping glyphs.
class ProjectSearchEdit final : public QLineEdit {
public:
    explicit ProjectSearchEdit(QComboBox* combo) : QLineEdit(combo), m_combo(combo) {}

protected:
    void paintEvent(QPaintEvent* event) override {
        const int row = m_combo->currentIndex();
        if (row < 0 || text() != m_combo->itemText(row)) {
            QLineEdit::paintEvent(event);
            return;
        }
        const QRect area = contentsRect().adjusted(2, 0, -2, 0);
        const QString label = m_combo->itemData(row, Qt::UserRole + 1).toString();
        QPainter painter(this);
        painter.setPen(palette().color(QPalette::Text));
        painter.drawText(area, Qt::AlignVCenter | Qt::AlignLeft,
                         fontMetrics().elidedText(label, Qt::ElideRight, area.width()));
    }

private:
    QComboBox* m_combo;
};

class ProjectOptionDelegate final : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override {
        QStyleOptionViewItem item(option);
        initStyleOption(&item, index);
        const QString shortLabel = index.data(Qt::UserRole + 1).toString();
        if (!shortLabel.isEmpty()) item.text = shortLabel;
        QStyledItemDelegate::paint(painter, item, index);
    }

    QSize sizeHint(const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override {
        QSize size = QStyledItemDelegate::sizeHint(option, index);
        size.setHeight(qMax(size.height() + 10, option.fontMetrics.height() + 18));
        return size;
    }
};

void configureProjectPicker(QComboBox* combo) {
    combo->view()->setMinimumWidth(620);
    combo->view()->setItemDelegate(new ProjectOptionDelegate(combo));
    if (auto* completer = combo->completer()) {
        completer->popup()->setMinimumWidth(620);
        completer->popup()->setItemDelegate(new ProjectOptionDelegate(combo));
    }
}

void addProjectOption(QComboBox* combo, const RfqOrder& order) {
    const QString label = order.title + QStringLiteral(" · ") + order.id;
    const QString full = label + QStringLiteral(" · ") + order.buyer + QStringLiteral(" · ") + order.owner;
    combo->addItem(full, order.id);
    combo->setItemData(combo->count() - 1, label, Qt::UserRole + 1);
    combo->setItemData(combo->count() - 1, full, Qt::ToolTipRole);
}

void searchProjects(QComboBox* combo) {
    const QString query = combo->currentText().trimmed();
    const bool unchanged = query == combo->itemText(combo->currentIndex()).trimmed();
    combo->setFocus(Qt::ShortcutFocusReason);
    if (unchanged) combo->lineEdit()->clear();
    if (auto* completer = combo->completer()) {
        completer->setCompletionPrefix(unchanged ? QString() : query);
        completer->complete();
    }
}

bool isPendingInquiry(const RfqOrder& order) {
    return order.status == QStringLiteral("待确认询盘");
}

std::vector<RfqOrder> establishedOrders(const CraftFlowService& service) {
    std::vector<RfqOrder> result;
    for (const RfqOrder& order : service.orders()) {
        if (!isPendingInquiry(order)) {
            result.push_back(order);
        }
    }
    return result;
}

void showPendingInquiryBlocked(QWidget* parent, const RfqOrder& order,
                               const QString& target) {
    QMessageBox::information(
        parent, QStringLiteral("询盘尚未立项"),
        QStringLiteral("“%1”（%2）目前仍是待确认询盘，不能进入%3。\n\n"
                       "请先到“项目立项”完成 AI 可接性分析，并由立项负责人确认立项。")
            .arg(order.title, order.id, target));
}

std::optional<RfqOrder> orderDialog(QWidget* parent, const RfqOrder* existing,
                                    const std::vector<TeamMember>& members) {
    QDialog dialog(parent);
    dialog.setWindowTitle(existing ? QStringLiteral("编辑出口项目") : QStringLiteral("新建出口项目"));
    dialog.setMinimumWidth(590);
    auto* root = new QVBoxLayout(&dialog);
    auto* formWidget = new QWidget;
    auto* form = new QFormLayout(formWidget);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setSpacing(11);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

    auto* title = new QLineEdit(existing ? existing->title : QString());
    auto* projectType = new QComboBox;
    projectType->addItem(QStringLiteral("客户询盘型"));
    projectType->setEnabled(false);
    auto* buyer = new QLineEdit(existing ? existing->buyer : QStringLiteral("待确认客户"));
    auto* country = new QLineEdit(existing ? existing->country : QStringLiteral("英国"));
    auto* category = new QComboBox;
    category->setEditable(true);
    category->addItems({QStringLiteral("应援棒"), QStringLiteral("照片小卡"),
                        QStringLiteral("派对用品"), QStringLiteral("应援礼盒"),
                        QStringLiteral("徽章挂件"), QStringLiteral("其他周边")});
    if (existing) {
        category->setCurrentText(existing->category);
    }
    auto* quantity = new QSpinBox;
    quantity->setRange(1, 10000000);
    quantity->setValue(existing ? existing->quantity : 500);
    auto* budget = new QDoubleSpinBox;
    budget->setRange(0.0, 1000000.0);
    budget->setDecimals(2);
    budget->setPrefix(QStringLiteral("$ "));
    budget->setValue(existing ? existing->unitBudget : 5.0);
    auto* currency = new QComboBox;
    currency->addItems({QStringLiteral("USD"), QStringLiteral("CNY"), QStringLiteral("EUR")});
    currency->setCurrentText(existing ? existing->currency : QStringLiteral("USD"));
    auto* target = new QDateEdit;
    target->setCalendarPopup(true);
    target->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    target->setDate(existing ? existing->targetDate : QDate::currentDate().addDays(45));
    auto* complexity = new QSpinBox;
    complexity->setRange(1, 5);
    complexity->setValue(existing ? existing->complexity : 3);
    complexity->setSuffix(QStringLiteral(" / 5"));
    auto* complexityHint = new QLabel(QStringLiteral(
        "1 现货改标 · 2 简单印刷包装 · 3 常规定制 · 4 私模或多工艺 · 5 复杂电子/多部件联动"));
    complexityHint->setWordWrap(true);
    complexityHint->setStyleSheet(QStringLiteral("color:#6f829c;"));
    QObject::connect(complexity, QOverload<int>::of(&QSpinBox::valueChanged),
                     &dialog, [complexityHint](int value) {
                static const QStringList meanings = {
                    QStringLiteral("1 级：现货贴标或改包装，基本不改变产品结构"),
                    QStringLiteral("2 级：简单印刷、换色或标准包装定制"),
                    QStringLiteral("3 级：常规定制，需要打样并控制多个规格"),
                    QStringLiteral("4 级：私模、多工艺或多配件组合，需要较长时间验证"),
                    QStringLiteral("5 级：复杂电子、多部件联动或高合规要求，延期风险最高")
                };
                complexityHint->setText(meanings.at(std::clamp(value - 1, 0, 4)));
            });
    auto* customization = new QTextEdit;
    customization->setAcceptRichText(false);
    customization->setMinimumHeight(75);
    customization->setPlaceholderText(QStringLiteral(
        "填写尺寸、材料、颜色、印刷、灯效、电池、包装、配件、Logo 和版权/授权要求。例如：透明灯罩，三档白光与蓝光，私模手柄，定制挂绳，电池版。"));
    customization->setPlainText(existing ? existing->customization : QString());
    auto* status = new QComboBox;
    status->setEditable(true);
    status->addItems({QStringLiteral("项目立项"), QStringLiteral("供应商开发"), QStringLiteral("询价中"),
                      QStringLiteral("报价比较"), QStringLiteral("打样确认"), QStringLiteral("生产中"),
                      QStringLiteral("质检中"), QStringLiteral("运输中"), QStringLiteral("已完成")});
    status->setCurrentText(existing ? existing->status : QStringLiteral("项目立项"));
    auto* notes = new QLineEdit(existing ? existing->notes : QString());
    auto* owner = new QComboBox;
    for (const TeamMember& member : members) {
        if (member.active) {
            owner->addItem(member.name);
        }
    }
    if (existing) {
        const int ownerIndex = owner->findText(existing->owner);
        if (ownerIndex >= 0) owner->setCurrentIndex(ownerIndex);
    }

    form->addRow(QStringLiteral("项目类型"), projectType);
    form->addRow(QStringLiteral("项目名称"), title);
    form->addRow(QStringLiteral("采购方/目标客户"), buyer);
    form->addRow(QStringLiteral("目的国家"), country);
    form->addRow(QStringLiteral("定制品类"), category);
    form->addRow(QStringLiteral("订单数量"), quantity);
    form->addRow(QStringLiteral("单位预算"), budget);
    form->addRow(QStringLiteral("预算币种"), currency);
    form->addRow(QStringLiteral("目标交期"), target);
    form->addRow(QStringLiteral("工艺与交付难度"), complexity);
    form->addRow(QString(), complexityHint);
    form->addRow(QStringLiteral("产品与定制规格"), customization);
    form->addRow(QStringLiteral("订单状态"), status);
    form->addRow(QStringLiteral("项目负责人"), owner);
    form->addRow(QStringLiteral("备注"), notes);
    root->addWidget(makeFormScroll(formWidget));
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("保存出口项目"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    root->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted) {
        return std::nullopt;
    }
    RfqOrder order;
    if (existing) {
        order.id = existing->id;
    }
    order.title = title->text();
    order.projectType = projectType->currentText();
    order.buyer = buyer->text();
    order.country = country->text();
    order.category = category->currentText();
    order.quantity = quantity->value();
    order.unitBudget = budget->value();
    order.currency = currency->currentText();
    order.targetDate = target->date();
    order.complexity = complexity->value();
    order.customization = customization->toPlainText();
    order.status = status->currentText();
    order.owner = owner->currentText().isEmpty() ? QStringLiteral("待分配") : owner->currentText();
    order.source = existing ? existing->source : QStringLiteral("用户录入");
    order.sourceRecordId = existing ? existing->sourceRecordId : QString();
    order.notes = notes->text();
    return order;
}

std::optional<Supplier> supplierDialog(QWidget* parent, const Supplier* existing) {
    QDialog dialog(parent);
    dialog.setWindowTitle(existing ? QStringLiteral("编辑供应商") : QStringLiteral("新建供应商"));
    dialog.setMinimumWidth(620);
    auto* root = new QVBoxLayout(&dialog);
    auto* formWidget = new QWidget;
    auto* form = new QFormLayout(formWidget);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setSpacing(11);
    auto* name = new QLineEdit(existing ? existing->name : QString());
    auto* country = new QLineEdit(existing ? existing->country : QStringLiteral("中国"));
    auto* category = new QComboBox;
    category->setEditable(true);
    category->addItems({QStringLiteral("应援棒"), QStringLiteral("照片小卡"),
                        QStringLiteral("派对用品"), QStringLiteral("应援礼盒"),
                        QStringLiteral("徽章挂件"), QStringLiteral("其他周边")});
    category->setCurrentText(existing ? existing->category : QStringLiteral("应援棒"));
    auto* minQty = new QSpinBox;
    minQty->setRange(1, 10000000);
    minQty->setValue(existing ? existing->minQuantity : 300);
    auto* leadDays = new QSpinBox;
    leadDays->setRange(1, 3650);
    leadDays->setValue(existing ? existing->leadDays : 20);
    leadDays->setSuffix(QStringLiteral(" 天"));
    auto* historyOrders = new QSpinBox;
    historyOrders->setRange(0, 1000000);
    historyOrders->setSpecialValueText(QStringLiteral("暂无记录"));
    historyOrders->setValue(existing ? existing->historyOrders : 0);
    auto* onTimeOrders = new QSpinBox;
    onTimeOrders->setRange(0, existing ? existing->historyOrders : 0);
    onTimeOrders->setValue(existing ? existing->onTimeOrders : 0);
    auto* onTimeDisplay = new QLabel;
    onTimeDisplay->setWordWrap(true);
    onTimeDisplay->setObjectName(QStringLiteral("muted"));
    auto updateRate = [=]() {
        onTimeOrders->setMaximum(historyOrders->value());
        if (historyOrders->value() == 0) {
            onTimeOrders->setValue(0);
            onTimeDisplay->setText(QStringLiteral("暂无记录，匹配时按中性值计算"));
        } else {
            const double rate = static_cast<double>(onTimeOrders->value()) / historyOrders->value();
            onTimeDisplay->setText(QStringLiteral("%1%（%2 / %3）")
                                       .arg(rate * 100.0, 0, 'f', 1)
                                       .arg(onTimeOrders->value()).arg(historyOrders->value()));
        }
    };
    QObject::connect(historyOrders, QOverload<int>::of(&QSpinBox::valueChanged),
                     &dialog, [=](int) { updateRate(); });
    QObject::connect(onTimeOrders, QOverload<int>::of(&QSpinBox::valueChanged),
                     &dialog, [=](int) { updateRate(); });
    updateRate();
    auto* response = new QSpinBox;
    response->setRange(1, 1000);
    response->setValue(existing ? existing->responseHours : 12);
    response->setSuffix(QStringLiteral(" 小时"));
    auto* price = new QDoubleSpinBox;
    price->setRange(0.0, 1000000.0);
    price->setPrefix(QStringLiteral("$ "));
    price->setDecimals(2);
    price->setValue(existing ? existing->baseUnitPriceUsd : 5.0);
    auto* certification = new QLineEdit(existing ? existing->certification : QString());
    auto* verified = new QCheckBox(QStringLiteral("已完成平台资质核验"));
    verified->setChecked(existing ? existing->verified : false);
    form->addRow(QStringLiteral("供应商名称"), name);
    form->addRow(QStringLiteral("所在国家"), country);
    form->addRow(QStringLiteral("能力标签"), category);
    form->addRow(QStringLiteral("最小起订量"), minQty);
    form->addRow(QStringLiteral("常规交期"), leadDays);
    form->addRow(QStringLiteral("历史完成单数"), historyOrders);
    form->addRow(QStringLiteral("其中准时交付"), onTimeOrders);
    form->addRow(QStringLiteral("准时交付率"), onTimeDisplay);
    form->addRow(QStringLiteral("平均响应时间"), response);
    form->addRow(QStringLiteral("参考单价（美元）"), price);
    form->addRow(QStringLiteral("认证/资质"), certification);
    form->addRow(QString(), verified);
    root->addWidget(makeFormScroll(formWidget));
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("保存供应商"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    root->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted) {
        return std::nullopt;
    }
    Supplier supplier;
    if (existing) {
        supplier.id = existing->id;
    }
    supplier.name = name->text();
    supplier.country = country->text();
    supplier.category = category->currentText();
    supplier.minQuantity = minQty->value();
    supplier.leadDays = leadDays->value();
    supplier.historyOrders = historyOrders->value();
    supplier.onTimeOrders = historyOrders->value() > 0 ? onTimeOrders->value() : 0;
    supplier.onTimeRate = supplier.historyOrders > 0
        ? static_cast<double>(supplier.onTimeOrders) / supplier.historyOrders : 0.75;
    supplier.responseHours = response->value();
    supplier.baseUnitPriceUsd = price->value();
    supplier.certification = certification->text();
    supplier.verified = verified->isChecked();
    supplier.source = existing ? existing->source : QStringLiteral("用户录入");
    return supplier;
}

} // namespace

MainWindow::MainWindow(FileRepository repository, QWidget* parent)
    : QMainWindow(parent), m_service(std::move(repository)) {
    m_service.load();
    QSettings settings;
    m_uiFontSize = std::clamp(settings.value(QStringLiteral("ui/fontSize"), 14).toInt(), 11, 18);
    m_glassOpacity = std::clamp(settings.value(QStringLiteral("ui/glassOpacity"), 86).toInt(), 65, 98);
    m_soundPlayer = new ClickSoundPlayer(m_service.dataDirectory(), this);
    m_soundPlayer->setEnabled(settings.value(QStringLiteral("ui/clickSound"), true).toBool());
    setWindowTitle(QStringLiteral("CraftFlow — 演唱会周边与派对用品跨境定制协同"));
    resize(1460, 900);
    setMinimumSize(980, 640);
    buildInterface();
    applyTheme();
    buildMenus();
    refreshAll();
}

void MainWindow::applyTheme() {
    setStyleSheet(pageStyles(m_uiFontSize, m_glassOpacity));
    if (m_pageTitle) m_pageTitle->setStyleSheet(QStringLiteral("font-size:%1px;").arg(m_uiFontSize + 10));
    if (auto* topbar = findChild<QWidget*>(QStringLiteral("topbar")))
        topbar->setMinimumHeight(std::max(82, m_uiFontSize * 5 + 12));
}

void MainWindow::setUiFontSize(int pixelSize) {
    m_uiFontSize = std::clamp(pixelSize, 11, 18);
    QFont applicationFont = QApplication::font();
    applicationFont.setPixelSize(m_uiFontSize);
    QApplication::setFont(applicationFont);
    applyTheme();
    QSettings().setValue(QStringLiteral("ui/fontSize"), m_uiFontSize);
}

void MainWindow::setGlassOpacity(int opacityPercent) {
    m_glassOpacity = std::clamp(opacityPercent, 65, 98);
    applyTheme();
    QSettings().setValue(QStringLiteral("ui/glassOpacity"), m_glassOpacity);
}

void MainWindow::buildMenus() {
    QMenu* fileMenu = menuBar()->addMenu(QStringLiteral("文件(&F)"));
    fileMenu->addAction(QStringLiteral("刷新全部数据"), QKeySequence(Qt::Key_F5), this,
                        [this]() { refreshAll(); });
    fileMenu->addAction(QStringLiteral("检查本地数据是否完整"), this, [this]() { validateStoredData(); });
    fileMenu->addSeparator();
    fileMenu->addAction(QStringLiteral("打开数据目录"), this, [this]() { openStorageDirectory(); });
    fileMenu->addSeparator();
    fileMenu->addAction(QStringLiteral("退出"), QKeySequence::Quit, this, &QWidget::close);

    QMenu* viewMenu = menuBar()->addMenu(QStringLiteral("视图(&V)"));
    QMenu* fontSizeMenu = viewMenu->addMenu(QStringLiteral("字体大小"));
    fontSizeMenu->addAction(QStringLiteral("小（11）"), this, [this]() { setUiFontSize(11); });
    fontSizeMenu->addAction(QStringLiteral("标准（13）"), this, [this]() { setUiFontSize(13); });
    fontSizeMenu->addAction(QStringLiteral("大（15）"), this, [this]() { setUiFontSize(15); });
    fontSizeMenu->addAction(QStringLiteral("特大（18）"), this, [this]() { setUiFontSize(18); });

    QMenu* helpMenu = menuBar()->addMenu(QStringLiteral("帮助(&H)"));
    helpMenu->addAction(QStringLiteral("关于 CraftFlow"), this, [this]() {
        QMessageBox::about(this, QStringLiteral("关于 CraftFlow"),
            QStringLiteral("<h2>CraftFlow 0.1</h2>"
                           "<p>面向演唱会应援棒、照片小卡和派对用品跨境定制业务的 AI 订单协同与交付系统。</p>"
                           "<p>支持 1–10 人共享项目协作，并可开启财务、采购、选品、合规专家会诊。</p>"
                           "<p>数据使用版本化 CSV 与 C++ 文件流持久化；风险模型完全离线运行。</p>"
                           "<p>课程项目 · 两人协作版</p>"));
    });
}

void MainWindow::buildInterface() {
    auto* central = new QWidget;
    central->setObjectName(QStringLiteral("root"));
    auto* rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto* sidebar = new QFrame;
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setMinimumWidth(168);
    sidebar->setMaximumWidth(228);
    auto* sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(14, 20, 14, 16);
    sidebarLayout->setSpacing(8);

    auto* brandRow = new QHBoxLayout;
    auto* logo = new QLabel;
    logo->setPixmap(QIcon(QStringLiteral(":/ui/mark.svg")).pixmap(QSize(36, 36)));
    auto* brand = new QLabel(QStringLiteral("CraftFlow"));
    brand->setObjectName(QStringLiteral("brand"));
    brandRow->setSpacing(10);
    brandRow->addWidget(logo);
    brandRow->addWidget(brand, 1);
    auto* brandSub = new QLabel(QStringLiteral("跨境定制 · 订单协同"));
    brandSub->setObjectName(QStringLiteral("brandSub"));
    sidebarLayout->addLayout(brandRow);
    sidebarLayout->addWidget(brandSub);
    sidebarLayout->addSpacing(20);

    m_navigationGroup = new QButtonGroup(this);
    m_navigationGroup->setExclusive(true);
    const QPixmap icons(QStringLiteral(":/ui/navigation.svg"));
    for (int index = 0; index < pageTitles.size(); ++index) {
        auto* button = new QPushButton(navigationIcon(icons, index), QStringLiteral("  ") + pageTitles.at(index));
        button->setAccessibleName(pageTitles.at(index));
        button->setIconSize(QSize(20, 20));
        button->setObjectName(QStringLiteral("navButton"));
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        m_navigationGroup->addButton(button, index);
        sidebarLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, index]() { navigate(index); });
    }
    m_navigationGroup->button(0)->setChecked(true);
    sidebarLayout->addStretch();

    m_storageLabel = new QLabel(QStringLiteral("●  本地自动保存"));
    m_storageLabel->setToolTip(QStringLiteral("数据格式：CRAFTFLOW_V6。可在“文件”菜单中打开数据目录。"));
    m_storageLabel->setObjectName(QStringLiteral("storageLabel"));
    m_storageLabel->setWordWrap(true);
    sidebarLayout->addWidget(m_storageLabel);

    auto* workspace = new QWidget;
    auto* workspaceLayout = new QVBoxLayout(workspace);
    workspaceLayout->setContentsMargins(0, 0, 0, 0);
    workspaceLayout->setSpacing(0);

    auto* topbar = new QWidget;
    topbar->setObjectName(QStringLiteral("topbar"));
    topbar->setMinimumHeight(std::max(82, m_uiFontSize * 5 + 12));
    topbar->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    auto* topbarLayout = new QHBoxLayout(topbar);
    topbarLayout->setContentsMargins(20, 10, 20, 10);
    topbarLayout->setSpacing(9);
    auto* headingLayout = new QVBoxLayout;
    headingLayout->setSpacing(6);
    m_pageTitle = new QLabel(QStringLiteral("项目总览"));
    m_pageTitle->setObjectName(QStringLiteral("pageTitle"));
    m_pageTitle->setStyleSheet(QStringLiteral("font-size:%1px;").arg(m_uiFontSize + 10));
    m_pageSubtitle = new QLabel(QStringLiteral("查看项目进度、风险与待办"));
    m_pageSubtitle->setObjectName(QStringLiteral("pageSubtitle"));
    m_pageSubtitle->setWordWrap(true);
    headingLayout->addWidget(m_pageTitle);
    headingLayout->addWidget(m_pageSubtitle);
    topbarLayout->addLayout(headingLayout, 1);
    m_projectContextLabel = new QLabel(QStringLiteral("当前项目"));
    m_projectContextLabel->setObjectName(QStringLiteral("pageSubtitle"));
    m_projectCombo = new QComboBox;
    configureCombo(m_projectCombo);
    m_projectCombo->setMinimumWidth(180);
    m_projectCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_projectCombo->setEditable(true);
    m_projectCombo->setLineEdit(new ProjectSearchEdit(m_projectCombo));
    m_projectCombo->view()->setMinimumWidth(530);
    m_projectCombo->setInsertPolicy(QComboBox::NoInsert);
    m_projectCombo->lineEdit()->setPlaceholderText(QStringLiteral("输入编号、产品、客户或负责人搜索"));
    auto* projectCompleter = new QCompleter(m_projectCombo->model(), m_projectCombo);
    projectCompleter->setCaseSensitivity(Qt::CaseInsensitive);
    projectCompleter->setFilterMode(Qt::MatchContains);
    projectCompleter->setCompletionMode(QCompleter::PopupCompletion);
    m_projectCombo->setCompleter(projectCompleter);
    configureProjectPicker(m_projectCombo);
    m_projectCombo->setToolTip(QStringLiteral("切换后，AI 规划、供应商、报价、成本和交付任务都只处理当前项目。"));
    connect(m_projectCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) {
                m_activeProjectId = m_projectCombo->currentData().toString();
                refreshAll();
            });
    topbarLayout->addWidget(m_projectContextLabel);
    topbarLayout->addWidget(m_projectCombo, 1);
    m_projectSearchButton = makeButton(QString(), QStringLiteral("primary"));
    QPixmap searchPixmap(20, 20);
    searchPixmap.fill(Qt::transparent);
    {
        QPainter painter(&searchPixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(QColor("#ffffff"), 2.2, Qt::SolidLine, Qt::RoundCap));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(QRectF(2.5, 2.5, 10.5, 10.5));
        painter.drawLine(QPointF(11.5, 11.5), QPointF(17.5, 17.5));
    }
    m_projectSearchButton->setIcon(QIcon(searchPixmap));
    m_projectSearchButton->setIconSize(QSize(18, 18));
    m_projectSearchButton->setFixedSize(38, 38);
    m_projectSearchButton->setToolTip(QStringLiteral("搜索当前项目"));
    m_projectSearchButton->setAccessibleName(QStringLiteral("搜索当前项目"));
    connect(m_projectSearchButton, &QPushButton::clicked, this, [this]() {
        searchProjects(m_projectCombo);
    });
    topbarLayout->addWidget(m_projectSearchButton);
    topbarLayout->addSpacing(10);
    m_refreshButton = makeButton(QStringLiteral("刷新"), QStringLiteral("primary"));
    connect(m_refreshButton, &QPushButton::clicked, this, [this]() { refreshAll(); });
    topbarLayout->addWidget(m_refreshButton);
    workspaceLayout->addWidget(topbar);

    m_pages = new QStackedWidget;
    m_pages->addWidget(makeScrollablePage(buildDashboardPage()));
    m_pages->addWidget(makeScrollablePage(buildOrdersPage()));
    m_expertWorkspace = new ExpertWorkspace(
        m_service,
        [this]() { return choosePendingInquiryForAi(); },
        [this]() { m_activeProjectId.clear(); refreshAll(); },
        [this]() {
            m_activeProjectId = m_expertWorkspace->activeProjectId();
            navigate(1);
            if (m_navigationGroup && m_navigationGroup->button(1)) {
                m_navigationGroup->button(1)->setChecked(true);
            }
            if (m_orderTable && !m_activeProjectId.isEmpty()) {
                for (int row = 0; row < m_orderTable->rowCount(); ++row) {
                    const QTableWidgetItem* item = m_orderTable->item(row, 0);
                    if (item && item->data(Qt::UserRole).toString() == m_activeProjectId) {
                        m_orderTable->setCurrentCell(row, 0);
                        break;
                    }
                }
            }
        });
    m_pages->addWidget(makeScrollablePage(m_expertWorkspace));
    m_pages->addWidget(buildSuppliersPage());
    m_pages->addWidget(makeScrollablePage(buildDeliveryPage()));
    m_teamPage = new TeamPage(m_service, [this]() { refreshAll(); });
    m_pages->addWidget(makeScrollablePage(m_teamPage));
    m_importPage = new DataImportPage(m_service, [this]() { refreshAll(); });
    m_pages->addWidget(makeScrollablePage(m_importPage));
    m_pages->addWidget(buildMenuPage());
    workspaceLayout->addWidget(m_pages, 1);

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(workspace, 1);
    setCentralWidget(central);
}

void MainWindow::navigate(int pageIndex) {
    static const QStringList subtitles = {
        QStringLiteral("查看项目进度、风险与待办"),
        QStringLiteral("评估客户询盘，指定立项负责人"),
        QStringLiteral("选择专家讨论项目，生成行动清单"),
        QStringLiteral("匹配供应商，比较成本与交期，决定是否采用报价"),
        QStringLiteral("更新任务、负责人和交期"),
        QStringLiteral("查看团队分工与个人工作记录"),
        QStringLiteral("导入客户询盘、供应商和报价，保留来源记录"),
        QStringLiteral("调整界面体验，查阅业务规则并验证风险模型")
    };
    if (pageIndex == 4 && !m_activeProjectId.isEmpty()) {
        try {
            const RfqOrder& order = m_service.requireOrder(m_activeProjectId);
            if (isPendingInquiry(order)) {
                // Delivery has its own established-project finder. A pending
                // inquiry must never be opened here, but it must not prevent
                // the user from entering the page to choose another project.
                m_activeProjectId.clear();
            }
        } catch (const CraftFlowException&) {
            // Missing selections are handled by the page's own empty-state view.
        }
    }
    m_pages->setCurrentIndex(pageIndex);
    m_pageTitle->setText(pageTitles.at(pageIndex));
    m_pageSubtitle->setText(subtitles.at(pageIndex));
    const bool showProjectContext = pageIndex == 0;
    if (m_projectContextLabel) m_projectContextLabel->setVisible(showProjectContext);
    if (m_projectCombo) m_projectCombo->setVisible(showProjectContext);
    if (m_projectSearchButton) m_projectSearchButton->setVisible(showProjectContext);
    if (m_refreshButton) m_refreshButton->setVisible(pageIndex == 0 || pageIndex == 4);
    refreshAll();
}

QWidget* MainWindow::buildDashboardPage() {
    auto* content = new QWidget;
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(18);

    layout->addWidget(makePageIntro(
        QStringLiteral("项目总览 · 先看进度，再处理风险和待办"),
        QStringLiteral("汇总项目阶段、临期任务、报价延期风险与供应商匹配。")));

    auto* simulationCard = makeCard();
    auto* simulationLayout = new QHBoxLayout(simulationCard);
    simulationLayout->setContentsMargins(18, 12, 16, 12);
    simulationLayout->setSpacing(18);
    auto* simulationText = new QLabel(QStringLiteral(
        "<b>月度模拟</b>　随机生成一个月的询盘、报价、交付与团队记录；再次模拟会替换上一批模拟项目。"));
    simulationText->setWordWrap(true);
    auto* simulationButton = makeButton(QStringLiteral("开始模拟一个月"),
                                        QStringLiteral("accent"));
    connect(simulationButton, &QPushButton::clicked, this,
            [this]() { runMonthlySimulation(); });
    simulationLayout->addWidget(simulationText, 1);
    simulationLayout->addWidget(simulationButton);
    layout->addWidget(simulationCard);

    auto* cards = new QHBoxLayout;
    cards->setSpacing(14);
    m_cardOrders = new StatCard(QStringLiteral("出口项目总数"));
    m_cardQuotes = new StatCard(QStringLiteral("正在进行"));
    m_cardRisk = new StatCard(QStringLiteral("已经完成"));
    m_cardMilestones = new StatCard(QStringLiteral("待完成任务"));
    cards->addWidget(m_cardOrders);
    cards->addWidget(m_cardQuotes);
    cards->addWidget(m_cardRisk);
    cards->addWidget(m_cardMilestones);
    layout->addLayout(cards);

    auto* middle = new QHBoxLayout;
    middle->setSpacing(16);
    auto* riskCard = makeCard();
    auto* riskLayout = new QVBoxLayout(riskCard);
    riskLayout->setContentsMargins(20, 17, 20, 18);
    auto* riskTitle = new QLabel(QStringLiteral("当前项目供应商报价延期风险"));
    riskTitle->setObjectName(QStringLiteral("sectionTitle"));
    riskLayout->addWidget(riskTitle);
    auto* riskHint = new QLabel(QStringLiteral("只表示报价是否可能晚于目标交付日，不含财务、版权和运输风险"));
    riskHint->setObjectName(QStringLiteral("muted"));
    riskHint->setWordWrap(true);
    riskLayout->addWidget(riskHint);
    m_riskChart = new RiskDonutWidget;
    riskLayout->addWidget(m_riskChart, 1);
    riskCard->setMinimumWidth(340);

    auto* barsCard = makeCard();
    auto* barsLayout = new QVBoxLayout(barsCard);
    barsLayout->setContentsMargins(20, 17, 20, 18);
    auto* barsTitle = new QLabel(QStringLiteral("供应商匹配度 Top 5"));
    barsTitle->setObjectName(QStringLiteral("sectionTitle"));
    barsLayout->addWidget(barsTitle);
    m_rankedBars = new RankedBarsWidget;
    barsLayout->addWidget(m_rankedBars, 1);

    middle->addWidget(riskCard, 2);
    middle->addWidget(barsCard, 3);
    middle->setStretch(0, 1);
    middle->setStretch(1, 2);
    layout->addLayout(middle, 2);

    auto* portfolioCard = makeCard();
    auto* portfolioLayout = new QVBoxLayout(portfolioCard);
    portfolioLayout->setContentsMargins(18, 14, 18, 16);
    auto* portfolioHeader = new QVBoxLayout;
    auto* portfolioTitle = new QLabel(QStringLiteral("项目组合排序与进度"));
    portfolioTitle->setObjectName(QStringLiteral("sectionTitle"));
    auto* portfolioHint = new QLabel(QStringLiteral("单击切换当前项目，双击打开交付详情；默认按进行阶段和目标日期排序"));
    portfolioHint->setObjectName(QStringLiteral("muted"));
    portfolioHint->setWordWrap(true);
    portfolioHeader->addWidget(portfolioTitle);
    portfolioHeader->addWidget(portfolioHint);
    portfolioLayout->addLayout(portfolioHeader);
    m_portfolioTable = makeTable({
        QStringLiteral("项目编号"), QStringLiteral("产品与项目"), QStringLiteral("采购方 / 国家"),
        QStringLiteral("当前阶段"), QStringLiteral("项目总负责人"), QStringLiteral("任务进度"),
        QStringLiteral("下一步负责人"), QStringLiteral("目标交期"), QStringLiteral("数据来源")
    });
    portfolioLayout->addWidget(m_portfolioTable);
    layout->addWidget(portfolioCard, 4);

    connect(m_portfolioTable, &QTableWidget::cellClicked, this, [this](int row, int) {
        const QTableWidgetItem* item = m_portfolioTable->item(row, 0);
        if (item) {
            const QString id = item->data(Qt::UserRole).toString();
            if (!id.isEmpty()) {
                m_activeProjectId = id;
                refreshAll();
            }
        }
    });
    connect(m_portfolioTable, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
        const QTableWidgetItem* item = m_portfolioTable->item(row, 0);
        if (item) {
            const QString id = item->data(Qt::UserRole).toString();
            try {
                const RfqOrder& order = m_service.requireOrder(id);
                if (isPendingInquiry(order)) {
                    showPendingInquiryBlocked(this, order, QStringLiteral("“交付与追踪”"));
                    return;
                }
            } catch (const CraftFlowException& error) {
                showError(QStringLiteral("打开交付与追踪"), error);
                return;
            }
            m_activeProjectId = id;
            refreshAll();
            navigate(4);
            m_navigationGroup->button(4)->setChecked(true);
        }
    });
    return content;
}

QWidget* MainWindow::buildOrdersPage() {
    auto* content = new QWidget;
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(16);

    layout->addWidget(makePageIntro(
        QStringLiteral("询盘收件箱与项目立项 · 先确认客户需求，再组织选品和执行"),
        QStringLiteral("询盘先进入待确认列表。查看需求并完成 AI 可接性分析后，由团队负责人确认立项。正式项目在交付与追踪中维护。")));

    auto* toolbarCard = makeCard();
    auto* toolbar = new QHBoxLayout(toolbarCard);
    toolbar->setContentsMargins(18, 14, 18, 14);
    m_orderSearch = new QLineEdit;
    m_orderSearch->setPlaceholderText(QStringLiteral("搜索项目、采购方、国家或品类…"));
    m_orderSearch->setMinimumWidth(320);
    auto* searchButton = makeButton(QStringLiteral("搜索"), QStringLiteral("primary"));
    m_orderStatusFilter = new QComboBox;
    m_orderStatusFilter->addItems({QStringLiteral("全部状态"), QStringLiteral("待确认询盘"),
                                   QStringLiteral("项目立项"),
                                   QStringLiteral("供应商开发"), QStringLiteral("询价中"),
                                   QStringLiteral("报价比较"), QStringLiteral("打样确认"),
                                   QStringLiteral("生产中"), QStringLiteral("质检中"),
                                   QStringLiteral("运输中"), QStringLiteral("已完成")});
    configureCombo(m_orderStatusFilter);
    toolbar->addWidget(m_orderSearch);
    toolbar->addWidget(searchButton);
    toolbar->addWidget(m_orderStatusFilter);
    toolbar->addStretch();
    layout->addWidget(toolbarCard);

    auto* splitter = new QSplitter(Qt::Vertical);
    splitter->setHandleWidth(12);
    auto* tableCard = makeCard();
    auto* tableLayout = new QVBoxLayout(tableCard);
    tableLayout->setContentsMargins(16, 16, 16, 16);
    m_orderTable = makeTable({QStringLiteral("订单编号"), QStringLiteral("项目名称"), QStringLiteral("采购方"),
                              QStringLiteral("目的国家"), QStringLiteral("品类"), QStringLiteral("数量"),
                              QStringLiteral("目标交期"), QStringLiteral("当前阶段"),
                              QStringLiteral("项目负责人"), QStringLiteral("任务进度"),
                              QStringLiteral("数据来源")});
    m_orderTable->setSortingEnabled(true);
    tableLayout->addWidget(m_orderTable);

    auto* detailCard = makeCard();
    detailCard->setMinimumHeight(390);
    detailCard->setMaximumHeight(640);
    auto* detailLayout = new QVBoxLayout(detailCard);
    detailLayout->setContentsMargins(16, 14, 16, 16);
    m_inquiryDetailTitle = new QLabel(QStringLiteral("询盘 / 项目详情"));
    m_inquiryDetailTitle->setObjectName(QStringLiteral("sectionTitle"));
    m_inquiryDetail = new QTextBrowser;
    m_inquiryDetail->setOpenExternalLinks(false);
    m_inquiryDetail->setHtml(QStringLiteral(
        "<p style='color:#7889a3'>点击左侧任意待确认询盘或项目，在这里查看完整信息。</p>"
        "<p style='color:#7889a3'>待确认询盘可以先交给 AI 分析是否值得接；确认立项后的项目请在“交付与追踪”中编辑和更新状态。</p>"));
    m_aiInquiryButton = makeButton(QStringLiteral("AI 分析是否可接"), QStringLiteral("accent"));
    m_inquiryOwnerLabel = new QLabel(QStringLiteral("立项负责人：待选择"));
    m_inquiryOwnerLabel->setStyleSheet(QStringLiteral("color:#334a66;font-weight:700;"));
    m_chooseInquiryOwnerButton = makeButton(QStringLiteral("选择立项负责人"));
    m_confirmInquiryButton = makeButton(QStringLiteral("确认询盘并立项"), QStringLiteral("primary"));
    m_openProjectButton = makeButton(QStringLiteral("打开交付与追踪"));
    m_aiInquiryButton->setEnabled(false);
    m_chooseInquiryOwnerButton->setEnabled(false);
    m_confirmInquiryButton->setEnabled(false);
    m_openProjectButton->setEnabled(false);
    detailLayout->addWidget(m_inquiryDetailTitle);
    detailLayout->addWidget(m_inquiryDetail, 1);
    auto* inquiryActions = new QHBoxLayout;
    inquiryActions->setSpacing(10);
    inquiryActions->addWidget(m_inquiryOwnerLabel, 1);
    inquiryActions->addWidget(m_chooseInquiryOwnerButton);
    inquiryActions->addWidget(m_aiInquiryButton);
    detailLayout->addLayout(inquiryActions);
    auto* projectActions = new QHBoxLayout;
    projectActions->setSpacing(10);
    projectActions->addWidget(m_confirmInquiryButton);
    projectActions->addWidget(m_openProjectButton);
    projectActions->addStretch();
    detailLayout->addLayout(projectActions);
    splitter->addWidget(tableCard);
    splitter->addWidget(detailCard);
    splitter->setSizes({420, 450});
    splitter->setStretchFactor(0, 4);
    splitter->setStretchFactor(1, 5);
    layout->addWidget(splitter, 1);

    connect(m_orderSearch, &QLineEdit::textChanged, this, [this]() { refreshOrders(); });
    connect(searchButton, &QPushButton::clicked, this, [this]() { refreshOrders(); });
    connect(m_orderStatusFilter, &QComboBox::currentTextChanged, this, [this]() { refreshOrders(); });
    connect(m_aiInquiryButton, &QPushButton::clicked, this,
            [this]() { analyzeSelectedInquiryWithAi(); });
    connect(m_chooseInquiryOwnerButton, &QPushButton::clicked, this,
            [this]() { chooseInquiryOwner(); });
    connect(m_confirmInquiryButton, &QPushButton::clicked, this,
            [this]() { confirmSelectedInquiry(); });
    connect(m_openProjectButton, &QPushButton::clicked, this,
            [this]() { openSelectedProjectDelivery(); });
    connect(m_orderTable, &QTableWidget::cellClicked, this, [this](int row, int) {
        const QTableWidgetItem* item = m_orderTable->item(row, 0);
        if (item) {
            const QString id = item->data(Qt::UserRole).toString();
            m_activeProjectId = id;
            refreshInquiryDetail(id);
        }
    });
    connect(m_orderTable, &QTableWidget::currentCellChanged, this,
            [this](int row, int, int, int) {
                if (row >= 0) {
                    const QTableWidgetItem* item = m_orderTable->item(row, 0);
                    if (item) refreshInquiryDetail(item->data(Qt::UserRole).toString());
                }
            });
    return content;
}

QWidget* MainWindow::buildSuppliersPage() {
    auto* content = new QWidget;
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(16);

    layout->addWidget(makePageIntro(
        QStringLiteral("供应商发现 · 为订单找到能做、做得稳、来得及的合作工厂"),
        QStringLiteral("选择已立项项目，查看匹配供应商与采购分析，再处理正式报价。无历史履约记录的供应商会明确标注。")));

    auto* toolbarCard = makeCard();
    auto* toolbar = new QHBoxLayout(toolbarCard);
    toolbar->setContentsMargins(18, 14, 18, 14);
    m_supplierSearch = new QLineEdit;
    m_supplierSearch->setPlaceholderText(QStringLiteral("搜索供应商、国家、能力或认证…"));
    m_supplierSearch->setMinimumWidth(320);
    auto* addButton = makeButton(QStringLiteral("＋ 新建供应商"), QStringLiteral("primary"));
    auto* detailButton = makeButton(QStringLiteral("查看详情"));
    auto* editButton = makeButton(QStringLiteral("编辑"));
    auto* deleteButton = makeButton(QStringLiteral("删除"), QStringLiteral("danger"));
    toolbar->addWidget(m_supplierSearch);
    toolbar->addStretch();
    toolbar->addWidget(addButton);
    toolbar->addWidget(detailButton);
    toolbar->addWidget(editButton);
    toolbar->addWidget(deleteButton);
    layout->addWidget(toolbarCard);

    auto* supplierCard = makeCard();
    auto* supplierLayout = new QVBoxLayout(supplierCard);
    supplierLayout->setContentsMargins(16, 16, 16, 16);
    auto* supplierTitle = new QLabel(QStringLiteral("供应商能力池"));
    supplierTitle->setObjectName(QStringLiteral("sectionTitle"));
    supplierLayout->addWidget(supplierTitle);
    m_supplierTable = makeTable({QStringLiteral("供应商"), QStringLiteral("国家"), QStringLiteral("能力"),
                                 QStringLiteral("起订量"), QStringLiteral("交期"),
                                 QStringLiteral("历史准时交付率"), QStringLiteral("响应"),
                                 QStringLiteral("资料状态")});
    supplierLayout->addWidget(m_supplierTable);

    auto* recCard = makeCard();
    auto* recLayout = new QVBoxLayout(recCard);
    recLayout->setContentsMargins(16, 16, 16, 16);
    auto* recHeader = new QHBoxLayout;
    auto* recTitle = new QLabel(QStringLiteral("订单智能匹配"));
    recTitle->setObjectName(QStringLiteral("sectionTitle"));
    m_supplierOrderCombo = new QComboBox;
    configureCombo(m_supplierOrderCombo);
    m_supplierOrderCombo->setMinimumWidth(390);
    m_supplierOrderCombo->setEditable(true);
    m_supplierOrderCombo->setLineEdit(new ProjectSearchEdit(m_supplierOrderCombo));
    m_supplierOrderCombo->view()->setMinimumWidth(530);
    m_supplierOrderCombo->setInsertPolicy(QComboBox::NoInsert);
    m_supplierOrderCombo->lineEdit()->setPlaceholderText(QStringLiteral("输入项目编号、产品、客户或负责人搜索"));
    auto* supplierProjectCompleter = new QCompleter(m_supplierOrderCombo->model(), m_supplierOrderCombo);
    supplierProjectCompleter->setCaseSensitivity(Qt::CaseInsensitive);
    supplierProjectCompleter->setFilterMode(Qt::MatchContains);
    supplierProjectCompleter->setCompletionMode(QCompleter::PopupCompletion);
    m_supplierOrderCombo->setCompleter(supplierProjectCompleter);
    configureProjectPicker(m_supplierOrderCombo);
    auto* supplierProjectSearch = makeButton(QStringLiteral("搜索"), QStringLiteral("primary"));
    recHeader->addWidget(recTitle);
    recHeader->addStretch();
    recHeader->addWidget(m_supplierOrderCombo);
    recHeader->addWidget(supplierProjectSearch);
    recLayout->addLayout(recHeader);
    auto* recHint = new QLabel(QStringLiteral("评分综合定制能力、起订量、历史准时率、交期、响应速度与资质核验。"));
    recHint->setObjectName(QStringLiteral("muted"));
    recHint->setWordWrap(true);
    recLayout->addWidget(recHint);
    m_procurementAnalysis = new QLabel(QStringLiteral("选择已立项项目后显示预计采购成本与毛利分析。"));
    m_procurementAnalysis->setWordWrap(true);
    m_procurementAnalysis->setStyleSheet(QStringLiteral(
        "background:#f3f7fd;border:1px solid #dbe6f5;border-radius:12px;padding:13px 15px;color:#35506f;"));
    m_procurementAnalysis->setMinimumHeight(190);
    recLayout->addWidget(m_procurementAnalysis);
    m_recommendationTable = makeTable({QStringLiteral("排名"), QStringLiteral("推荐供应商"),
                                       QStringLiteral("匹配分"), QStringLiteral("判断依据")});
    m_recommendationTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    recLayout->addWidget(m_recommendationTable);
    m_supplierTable->setMinimumHeight(250);
    m_recommendationTable->setMinimumHeight(250);
    QWidget* quotePanel = buildQuotesPage();
    quotePanel->layout()->setContentsMargins(0, 0, 0, 0);
    quotePanel->setMinimumHeight(640);
    m_quoteOrderCombo->setVisible(false);
    m_quoteProjectLabel->setVisible(false);
    layout->addWidget(supplierCard);
    layout->addWidget(recCard);
    layout->addWidget(quotePanel);

    connect(m_supplierSearch, &QLineEdit::textChanged, this, [this]() { refreshSuppliers(); });
    connect(m_supplierOrderCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) {
                m_activeProjectId = selectedSupplierOrderId();
                if (m_quoteOrderCombo) {
                    const QSignalBlocker blocker(m_quoteOrderCombo);
                    const int index = m_quoteOrderCombo->findData(m_activeProjectId);
                    if (index >= 0) m_quoteOrderCombo->setCurrentIndex(index);
                }
                m_selectedCandidateSupplierId.clear();
                refreshRecommendations();
                refreshQuotes();
                refreshCandidateAnalysis();
            });
    connect(supplierProjectSearch, &QPushButton::clicked, this, [this]() {
        searchProjects(m_supplierOrderCombo);
    });
    connect(addButton, &QPushButton::clicked, this, [this]() { createSupplier(); });
    connect(detailButton, &QPushButton::clicked, this, [this]() { showSelectedSupplierDetails(); });
    connect(editButton, &QPushButton::clicked, this, [this]() { editSelectedSupplier(); });
    connect(deleteButton, &QPushButton::clicked, this, [this]() { deleteSelectedSupplier(); });
    connect(m_supplierTable, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { showSelectedSupplierDetails(); });
    connect(m_recommendationTable, &QTableWidget::cellClicked, this, [this](int row, int) {
        const QTableWidgetItem* item = m_recommendationTable->item(row, 1);
        if (!item) return;
        const QString supplierId = item->data(Qt::UserRole).toString();
        m_selectedCandidateSupplierId = supplierId;
        refreshCandidateAnalysis();
        for (int quoteRow = 0; quoteRow < m_quoteRows.size(); ++quoteRow) {
            if (m_quoteRows.at(quoteRow).quote.supplierId == supplierId) {
                m_quoteTable->setCurrentCell(quoteRow, 0);
                m_quoteTable->scrollToItem(m_quoteTable->item(quoteRow, 0));
                return;
            }
        }
        m_quoteExplanation->setText(QStringLiteral(
            "<b>%1 尚无正式报价</b><br><br>该供应商只是匹配候选。请点击下方“＋ 报价”录入其实际单价、交期和贸易术语，"
            "然后由流程负责人选择采用或不采用。").arg(item->text().toHtmlEscaped()));
    });
    content->setMinimumHeight(1540);
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(content);
    return scroll;
}

QWidget* MainWindow::buildQuotesPage() {
    auto* content = new QWidget;
    content->setObjectName(QStringLiteral("pageCanvas"));
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(14);

    layout->addWidget(makePageIntro(
        QStringLiteral("采购报价与成本 · 选择候选供应商后比较正式报价并决定是否采用"),
        QStringLiteral("候选供应商提交正式报价后，系统汇总成本与延期风险。由流程负责人确认是否采用，交付任务在交付与追踪中管理。")));

    auto* candidateCard = makeCard();
    auto* candidateLayout = new QVBoxLayout(candidateCard);
    candidateLayout->setContentsMargins(16, 12, 16, 14);
    auto* candidateTitle = new QLabel(QStringLiteral("所选推荐供应商分析与询价决策"));
    candidateTitle->setObjectName(QStringLiteral("sectionTitle"));
    m_candidateAnalysis = new QTextBrowser;
    m_candidateAnalysis->setMinimumHeight(110);
    m_candidateAnalysis->setMaximumHeight(190);
    m_candidateAnalysis->setHtml(QStringLiteral(
        "<p style='color:#7889a3'>点击上方“订单智能匹配”中的供应商，这里显示该供应商的匹配分析，并由流程负责人决定是否向其索取正式报价。</p>"));
    auto* decisionRow = new QHBoxLayout;
    auto* ownerLabel = new QLabel(QStringLiteral("流程负责人"));
    ownerLabel->setObjectName(QStringLiteral("muted"));
    m_candidateOwnerCombo = new QComboBox;
    for (const TeamMember& member : m_service.teamMembers()) {
        if (member.active) {
            m_candidateOwnerCombo->addItem(member.name + QStringLiteral(" · ") + member.role, member.name);
        }
    }
    m_requireQuoteButton = makeButton(QStringLiteral("需要报价并录入"), QStringLiteral("primary"));
    m_noQuoteButton = makeButton(QStringLiteral("不报价"));
    m_requireQuoteButton->setEnabled(false);
    m_noQuoteButton->setEnabled(false);
    decisionRow->addWidget(ownerLabel);
    decisionRow->addWidget(m_candidateOwnerCombo);
    decisionRow->addStretch();
    decisionRow->addWidget(m_requireQuoteButton);
    decisionRow->addWidget(m_noQuoteButton);
    candidateLayout->addWidget(candidateTitle);
    candidateLayout->addWidget(m_candidateAnalysis);
    candidateLayout->addLayout(decisionRow);
    layout->addWidget(candidateCard);

    auto* controlCard = makeCard();
    auto* controls = new QVBoxLayout(controlCard);
    controls->setContentsMargins(18, 13, 18, 13);
    controls->setSpacing(9);
    m_quoteProjectLabel = new QLabel(QStringLiteral("当前项目"));
    m_quoteProjectLabel->setObjectName(QStringLiteral("muted"));
    m_quoteOrderCombo = new QComboBox;
    configureCombo(m_quoteOrderCombo);
    m_quoteOrderCombo->setMinimumWidth(220);
    auto* modelLabel = new QLabel(QStringLiteral("延期风险判断方式"));
    modelLabel->setObjectName(QStringLiteral("muted"));
    m_predictorCombo = new QComboBox;
    m_predictorCombo->addItems({QStringLiteral("规则解释（直接可用）"), QStringLiteral("统计预测（菜单中完成模型评测后可用）")});
    configureCombo(m_predictorCombo);
    auto* analyzeButton = makeButton(QStringLiteral("重新评估"), QStringLiteral("primary"));
    auto* addButton = makeButton(QStringLiteral("＋ 报价"));
    auto* editButton = makeButton(QStringLiteral("编辑"));
    auto* deleteButton = makeButton(QStringLiteral("删除"), QStringLiteral("danger"));
    auto* awardButton = makeButton(QStringLiteral("采用该报价"), QStringLiteral("accent"));
    auto* rejectButton = makeButton(QStringLiteral("不采用该报价"));
    auto* analysisControls = new QHBoxLayout;
    analysisControls->addWidget(m_quoteProjectLabel);
    analysisControls->addWidget(m_quoteOrderCombo, 1);
    analysisControls->addWidget(modelLabel);
    analysisControls->addWidget(m_predictorCombo, 1);
    analysisControls->addWidget(analyzeButton);
    auto* decisionControls = new QHBoxLayout;
    decisionControls->addWidget(addButton);
    decisionControls->addWidget(editButton);
    decisionControls->addWidget(deleteButton);
    decisionControls->addStretch();
    decisionControls->addWidget(awardButton);
    decisionControls->addWidget(rejectButton);
    controls->addLayout(analysisControls);
    controls->addLayout(decisionControls);
    layout->addWidget(controlCard);

    auto* quoteCard = makeCard();
    auto* quoteLayout = new QVBoxLayout(quoteCard);
    quoteLayout->setContentsMargins(16, 15, 16, 16);
    auto* quoteHeader = new QVBoxLayout;
    auto* quoteTitle = new QLabel(QStringLiteral("当前项目供应商报价比较"));
    quoteTitle->setObjectName(QStringLiteral("sectionTitle"));
    auto* quoteHint = new QLabel(QStringLiteral("延期风险看交期缺口、工艺难度、历史准时交付率和数量/起订量；推荐分 = 能力 42% + 风险 28% + 成本 16% + 交期 14%"));
    quoteHint->setObjectName(QStringLiteral("muted"));
    quoteHint->setWordWrap(true);
    quoteHeader->addWidget(quoteTitle);
    quoteHeader->addWidget(quoteHint);
    quoteLayout->addLayout(quoteHeader);
    m_quoteTable = makeTable({QStringLiteral("供应商"), QStringLiteral("报价"), QStringLiteral("单价"),
                              QStringLiteral("总成本（折算USD）"), QStringLiteral("交期"),
                              QStringLiteral("延期概率"), QStringLiteral("风险等级"),
                              QStringLiteral("推荐分"), QStringLiteral("状态"), QStringLiteral("数据来源"),
                              QStringLiteral("流程负责人")});
    quoteLayout->addWidget(m_quoteTable);
    layout->addWidget(quoteCard, 3);

    auto* explanationCard = makeCard();
    auto* explanationLayout = new QVBoxLayout(explanationCard);
    explanationLayout->setContentsMargins(18, 15, 18, 17);
    auto* explanationTitle = new QLabel(QStringLiteral("模型解释与协同建议"));
    explanationTitle->setObjectName(QStringLiteral("sectionTitle"));
    m_quoteExplanation = new QLabel(QStringLiteral("选择一条报价查看风险概率、判断依据和下一步建议。"));
    m_quoteExplanation->setWordWrap(true);
    m_quoteExplanation->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_quoteExplanation->setTextFormat(Qt::RichText);
    explanationLayout->addWidget(explanationTitle);
    explanationLayout->addWidget(m_quoteExplanation, 1);

    layout->addWidget(explanationCard, 2);

    connect(m_quoteOrderCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { refreshQuotes(); });
    connect(m_predictorCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { refreshQuotes(); });
    connect(analyzeButton, &QPushButton::clicked, this, [this]() { refreshQuotes(); });
    connect(addButton, &QPushButton::clicked, this, [this]() { createQuote(); });
    connect(editButton, &QPushButton::clicked, this, [this]() { editSelectedQuote(); });
    connect(deleteButton, &QPushButton::clicked, this, [this]() { deleteSelectedQuote(); });
    connect(awardButton, &QPushButton::clicked, this, [this]() { markSelectedQuoteWon(); });
    connect(rejectButton, &QPushButton::clicked, this, [this]() { rejectSelectedQuote(); });
    connect(m_requireQuoteButton, &QPushButton::clicked, this,
            [this]() { decideCandidateQuote(true); });
    connect(m_noQuoteButton, &QPushButton::clicked, this,
            [this]() { decideCandidateQuote(false); });
    connect(m_quoteTable, &QTableWidget::currentCellChanged, this,
            [this](int currentRow, int, int, int) {
                if (currentRow < 0 || currentRow >= m_quoteRows.size()) {
                    m_quoteExplanation->setText(QStringLiteral("选择一条报价查看风险概率、判断依据和下一步建议。"));
                    return;
                }
                const QuoteAnalysis& item = m_quoteRows.at(currentRow);
                QString reasons;
                for (const QString& reason : item.risk.reasons) {
                    reasons += QStringLiteral("• %1<br>").arg(reason.toHtmlEscaped());
                }
                m_quoteExplanation->setText(QStringLiteral(
                    "<div style='line-height:150%'>"
                    "<b>%1</b> · %2<br>"
                    "<span style='color:#7b8ca5'>预测延期概率</span> "
                    "<b style='color:%3'>%4%</b><br><br>"
                    "%5<br><span style='color:#52637d'>%6</span><br><br>"
                    "<b>建议：</b>%7</div>")
                    .arg(item.supplierName.toHtmlEscaped(), riskLevelText(item.risk.level))
                    .arg(severityTone(item.risk.level) == QStringLiteral("red") ? QStringLiteral("#c94141")
                         : severityTone(item.risk.level) == QStringLiteral("orange") ? QStringLiteral("#c75b27")
                         : QStringLiteral("#16866f"))
                    .arg(item.risk.probability * 100.0, 0, 'f', 1)
                    .arg(reasons, item.risk.summary.toHtmlEscaped(),
                         item.risk.level == RiskLevel::High
                             ? QStringLiteral("先发起交期重议，并保留备选供应商报价。")
                             : item.risk.level == RiskLevel::Medium
                                 ? QStringLiteral("在授单前确认关键材料的排产日期。")
                                 : QStringLiteral("可优先进入商务确认，仍应保留里程碑检查。")));
            });
    return content;
}

QWidget* MainWindow::buildDeliveryPage() {
    auto* content = new QWidget;
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 22, 28, 28);
    layout->setSpacing(14);
    layout->addWidget(makePageIntro(
        QStringLiteral("交付与追踪 · 查找项目，查看进度、负责人和完成情况"),
        QStringLiteral("从下方列表搜索或点击任意已立项项目，再更新负责人、日期、状态和完成记录。")));

    auto* finderCard = makeCard();
    auto* finderLayout = new QVBoxLayout(finderCard);
    finderLayout->setContentsMargins(16, 14, 16, 14);
    finderLayout->setSpacing(10);
    auto* finderHeader = new QHBoxLayout;
    auto* finderTitle = new QLabel(QStringLiteral("查找已立项项目"));
    finderTitle->setObjectName(QStringLiteral("sectionTitle"));
    auto* finderNote = new QLabel(QStringLiteral("只显示已完成立项的项目，待确认询盘不会进入交付流程。"));
    finderNote->setObjectName(QStringLiteral("muted"));
    finderNote->setWordWrap(true);
    finderHeader->addWidget(finderTitle);
    finderHeader->addSpacing(12);
    finderHeader->addWidget(finderNote, 1);
    finderLayout->addLayout(finderHeader);

    auto* finderSearchRow = new QHBoxLayout;
    finderSearchRow->setSpacing(10);
    m_deliverySearch = new QLineEdit;
    m_deliverySearch->setPlaceholderText(QStringLiteral("输入项目编号、产品、采购方、国家、状态或负责人"));
    m_deliverySearch->setClearButtonEnabled(true);
    auto* deliverySearchButton = makeButton(QStringLiteral("搜索项目"), QStringLiteral("primary"));
    finderSearchRow->addWidget(m_deliverySearch, 1);
    finderSearchRow->addWidget(deliverySearchButton);
    finderLayout->addLayout(finderSearchRow);

    m_deliveryProjectTable = makeTable({
        QStringLiteral("项目"), QStringLiteral("采购方 / 国家"),
        QStringLiteral("当前阶段"), QStringLiteral("项目总负责人")
    });
    m_deliveryProjectTable->setMinimumHeight(156);
    m_deliveryProjectTable->setMaximumHeight(190);
    finderLayout->addWidget(m_deliveryProjectTable);
    m_deliveryProjectHint = new QLabel;
    m_deliveryProjectHint->setObjectName(QStringLiteral("muted"));
    finderLayout->addWidget(m_deliveryProjectHint);
    layout->addWidget(finderCard);

    connect(m_deliverySearch, &QLineEdit::textChanged,
            this, [this]() { refreshDeliveryProjects(); });
    connect(deliverySearchButton, &QPushButton::clicked, this, [this]() {
        refreshDeliveryProjects();
        if (m_deliveryProjectTable->rowCount() > 0) {
            const auto* item = m_deliveryProjectTable->item(0, 0);
            if (item) selectDeliveryProject(item->data(Qt::UserRole).toString());
        }
    });
    connect(m_deliverySearch, &QLineEdit::returnPressed, deliverySearchButton, &QPushButton::click);
    connect(m_deliveryProjectTable, &QTableWidget::cellClicked, this, [this](int row, int) {
        const auto* item = m_deliveryProjectTable->item(row, 0);
        if (item && !item->data(Qt::UserRole).toString().isEmpty()) {
            selectDeliveryProject(item->data(Qt::UserRole).toString());
        }
    });
    connect(m_deliveryProjectTable, &QTableWidget::cellActivated, this, [this](int row, int) {
        const auto* item = m_deliveryProjectTable->item(row, 0);
        if (item && !item->data(Qt::UserRole).toString().isEmpty()) {
            selectDeliveryProject(item->data(Qt::UserRole).toString());
        }
    });

    auto* summaryCard = makeCard();
    auto* summaryLayout = new QVBoxLayout(summaryCard);
    summaryLayout->setContentsMargins(18, 16, 18, 16);
    summaryLayout->setSpacing(12);
    m_deliverySummary = new QTextBrowser;
    m_deliverySummary->setOpenExternalLinks(false);
    m_deliverySummary->setMinimumHeight(285);
    m_deliverySummary->setMaximumHeight(370);
    m_deliverySummary->setHtml(QStringLiteral("<p>请选择当前项目。</p>"));
    m_deliveryEditProjectButton = makeButton(QStringLiteral("编辑项目信息"));
    m_deliveryCompleteProjectButton = makeButton(QStringLiteral("确认项目完成"), QStringLiteral("accent"));
    auto* summaryActions = new QHBoxLayout;
    auto* summaryTitle = new QLabel(QStringLiteral("项目详情"));
    summaryTitle->setObjectName(QStringLiteral("sectionTitle"));
    summaryActions->addWidget(summaryTitle);
    summaryActions->addStretch();
    summaryActions->addWidget(m_deliveryEditProjectButton);
    summaryActions->addWidget(m_deliveryCompleteProjectButton);
    summaryLayout->addLayout(summaryActions);
    summaryLayout->addWidget(m_deliverySummary, 1);
    layout->addWidget(summaryCard);
    auto* panel = makeCard();
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(16, 14, 16, 16);
    panelLayout->setSpacing(12);
    auto* header = new QHBoxLayout;
    auto* title = new QLabel(QStringLiteral("项目任务与交付节点"));
    title->setObjectName(QStringLiteral("sectionTitle"));
    auto* add = makeButton(QStringLiteral("＋ 新建任务"), QStringLiteral("primary"));
    auto* edit = makeButton(QStringLiteral("编辑"));
    auto* complete = makeButton(QStringLiteral("标记完成"), QStringLiteral("accent"));
    auto* incomplete = makeButton(QStringLiteral("标记未完成"));
    auto* moveUp = makeButton(QStringLiteral("上移"));
    auto* moveDown = makeButton(QStringLiteral("下移"));
    auto* remove = makeButton(QStringLiteral("删除"), QStringLiteral("danger"));
    header->addWidget(title);
    header->addStretch();
    header->addWidget(add);
    panelLayout->addLayout(header);
    auto* taskActions = new QHBoxLayout;
    taskActions->setSpacing(8);
    taskActions->addWidget(edit);
    taskActions->addWidget(complete);
    taskActions->addWidget(incomplete);
    taskActions->addWidget(moveUp);
    taskActions->addWidget(moveDown);
    taskActions->addWidget(remove);
    taskActions->addStretch();
    panelLayout->addLayout(taskActions);
    m_deliveryTable = makeTable({
        QStringLiteral("任务 / 阶段"), QStringLiteral("计划日期"), QStringLiteral("状态"),
        QStringLiteral("内部负责人"), QStringLiteral("外部协作方"), QStringLiteral("任务来源")
    });
    m_deliveryTable->setMinimumHeight(265);
    panelLayout->addWidget(m_deliveryTable);
    layout->addWidget(panel, 1);
    connect(add, &QPushButton::clicked, this, [this]() { createDeliveryTask(); });
    connect(edit, &QPushButton::clicked, this, [this]() { editSelectedDeliveryTask(); });
    connect(complete, &QPushButton::clicked, this, [this]() { completeSelectedDeliveryTask(); });
    connect(incomplete, &QPushButton::clicked, this,
            [this]() { markSelectedDeliveryTaskIncomplete(); });
    connect(moveUp, &QPushButton::clicked, this, [this]() { moveSelectedDeliveryTask(-1); });
    connect(moveDown, &QPushButton::clicked, this, [this]() { moveSelectedDeliveryTask(1); });
    connect(remove, &QPushButton::clicked, this, [this]() { deleteSelectedDeliveryTask(); });
    connect(m_deliveryTable, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { editSelectedDeliveryTask(); });
    connect(m_deliveryEditProjectButton, &QPushButton::clicked, this,
            [this]() { editActiveProjectFromDelivery(); });
    connect(m_deliveryCompleteProjectButton, &QPushButton::clicked, this,
            [this]() { completeActiveProject(); });
    return content;
}

QWidget* MainWindow::buildEvaluationPage() {
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->viewport()->setObjectName(QStringLiteral("evalViewport"));
    auto* content = new QWidget;
    content->setObjectName(QStringLiteral("pageCanvas"));
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(17);

    auto* introCard = makeCard();
    auto* introLayout = new QVBoxLayout(introCard);
    introLayout->setContentsMargins(22, 18, 22, 18);
    auto* introTitle = new QLabel(QStringLiteral("规则说明与模型评测"));
    introTitle->setObjectName(QStringLiteral("sectionTitle"));
    auto* introBody = new QLabel(QStringLiteral(
        "在这里查看业务判断依据，并用已标注的历史数据检查延期风险模型。评测完成后，报价页才会启用统计预测。"));
    introBody->setWordWrap(true);
    introBody->setObjectName(QStringLiteral("muted"));
    introLayout->addWidget(introTitle);
    introLayout->addWidget(introBody);
    auto* actionRow = new QHBoxLayout;
    auto* builtInButton = makeButton(QStringLiteral("用示例数据测试"), QStringLiteral("primary"));
    auto* importButton = makeButton(QStringLiteral("导入外部测试数据"));
    actionRow->addWidget(builtInButton);
    actionRow->addWidget(importButton);
    actionRow->addStretch();
    introLayout->addLayout(actionRow);
    layout->addWidget(introCard);

    auto* metricsRow = new QHBoxLayout;
    metricsRow->setSpacing(14);
    m_evalAccuracy = new StatCard(QStringLiteral("准确率"));
    m_evalPrecision = new StatCard(QStringLiteral("精确率"));
    m_evalRecall = new StatCard(QStringLiteral("召回率"));
    m_evalF1 = new StatCard(QStringLiteral("F1 分数"));
    metricsRow->addWidget(m_evalAccuracy);
    metricsRow->addWidget(m_evalPrecision);
    metricsRow->addWidget(m_evalRecall);
    metricsRow->addWidget(m_evalF1);
    layout->addLayout(metricsRow);

    auto* infoCard = makeCard();
    auto* infoLayout = new QVBoxLayout(infoCard);
    infoLayout->setContentsMargins(20, 15, 20, 16);
    auto* infoTitle = new QLabel(QStringLiteral("数据与模型状态"));
    infoTitle->setObjectName(QStringLiteral("sectionTitle"));
    m_evalDatasetInfo = new QLabel(QStringLiteral("尚未运行评测。点击“使用内置数据评测”后，模型会被训练并立即可用于报价风险分析。"));
    m_evalDatasetInfo->setWordWrap(true);
    m_evalDatasetInfo->setObjectName(QStringLiteral("muted"));
    infoLayout->addWidget(infoTitle);
    infoLayout->addWidget(m_evalDatasetInfo);
    layout->addWidget(infoCard);

    auto* tables = new QHBoxLayout;
    tables->setSpacing(16);
    auto* modelCard = makeCard();
    auto* modelLayout = new QVBoxLayout(modelCard);
    modelLayout->setContentsMargins(16, 15, 16, 16);
    auto* modelTitle = new QLabel(QStringLiteral("基线模型对比"));
    modelTitle->setObjectName(QStringLiteral("sectionTitle"));
    modelLayout->addWidget(modelTitle);
    m_evalModelTable = makeTable({QStringLiteral("模型"), QStringLiteral("准确率"), QStringLiteral("精确率"),
                                  QStringLiteral("召回率"), QStringLiteral("F1")});
    m_evalModelTable->setMinimumHeight(160);
    modelLayout->addWidget(m_evalModelTable);

    auto* confusionCard = makeCard();
    auto* confusionLayout = new QVBoxLayout(confusionCard);
    confusionLayout->setContentsMargins(16, 15, 16, 16);
    auto* confusionTitle = new QLabel(QStringLiteral("朴素贝叶斯混淆矩阵"));
    confusionTitle->setObjectName(QStringLiteral("sectionTitle"));
    confusionLayout->addWidget(confusionTitle);
    m_confusionTable = makeTable({QStringLiteral("实际情况"), QStringLiteral("预测准时"),
                                  QStringLiteral("预测延期")});
    m_confusionTable->setMinimumHeight(160);
    confusionLayout->addWidget(m_confusionTable);
    tables->addWidget(modelCard);
    tables->addWidget(confusionCard);
    layout->addLayout(tables);

    auto* methodCard = makeCard();
    auto* methodLayout = new QVBoxLayout(methodCard);
    methodLayout->setContentsMargins(20, 18, 20, 20);
    methodLayout->setSpacing(14);
    auto* methodTitle = new QLabel(QStringLiteral("业务规则与数据边界"));
    methodTitle->setObjectName(QStringLiteral("sectionTitle"));
    methodLayout->addWidget(methodTitle);
    auto* ruleGrid = new QGridLayout;
    ruleGrid->setHorizontalSpacing(14);
    ruleGrid->setVerticalSpacing(14);
    const auto addRuleCard = [ruleGrid](int row, int column, int columnSpan,
                                               const QString& title, const QString& body) {
        auto* card = makeCard();
        auto* cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(16, 14, 16, 16);
        cardLayout->setSpacing(7);
        auto* heading = new QLabel(title);
        heading->setObjectName(QStringLiteral("sectionTitle"));
        heading->setStyleSheet(QStringLiteral("font-size:14px;"));
        auto* description = new QLabel(body);
        description->setObjectName(QStringLiteral("muted"));
        description->setWordWrap(true);
        cardLayout->addWidget(heading);
        cardLayout->addWidget(description);
        ruleGrid->addWidget(card, row, column, 1, columnSpan);
    };
    addRuleCard(0, 0, 1, QStringLiteral("数据从哪里来"),
        QStringLiteral("默认项目、询盘、供应商、报价和团队数据是课程模拟数据，位于 data/seed。用户新增与修改保存在 data/runtime。真实数据可通过授权导出 CSV 或获准 API 导入，并保留来源标签。"));
    addRuleCard(0, 1, 1, QStringLiteral("供应商匹配分"),
        QStringLiteral("能力 32 分、起订量 20 分、历史准时率 25 分、交期 13 分、响应速度 5 分、资料核验 5 分。没有履约历史时使用中性估值并标明暂无记录。"));
    addRuleCard(1, 0, 1, QStringLiteral("报价与延期风险"),
        QStringLiteral("报价推荐权重为匹配分 42%、延期风险 28%、成本 16%、交期 14%。延期判断参考交期余量、工艺难度、历史准时率和订单量相对起订量。它不判断关税、版权或实际物流异常。"));
    addRuleCard(1, 1, 1, QStringLiteral("离线专家依据"),
        QStringLiteral("财务看预算与报价成本，采购看匹配度和履约，选品看品类、数量与复杂度，合规按产品类型列出检查项，协调员整理任务与风险。专家依据项目数据和内置规则运行，不是在线大模型。"));
    addRuleCard(2, 0, 2, QStringLiteral("人工确认与评测范围"),
        QStringLiteral("供应商推荐不等于自动采购。是否询价、是否采用以及项目负责人都由团队成员确认。模型评测采用 80% 训练、20% 测试和固定随机种子，指标只反映随附的模拟数据，不代表真实行业准确率。API 只连接用户有权访问的服务，授权码不保存。"));
    methodLayout->addLayout(ruleGrid);
    layout->addWidget(methodCard);
    layout->addStretch();
    scroll->setWidget(content);

    connect(builtInButton, &QPushButton::clicked, this, [this]() { runBuiltInEvaluation(); });
    connect(importButton, &QPushButton::clicked, this, [this]() { importEvaluationData(); });
    return scroll;
}

QWidget* MainWindow::buildUiSettingsPage() {
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->viewport()->setObjectName(QStringLiteral("evalViewport"));
    auto* content = new QWidget;
    content->setObjectName(QStringLiteral("pageCanvas"));
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 22, 28, 28);
    layout->setSpacing(16);
    layout->addWidget(makePageIntro(
        QStringLiteral("菜单 · 界面与体验设置"),
        QStringLiteral("调整文字、卡片通透度和操作音效。偏好会保存在当前电脑。规则说明和模型评测位于上方第二个分页。")));

    auto* fontCard = makeCard();
    auto* fontLayout = new QVBoxLayout(fontCard);
    fontLayout->setContentsMargins(22, 17, 22, 20);
    auto* fontTitle = new QLabel(QStringLiteral("字体大小"));
    fontTitle->setObjectName(QStringLiteral("sectionTitle"));
    auto* fontRow = new QHBoxLayout;
    auto* fontSlider = new QSlider(Qt::Horizontal);
    fontSlider->setRange(11, 18);
    fontSlider->setValue(m_uiFontSize);
    fontSlider->setTickPosition(QSlider::TicksBelow);
    fontSlider->setTickInterval(1);
    auto* fontValue = new QLabel(QStringLiteral("%1 px").arg(m_uiFontSize));
    fontValue->setMinimumWidth(55);
    fontValue->setAlignment(Qt::AlignCenter);
    fontValue->setStyleSheet(QStringLiteral(
        "background:#eaf1ff;color:#2458b8;border-radius:8px;padding:5px 8px;font-weight:700;"));
    fontRow->addWidget(fontSlider, 1);
    fontRow->addWidget(fontValue);
    auto* fontPreview = new QLabel(QStringLiteral(
        "预览：应援棒项目 · 客户询盘 · 供应商匹配 · 报价与交付，每一处信息都应该清晰易读。"));
    fontPreview->setWordWrap(true);
    fontPreview->setStyleSheet(QStringLiteral(
        "background:rgba(240,245,252,0.85);border:1px solid #dce6f1;border-radius:10px;padding:10px;"));
    fontLayout->addWidget(fontTitle);
    fontLayout->addLayout(fontRow);
    fontLayout->addWidget(fontPreview);
    layout->addWidget(fontCard);

    auto* glassCard = makeCard();
    auto* glassLayout = new QVBoxLayout(glassCard);
    glassLayout->setContentsMargins(22, 17, 22, 20);
    auto* glassTitle = new QLabel(QStringLiteral("半透明磨砂强度"));
    glassTitle->setObjectName(QStringLiteral("sectionTitle"));
    auto* glassRow = new QHBoxLayout;
    auto* glassSlider = new QSlider(Qt::Horizontal);
    glassSlider->setRange(65, 98);
    glassSlider->setValue(m_glassOpacity);
    glassSlider->setTickInterval(1);
    auto* glassValue = new QLabel(QStringLiteral("%1%").arg(m_glassOpacity));
    glassValue->setMinimumWidth(55);
    glassValue->setAlignment(Qt::AlignCenter);
    glassValue->setStyleSheet(QStringLiteral(
        "background:#eaf1ff;color:#2458b8;border-radius:8px;padding:5px 8px;font-weight:700;"));
    glassRow->addWidget(glassSlider, 1);
    glassRow->addWidget(glassValue);
    auto* glassScale = new QHBoxLayout;
    auto* moreTransparent = new QLabel(QStringLiteral("更通透"));
    moreTransparent->setObjectName(QStringLiteral("muted"));
    auto* moreOpaque = new QLabel(QStringLiteral("更实、更清晰"));
    moreOpaque->setObjectName(QStringLiteral("muted"));
    glassScale->addWidget(moreTransparent);
    glassScale->addStretch();
    glassScale->addWidget(moreOpaque);
    auto* glassHint = new QLabel(QStringLiteral(
        "数值越低卡片越通透；建议保持在 80%–90%，兼顾磨砂感与文字可读性。"));
    glassHint->setObjectName(QStringLiteral("muted"));
    glassHint->setWordWrap(true);
    glassLayout->addWidget(glassTitle);
    glassLayout->addLayout(glassRow);
    glassLayout->addLayout(glassScale);
    glassLayout->addWidget(glassHint);
    layout->addWidget(glassCard);

    auto* soundCard = makeCard();
    auto* soundLayout = new QHBoxLayout(soundCard);
    soundLayout->setContentsMargins(22, 17, 22, 20);
    auto* soundText = new QVBoxLayout;
    auto* soundTitle = new QLabel(QStringLiteral("点击音效"));
    soundTitle->setObjectName(QStringLiteral("sectionTitle"));
    auto* soundHint = new QLabel(QStringLiteral(
        "轻柔的界面按键声。可随时关闭，设置会自动保存。"));
    soundHint->setObjectName(QStringLiteral("muted"));
    soundText->addWidget(soundTitle);
    soundText->addWidget(soundHint);
    auto* soundCheck = new QCheckBox(QStringLiteral("启用点击音效"));
    soundCheck->setChecked(m_soundPlayer->isEnabled());
    soundLayout->addLayout(soundText, 1);
    soundLayout->addWidget(soundCheck);
    layout->addWidget(soundCard);
    layout->addStretch();

    connect(fontSlider, &QSlider::valueChanged, this, [this, fontValue](int value) {
        fontValue->setText(QStringLiteral("%1 px").arg(value));
        setUiFontSize(value);
    });
    connect(glassSlider, &QSlider::valueChanged, this, [this, glassValue](int value) {
        glassValue->setText(QStringLiteral("%1%").arg(value));
        setGlassOpacity(value);
    });
    connect(soundCheck, &QCheckBox::toggled, this, [this](bool enabled) {
        m_soundPlayer->setEnabled(enabled);
        QSettings().setValue(QStringLiteral("ui/clickSound"), enabled);
    });
    scroll->setWidget(content);
    return scroll;
}

QWidget* MainWindow::buildMenuPage() {
    auto* content = new QWidget;
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(14, 12, 14, 14);
    auto* tabs = new QTabWidget;
    tabs->setDocumentMode(true);
    tabs->addTab(buildUiSettingsPage(), QStringLiteral("界面设置"));
    tabs->addTab(buildEvaluationPage(), QStringLiteral("规则说明与模型评测"));
    layout->addWidget(tabs);
    return content;
}

void MainWindow::refreshAll() {
    refreshProjectContext();
    refreshOrderSelectors();
    refreshDashboard();
    refreshOrders();
    refreshSuppliers();
    refreshRecommendations();
    refreshQuotes();
    refreshMilestones();
    refreshDelivery();
    refreshCandidateAnalysis();
    refreshEvaluation();
    if (m_teamPage) {
        m_teamPage->reload();
    }
    if (m_expertWorkspace) {
        m_expertWorkspace->setActiveProject(m_activeProjectId);
    }
}

void MainWindow::refreshProjectContext() {
    if (!m_projectCombo) {
        return;
    }
    const QSignalBlocker blocker(m_projectCombo);
    m_projectCombo->clear();
    const bool deliveryPage = m_pages && m_pages->currentIndex() == 4;
    for (const RfqOrder& order : m_service.orders()) {
        if (deliveryPage && isPendingInquiry(order)) {
            continue;
        }
        addProjectOption(m_projectCombo, order);
    }
    int selectedIndex = m_projectCombo->findData(m_activeProjectId);
    if (selectedIndex < 0 && m_projectCombo->count() > 0) {
        selectedIndex = 0;
    }
    if (selectedIndex >= 0) {
        m_projectCombo->setCurrentIndex(selectedIndex);
        if (m_projectCombo->lineEdit()) {
            m_projectCombo->lineEdit()->setCursorPosition(0);
        }
        m_activeProjectId = m_projectCombo->currentData().toString();
    } else {
        m_activeProjectId.clear();
    }
}

void MainWindow::refreshOrderSelectors() {
    const QString previousSupplierOrderId = selectedSupplierOrderId();
    {
        const QSignalBlocker blocker(m_supplierOrderCombo);
        m_supplierOrderCombo->clear();
        for (const RfqOrder& order : m_service.orders()) {
            if (order.status == QStringLiteral("待确认询盘")) {
                continue;
            }
            addProjectOption(m_supplierOrderCombo, order);
        }
        int supplierIndex = m_supplierOrderCombo->findData(m_activeProjectId);
        if (supplierIndex < 0 && m_supplierOrderCombo->count() > 0) {
            supplierIndex = 0;
        }
        if (supplierIndex >= 0) {
            m_supplierOrderCombo->setCurrentIndex(supplierIndex);
            if (m_supplierOrderCombo->lineEdit()) {
                m_supplierOrderCombo->lineEdit()->setCursorPosition(0);
            }
        }
    }
    const RfqOrder* activeProject = nullptr;
    const QString supplierOrderId = selectedSupplierOrderId();
    try {
        const RfqOrder& selected = m_service.requireOrder(supplierOrderId);
        if (!isPendingInquiry(selected)) {
            activeProject = &selected;
        }
    } catch (const CraftFlowException&) {}
    if (previousSupplierOrderId != supplierOrderId) {
        m_selectedCandidateSupplierId.clear();
    }
    {
        const QSignalBlocker blocker(m_quoteOrderCombo);
        m_quoteOrderCombo->clear();
        if (activeProject) {
            m_quoteOrderCombo->addItem(activeProject->id + QStringLiteral(" · ") + activeProject->title,
                                       activeProject->id);
        }
    }
}

void MainWindow::refreshDashboard() {
    const RfqOrder* currentProject = nullptr;
    try {
        currentProject = &m_service.requireOrder(m_activeProjectId);
    } catch (const CraftFlowException&) {}
    const int totalProjects = static_cast<int>(m_service.orders().size());
    const int completedProjects = static_cast<int>(std::count_if(
        m_service.orders().cbegin(), m_service.orders().cend(),
        [](const RfqOrder& order) { return order.status == QStringLiteral("已完成"); }));
    const int pendingInquiries = static_cast<int>(std::count_if(
        m_service.orders().cbegin(), m_service.orders().cend(),
        [](const RfqOrder& order) { return order.status == QStringLiteral("待确认询盘"); }));
    const int pendingTasks = static_cast<int>(std::count_if(
        m_service.milestones().cbegin(), m_service.milestones().cend(),
        [](const Milestone& item) { return item.status != QStringLiteral("已完成"); }));
    m_cardOrders->setValue(QString::number(totalProjects),
                           QStringLiteral("待确认询盘：%1").arg(pendingInquiries),
                           QStringLiteral("blue"));
    m_cardQuotes->setValue(QString::number(totalProjects - completedProjects - pendingInquiries),
                           QStringLiteral("已确认并正在执行"), QStringLiteral("purple"));
    m_cardRisk->setValue(QString::number(completedProjects), QStringLiteral("已验收完成"), QStringLiteral("green"));
    m_cardMilestones->setValue(QString::number(pendingTasks), QStringLiteral("全部项目待办"), QStringLiteral("orange"));

    RuleRiskPredictor rule;
    int low = 0;
    int medium = 0;
    int high = 0;
    if (currentProject) {
        for (const QuoteAnalysis& analysis : m_service.analyzeQuotes(currentProject->id, rule)) {
            if (analysis.risk.level == RiskLevel::High) {
                ++high;
            } else if (analysis.risk.level == RiskLevel::Medium) {
                ++medium;
            } else {
                ++low;
            }
        }
    }
    m_riskChart->setCounts(low, medium, high);

    QStringList supplierLabels;
    QVector<double> supplierScores;
    if (currentProject) {
        const auto recommendations = m_service.recommendSuppliers(*currentProject);
        for (int index = 0; index < std::min(5, static_cast<int>(recommendations.size())); ++index) {
            supplierLabels << recommendations.at(index).supplier->name;
            supplierScores << recommendations.at(index).score;
        }
    }
    m_rankedBars->setData(supplierLabels, supplierScores);

    QVector<const RfqOrder*> orderedProjects;
    for (const RfqOrder& order : m_service.orders()) {
        orderedProjects.push_back(&order);
    }
    auto stagePriority = [](const QString& status) {
        if (status == QStringLiteral("已完成")) return 9;
        if (status == QStringLiteral("待确认询盘")) return 0;
        if (status == QStringLiteral("运输中") || status == QStringLiteral("质检中") ||
            status == QStringLiteral("生产中") || status == QStringLiteral("打样确认")) return 2;
        if (status == QStringLiteral("报价比较") || status == QStringLiteral("询价中") ||
            status == QStringLiteral("供应商开发")) return 3;
        return 4;
    };
    std::sort(orderedProjects.begin(), orderedProjects.end(),
              [&stagePriority](const RfqOrder* left, const RfqOrder* right) {
                  const int lp = stagePriority(left->status);
                  const int rp = stagePriority(right->status);
                  return lp != rp ? lp < rp : left->targetDate < right->targetDate;
              });
    m_portfolioTable->setRowCount(orderedProjects.size());
    for (int row = 0; row < orderedProjects.size(); ++row) {
        const RfqOrder& order = *orderedProjects.at(row);
        int total = 0;
        int done = 0;
        const Milestone* nextTask = nullptr;
        for (const Milestone& task : m_service.milestones()) {
            if (task.orderId != order.id) continue;
            ++total;
            if (task.status == QStringLiteral("已完成")) {
                ++done;
            } else if (!nextTask || task.dueDate < nextTask->dueDate) {
                nextTask = &task;
            }
        }
        setTableItem(m_portfolioTable, row, 0, order.id, order.id);
        setTableItem(m_portfolioTable, row, 1, order.title);
        setTableItem(m_portfolioTable, row, 2, order.buyer + QStringLiteral(" / ") + order.country);
        const QString stageTone = order.status == QStringLiteral("已完成") ? QStringLiteral("green")
            : order.status.contains(QStringLiteral("生产")) || order.status.contains(QStringLiteral("质检")) ||
              order.status.contains(QStringLiteral("运输")) ? QStringLiteral("orange") : QStringLiteral("blue");
        setTableItem(m_portfolioTable, row, 3, order.status, {}, stageTone);
        setTableItem(m_portfolioTable, row, 4, order.owner);
        setTableItem(m_portfolioTable, row, 5,
                     total > 0 ? QStringLiteral("%1 / %2").arg(done).arg(total) : QStringLiteral("未生成任务"));
        setTableItem(m_portfolioTable, row, 6,
                     nextTask ? nextTask->owner + QStringLiteral(" · ") + nextTask->title : QStringLiteral("无待办"));
        setTableItem(m_portfolioTable, row, 7, order.targetDate.toString(QStringLiteral("yyyy-MM-dd")));
        setTableItem(m_portfolioTable, row, 8, order.source);
    }
    finishTableColumns(m_portfolioTable);

    if (!m_deadlineTable) {
        return;
    }
    QVector<const Milestone*> upcoming;
    for (const Milestone& item : m_service.milestones()) {
        if (currentProject && item.orderId == currentProject->id && item.status != QStringLiteral("已完成")) {
            upcoming.push_back(&item);
        }
    }
    std::sort(upcoming.begin(), upcoming.end(),
              [](const Milestone* left, const Milestone* right) { return left->dueDate < right->dueDate; });
    m_deadlineTable->setRowCount(std::min(6, static_cast<int>(upcoming.size())));
    for (int row = 0; row < m_deadlineTable->rowCount(); ++row) {
        const Milestone& item = *upcoming.at(row);
        QString orderTitle = item.orderId;
        try {
            orderTitle = m_service.requireOrder(item.orderId).title;
        } catch (const CraftFlowException&) {}
        setTableItem(m_deadlineTable, row, 0, orderTitle);
        setTableItem(m_deadlineTable, row, 1, item.title);
        setTableItem(m_deadlineTable, row, 2, item.dueDate.toString(QStringLiteral("yyyy-MM-dd")));
        setTableItem(m_deadlineTable, row, 3, item.status,
                     {}, item.status == QStringLiteral("进行中") ? QStringLiteral("orange") : QStringLiteral("blue"));
        setTableItem(m_deadlineTable, row, 4, item.owner);
    }
}

void MainWindow::refreshOrders() {
    const QString search = m_orderSearch ? m_orderSearch->text().trimmed() : QString();
    const QString status = m_orderStatusFilter ? m_orderStatusFilter->currentText() : QStringLiteral("全部状态");
    const bool sorting = m_orderTable->isSortingEnabled();
    m_orderTable->setSortingEnabled(false);
    m_orderTable->setRowCount(0);
    for (const RfqOrder& order : m_service.orders()) {
        const QString haystack = order.id + ' ' + order.title + ' ' + order.buyer + ' ' +
                                 order.country + ' ' + order.category + ' ' + order.customization;
        if (!search.isEmpty() && !haystack.contains(search, Qt::CaseInsensitive)) {
            continue;
        }
        if (status != QStringLiteral("全部状态") && order.status != status) {
            continue;
        }
        const int row = m_orderTable->rowCount();
        m_orderTable->insertRow(row);
        const QString tone = order.status == QStringLiteral("已完成") ? QStringLiteral("green")
            : order.status == QStringLiteral("待报价") ? QStringLiteral("orange")
            : QStringLiteral("blue");
        setTableItem(m_orderTable, row, 0, order.id, order.id);
        setTableItem(m_orderTable, row, 1, order.title);
        setTableItem(m_orderTable, row, 2, order.buyer);
        setTableItem(m_orderTable, row, 3, order.country);
        setTableItem(m_orderTable, row, 4, order.category);
        setTableItem(m_orderTable, row, 5, QString::number(order.quantity));
        setTableItem(m_orderTable, row, 6, order.targetDate.toString(QStringLiteral("yyyy-MM-dd")));
        setTableItem(m_orderTable, row, 7, order.status, {}, tone);
        setTableItem(m_orderTable, row, 8, order.owner);
        const int totalTasks = static_cast<int>(std::count_if(
            m_service.milestones().cbegin(), m_service.milestones().cend(),
            [&order](const Milestone& item) { return item.orderId == order.id; }));
        const int doneTasks = static_cast<int>(std::count_if(
            m_service.milestones().cbegin(), m_service.milestones().cend(),
            [&order](const Milestone& item) {
                return item.orderId == order.id && item.status == QStringLiteral("已完成");
            }));
        setTableItem(m_orderTable, row, 9,
                     totalTasks > 0 ? QStringLiteral("%1 / %2").arg(doneTasks).arg(totalTasks)
                                    : QStringLiteral("尚未生成任务"));
        setTableItem(m_orderTable, row, 10, order.source);
    }
    m_orderTable->setSortingEnabled(sorting);
    finishTableColumns(m_orderTable);
    if (m_orderTable->rowCount() > 0 && m_orderTable->currentRow() < 0) {
        m_orderTable->setCurrentCell(0, 0);
    }
    refreshInquiryDetail(selectedId(m_orderTable));
}

void MainWindow::refreshInquiryDetail(const QString& id) {
    if (!m_inquiryDetail || id.isEmpty()) {
        if (m_aiInquiryButton) {
            m_aiInquiryButton->setEnabled(false);
            m_chooseInquiryOwnerButton->setEnabled(false);
            m_confirmInquiryButton->setEnabled(false);
            m_openProjectButton->setEnabled(false);
        }
        return;
    }
    try {
        const RfqOrder& order = m_service.requireOrder(id);
        const bool pending = order.status == QStringLiteral("待确认询盘");
        m_inquiryDetailTitle->setText(
            pending ? QStringLiteral("客户询盘详情 · %1").arg(order.id)
                    : QStringLiteral("已立项项目 · %1").arg(order.id));
        const QString assessment = order.aiAssessment.isEmpty()
            ? QStringLiteral("尚未进行 AI 可接性分析")
            : order.aiAssessment + (order.aiAssessmentReason.isEmpty()
                                      ? QString() : QStringLiteral("：") + order.aiAssessmentReason);
        m_inquiryDetail->setHtml(QStringLiteral(
            "<div style='line-height:155%'>"
            "<b>%1</b><br><span style='color:#72839b'>%2 · %3</span><br><br>"
            "<b>采购方：</b>%4<br><b>目的国家：</b>%5<br>"
            "<b>品类：</b>%6<br><b>数量：</b>%7<br>"
            "<b>目标预算：</b>%8 %9<br><b>目标交期：</b>%10<br>"
            "<b>产品与定制规格：</b><br>%11<br><br>"
            "<b>客户备注 / 合规要求：</b><br>%12<br><br>"
            "<b>内部负责人：</b>%13<br><b>当前阶段：</b>%14<br>"
            "<b>数据来源：</b>%15<br>"
            "<b>AI 可接性结论：</b>%16</div>")
            .arg(order.title.toHtmlEscaped(), order.projectType, order.sourceRecordId,
                 order.buyer.toHtmlEscaped(), order.country.toHtmlEscaped(), order.category,
                 QString::number(order.quantity),
                 QString::number(order.unitBudget, 'f', 2), order.currency,
                 order.targetDate.toString(QStringLiteral("yyyy-MM-dd")),
                 order.customization.toHtmlEscaped(), order.notes.toHtmlEscaped(), order.owner,
                 order.status, order.source, assessment.toHtmlEscaped()));
        m_aiInquiryButton->setEnabled(pending);
        m_inquiryOwnerLabel->setText(
            (pending ? QStringLiteral("立项负责人：") : QStringLiteral("项目总负责人：")) + order.owner);
        m_chooseInquiryOwnerButton->setEnabled(pending);
        m_confirmInquiryButton->setEnabled(pending && order.aiAssessment == QStringLiteral("建议接"));
        m_openProjectButton->setEnabled(!pending);
    } catch (const std::exception&) {
        m_aiInquiryButton->setEnabled(false);
        m_chooseInquiryOwnerButton->setEnabled(false);
        m_confirmInquiryButton->setEnabled(false);
        m_openProjectButton->setEnabled(false);
    }
}

void MainWindow::refreshSuppliers() {
    const QString search = m_supplierSearch ? m_supplierSearch->text().trimmed() : QString();
    m_supplierTable->setRowCount(0);
    for (const Supplier& supplier : m_service.suppliers()) {
        const QString haystack = supplier.id + ' ' + supplier.name + ' ' + supplier.country + ' ' +
                                 supplier.category + ' ' + supplier.certification;
        if (!search.isEmpty() && !haystack.contains(search, Qt::CaseInsensitive)) {
            continue;
        }
        const int row = m_supplierTable->rowCount();
        m_supplierTable->insertRow(row);
        setTableItem(m_supplierTable, row, 0, supplier.name, supplier.id);
        setTableItem(m_supplierTable, row, 1, supplier.country);
        setTableItem(m_supplierTable, row, 2, supplier.category);
        setTableItem(m_supplierTable, row, 3, QString::number(supplier.minQuantity));
        setTableItem(m_supplierTable, row, 4, QStringLiteral("%1 天").arg(supplier.leadDays));
        setTableItem(m_supplierTable, row, 5,
                     supplier.historyOrders > 0
                         ? QStringLiteral("%1%（%2/%3）")
                               .arg(supplier.onTimeRate * 100.0, 0, 'f', 1)
                               .arg(supplier.onTimeOrders).arg(supplier.historyOrders)
                         : QStringLiteral("暂无历史"),
                     {}, supplier.historyOrders > 0
                             ? (supplier.onTimeRate >= 0.9 ? QStringLiteral("green") : QStringLiteral("orange"))
                             : QStringLiteral("blue"));
        setTableItem(m_supplierTable, row, 6, QStringLiteral("%1 h").arg(supplier.responseHours));
        setTableItem(m_supplierTable, row, 7, supplier.verified ? QStringLiteral("已核验") : QStringLiteral("待核验"),
                     {}, supplier.verified ? QStringLiteral("green") : QStringLiteral("orange"));
    }
    finishTableColumns(m_supplierTable);
}

void MainWindow::refreshRecommendations() {
    m_recommendationTable->setRowCount(0);
    const QString orderId = selectedSupplierOrderId();
    if (orderId.isEmpty()) {
        m_procurementAnalysis->setText(QStringLiteral(
            "当前没有已立项项目。请先在“项目立项”确认客户询盘。"));
        m_selectedCandidateSupplierId.clear();
        return;
    }
    try {
        const RfqOrder& project = m_service.requireOrder(orderId);
        if (isPendingInquiry(project)) {
            m_procurementAnalysis->setText(QStringLiteral(
                "该询盘尚未确认立项，确认后才能匹配供应商并估算采购成本。"));
            m_selectedCandidateSupplierId.clear();
            return;
        }
        const auto recommendations = m_service.recommendSuppliers(project);
        for (int index = 0; index < std::min(8, static_cast<int>(recommendations.size())); ++index) {
            const SupplierRecommendation& recommendation = recommendations.at(index);
            const int row = m_recommendationTable->rowCount();
            m_recommendationTable->insertRow(row);
            setTableItem(m_recommendationTable, row, 0, QStringLiteral("#%1").arg(index + 1));
            setTableItem(m_recommendationTable, row, 1, recommendation.supplier->name,
                         recommendation.supplier->id);
            setTableItem(m_recommendationTable, row, 2, QString::number(recommendation.score, 'f', 1),
                         {}, index == 0 ? QStringLiteral("green") : QStringLiteral("blue"));
            setTableItem(m_recommendationTable, row, 3, recommendation.reasons.join(QStringLiteral(" · ")));
        }
        finishTableColumns(m_recommendationTable);
        const bool selectedStillRecommended = std::any_of(
            recommendations.cbegin(), recommendations.cend(),
            [this](const SupplierRecommendation& recommendation) {
                return recommendation.supplier->id == m_selectedCandidateSupplierId;
            });
        if (!selectedStillRecommended) {
            m_selectedCandidateSupplierId.clear();
        }
        if (!recommendations.empty()) {
            bool usedActualQuote = false;
            double estimatedCostUsd = recommendations.front().supplier->baseUnitPriceUsd *
                                      project.quantity;
            for (const Quotation& quote : m_service.quotes()) {
                if (quote.orderId != project.id) {
                    continue;
                }
                const double actualUsd = quote.totalUsd(project.quantity);
                if (!usedActualQuote || actualUsd < estimatedCostUsd) {
                    estimatedCostUsd = actualUsd;
                    usedActualQuote = true;
                }
            }
            const double targetBudget = project.unitBudget * project.quantity;
            const double estimatedCost = CurrencyConverter::fromUsd(estimatedCostUsd, project.currency);
            const double budgetRemaining = targetBudget - estimatedCost;
            const double remainingRate = targetBudget > 0.0
                ? budgetRemaining / targetBudget * 100.0 : 0.0;
            const QString costSource = usedActualQuote
                ? QStringLiteral("当前项目实际最低报价")
                : QStringLiteral("首选供应商参考单价（尚无报价）");
            m_procurementAnalysis->setText(QStringLiteral(
                "<div style='line-height:165%'>"
                "<b>%1 · 采购预算初估</b><br>"
                "客户项目预算　%3 %2<br>"
                "预计采购成本　%3 %5　·　依据：%4<br>"
                "<b>预算余额　%3 %6　·　剩余 %7%</b><br>"
                "<span style='color:#72839b'>预算余额不等于利润。当前估算未计开模、运费、保险、关税、平台费及汇兑损益；"
                "录入正式报价后会自动改用实际报价。</span></div>")
                .arg(project.title.toHtmlEscaped())
                .arg(QString::number(targetBudget, 'f', 2), project.currency)
                .arg(costSource)
                .arg(QString::number(estimatedCost, 'f', 2))
                .arg(QString::number(budgetRemaining, 'f', 2))
                .arg(remainingRate, 0, 'f', 1));
        } else {
            m_procurementAnalysis->setText(QStringLiteral(
                "当前没有可匹配的供应商，请先新建或补充供应商能力资料。"));
        }
    } catch (const std::exception& error) {
        m_selectedCandidateSupplierId.clear();
        m_procurementAnalysis->setText(QStringLiteral("采购预算分析暂不可用，请检查项目与供应商数据。"));
        showError(QStringLiteral("生成供应商推荐"), error);
    }
}

void MainWindow::refreshCandidateAnalysis() {
    if (!m_candidateAnalysis) {
        return;
    }
    if (m_selectedCandidateSupplierId.isEmpty()) {
        m_candidateAnalysis->setHtml(QStringLiteral(
            "<p style='color:#7889a3'>点击上方推荐供应商后，这里显示匹配分、理由、历史履约、交期和价格分析。</p>"));
        m_requireQuoteButton->setEnabled(false);
        m_noQuoteButton->setEnabled(false);
        return;
    }
    try {
        const QString orderId = selectedSupplierOrderId();
        const RfqOrder& order = m_service.requireOrder(orderId);
        const Supplier& supplier = m_service.requireSupplier(m_selectedCandidateSupplierId);
        const auto recommendations = m_service.recommendSuppliers(order);
        const auto recommendation = std::find_if(
            recommendations.cbegin(), recommendations.cend(),
            [this](const SupplierRecommendation& item) {
                return item.supplier->id == m_selectedCandidateSupplierId;
            });
        if (recommendation == recommendations.cend()) {
            throw ValidationException(QStringLiteral("所选供应商已经不在当前匹配列表。"));
        }
        const int availableDays = std::max(0, static_cast<int>(QDate::currentDate().daysTo(order.targetDate)));
        const int leadGap = supplier.leadDays - availableDays;
        QString history = supplier.historyOrders > 0
            ? QStringLiteral("%1%（%2/%3）")
                  .arg(supplier.onTimeRate * 100.0, 0, 'f', 1)
                  .arg(supplier.onTimeOrders).arg(supplier.historyOrders)
            : QStringLiteral("暂无历史记录，按中性值估算");
        const auto decision = m_service.procurementDecisionFor(order.id, supplier.id);
        if (decision) {
            const int ownerIndex = m_candidateOwnerCombo->findData(decision->processOwner);
            if (ownerIndex >= 0) m_candidateOwnerCombo->setCurrentIndex(ownerIndex);
        }
        m_candidateAnalysis->setHtml(QStringLiteral(
            "<div style='line-height:150%'><b>%1</b> · 匹配分 <b>%2</b><br>"
            "<b>判断依据：</b>%3<br>"
            "<b>历史履约：</b>%4；<b>常规交期：</b>%5 天（%6）；<b>起订量：</b>%7 件<br>"
            "<b>参考单价：</b>USD %8（正式报价仍以供应商报价为准）<br>"
            "<b>询价决策：</b>%9，流程负责人：%10</div>")
            .arg(supplier.name.toHtmlEscaped())
            .arg(recommendation->score, 0, 'f', 1)
            .arg(recommendation->reasons.join(QStringLiteral("；")).toHtmlEscaped())
            .arg(history).arg(supplier.leadDays)
            .arg(leadGap <= 0 ? QStringLiteral("可满足目标交期")
                              : QStringLiteral("预计晚 %1 天").arg(leadGap))
            .arg(supplier.minQuantity)
            .arg(supplier.baseUnitPriceUsd, 0, 'f', 2)
            .arg(decision ? decision->quoteDecision : QStringLiteral("待确认"))
            .arg(decision ? decision->processOwner.toHtmlEscaped() : QStringLiteral("未选择")));
        m_requireQuoteButton->setEnabled(true);
        m_noQuoteButton->setEnabled(true);
    } catch (const std::exception& error) {
        m_candidateAnalysis->setHtml(QStringLiteral("<b>供应商分析失败：</b>%1")
                                         .arg(QString::fromUtf8(error.what()).toHtmlEscaped()));
        m_requireQuoteButton->setEnabled(false);
        m_noQuoteButton->setEnabled(false);
    }
}

void MainWindow::decideCandidateQuote(bool requireQuote) {
    if (m_selectedCandidateSupplierId.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("供应商询价决策"),
                                 QStringLiteral("请先点击一个推荐供应商。"));
        return;
    }
    const QString owner = m_candidateOwnerCombo->currentData().toString();
    if (owner.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("流程负责人"),
                                 QStringLiteral("请先选择内部流程负责人。"));
        return;
    }
    try {
        const QString orderId = selectedSupplierOrderId();
        m_activeProjectId = orderId;
        m_service.decideSupplierQuote(
            orderId, m_selectedCandidateSupplierId, owner,
            requireQuote ? QStringLiteral("需要报价") : QStringLiteral("不报价"));
        refreshCandidateAnalysis();
        if (requireQuote) {
            for (int row = 0; row < m_quoteRows.size(); ++row) {
                if (m_quoteRows.at(row).quote.supplierId == m_selectedCandidateSupplierId &&
                    m_quoteRows.at(row).quote.orderId == orderId) {
                    m_quoteTable->setCurrentCell(row, 0);
                    return;
                }
            }
            createQuote();
        }
    } catch (const std::exception& error) {
        showError(QStringLiteral("保存供应商询价决策"), error);
    }
}

void MainWindow::refreshQuotes() {
    m_quoteTable->setRowCount(0);
    m_quoteRows.clear();
    const QString orderId = selectedQuoteOrderId();
    if (orderId.isEmpty()) {
        m_quoteExplanation->setText(QStringLiteral("当前没有可分析的订单。"));
        return;
    }
    try {
        const RuleRiskPredictor ruleModel;
        const RiskPredictor* predictor = m_predictorCombo->currentIndex() == 0
            ? static_cast<const RiskPredictor*>(&ruleModel)
            : static_cast<const RiskPredictor*>(&m_bayesModel);
        if (!predictor->isReady()) {
            m_quoteExplanation->setText(QStringLiteral(
                "<b>统计模型尚未训练</b><br><br>请先进入“智能评测室”，使用内置数据或导入 CSV 完成一次训练与评测。"
                "训练完成后无需重启，本页即可切换为朴素贝叶斯模型。"));
            return;
        }
        const auto analyses = m_service.analyzeQuotes(orderId, *predictor);
        for (const QuoteAnalysis& analysis : analyses) {
            const int row = m_quoteTable->rowCount();
            m_quoteTable->insertRow(row);
            m_quoteRows.push_back(analysis);
            setTableItem(m_quoteTable, row, 0, analysis.supplierName, analysis.quote.id);
            setTableItem(m_quoteTable, row, 1, analysis.quote.id);
            setTableItem(m_quoteTable, row, 2,
                         QStringLiteral("%1 %2").arg(analysis.quote.currency)
                             .arg(analysis.quote.unitPrice, 0, 'f', 2));
            setTableItem(m_quoteTable, row, 3, QStringLiteral("$ %1").arg(analysis.totalUsd, 0, 'f', 2));
            setTableItem(m_quoteTable, row, 4, QStringLiteral("%1 天").arg(analysis.quote.leadDays));
            setTableItem(m_quoteTable, row, 5,
                         QStringLiteral("%1%").arg(analysis.risk.probability * 100.0, 0, 'f', 1),
                         {}, severityTone(analysis.risk.level));
            setTableItem(m_quoteTable, row, 6, riskLevelText(analysis.risk.level),
                         {}, severityTone(analysis.risk.level));
            setTableItem(m_quoteTable, row, 7, QString::number(analysis.recommendationScore, 'f', 1),
                         QString::number(analysis.recommendationScore, 'f', 1),
                         row == 0 ? QStringLiteral("green") : QStringLiteral("blue"));
            setTableItem(m_quoteTable, row, 8, analysis.quote.status,
                         {}, analysis.quote.status == QStringLiteral("已中选") ? QStringLiteral("green")
                            : analysis.quote.status == QStringLiteral("未中选") ? QStringLiteral("orange")
                            : QStringLiteral("blue"));
            setTableItem(m_quoteTable, row, 9, analysis.quote.source);
            setTableItem(m_quoteTable, row, 10,
                         analysis.quote.decisionOwner.isEmpty()
                             ? QStringLiteral("待确认") : analysis.quote.decisionOwner);
        }
        finishTableColumns(m_quoteTable);
        if (m_quoteTable->rowCount() > 0) {
            m_quoteTable->setCurrentCell(0, 0);
        } else {
            m_quoteExplanation->setText(QStringLiteral(
                "该订单尚未录入报价。点击上方“＋ 报价”，为已建档供应商添加一条报价后再进行分析。"));
        }
    } catch (const std::exception& error) {
        m_quoteExplanation->setText(QStringLiteral("报价分析失败，请检查持久化数据或模型状态。"));
        showError(QStringLiteral("分析报价与交付风险"), error);
    }
}

void MainWindow::refreshMilestones() {
    if (!m_milestoneTable) {
        return;
    }
    m_milestoneTable->setRowCount(0);
    const QString orderId = selectedQuoteOrderId();
    if (orderId.isEmpty()) {
        return;
    }
    for (const Milestone& milestone : m_service.milestones()) {
        if (milestone.orderId != orderId) {
            continue;
        }
        const int row = m_milestoneTable->rowCount();
        m_milestoneTable->insertRow(row);
        setTableItem(m_milestoneTable, row, 0, milestone.title, milestone.id);
        setTableItem(m_milestoneTable, row, 1, milestone.dueDate.toString(QStringLiteral("yyyy-MM-dd")));
        const QString tone = milestone.status == QStringLiteral("已完成") ? QStringLiteral("green")
            : milestone.status == QStringLiteral("进行中") ? QStringLiteral("orange")
            : QStringLiteral("blue");
        setTableItem(m_milestoneTable, row, 2, milestone.status, {}, tone);
        setTableItem(m_milestoneTable, row, 3, milestone.owner);
    }
    finishTableColumns(m_milestoneTable);
}

void MainWindow::refreshDeliveryProjects() {
    if (!m_deliveryProjectTable) {
        return;
    }
    const QString search = m_deliverySearch ? m_deliverySearch->text().trimmed() : QString();
    QVector<const RfqOrder*> projects;
    for (const RfqOrder& order : m_service.orders()) {
        if (isPendingInquiry(order)) {
            continue;
        }
        const QString haystack = order.id + ' ' + order.title + ' ' + order.buyer + ' ' +
                                 order.country + ' ' + order.category + ' ' +
                                 order.status + ' ' + order.owner;
        if (!search.isEmpty() && !haystack.contains(search, Qt::CaseInsensitive)) {
            continue;
        }
        projects.push_back(&order);
    }
    std::sort(projects.begin(), projects.end(),
              [](const RfqOrder* left, const RfqOrder* right) {
                  const bool leftComplete = left->status == QStringLiteral("已完成");
                  const bool rightComplete = right->status == QStringLiteral("已完成");
                  if (leftComplete != rightComplete) {
                      return !leftComplete;
                  }
                  if (left->targetDate != right->targetDate) {
                      return left->targetDate < right->targetDate;
                  }
                  return left->id < right->id;
              });
    m_deliveryProjectTable->setRowCount(0);
    int activeRow = -1;
    for (const RfqOrder* order : projects) {
        const int row = m_deliveryProjectTable->rowCount();
        m_deliveryProjectTable->insertRow(row);
        setTableItem(m_deliveryProjectTable, row, 0,
                     order->title + QStringLiteral(" · ") + order->id, order->id);
        setTableItem(m_deliveryProjectTable, row, 1,
                     order->buyer + QStringLiteral(" / ") + order->country);
        const QString tone = order->status == QStringLiteral("已完成") ? QStringLiteral("green")
            : order->status.contains(QStringLiteral("生产")) ||
              order->status.contains(QStringLiteral("质检")) ||
              order->status.contains(QStringLiteral("运输")) ? QStringLiteral("orange")
            : QStringLiteral("blue");
        setTableItem(m_deliveryProjectTable, row, 2, order->status, {}, tone);
        setTableItem(m_deliveryProjectTable, row, 3, order->owner);
        if (order->id == m_activeProjectId) {
            activeRow = row;
        }
    }
    auto* projectHeader = m_deliveryProjectTable->horizontalHeader();
    projectHeader->setStretchLastSection(false);
    projectHeader->setSectionResizeMode(0, QHeaderView::Stretch);
    projectHeader->setSectionResizeMode(1, QHeaderView::Stretch);
    projectHeader->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    projectHeader->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    if (activeRow >= 0) {
        m_deliveryProjectTable->setCurrentCell(activeRow, 0);
        m_deliveryProjectTable->scrollToItem(m_deliveryProjectTable->item(activeRow, 0));
    }
    if (projects.isEmpty()) {
        m_deliveryProjectHint->setText(
            search.isEmpty()
                ? QStringLiteral("当前没有已立项项目，请先到“项目立项”确认客户询盘。")
                : QStringLiteral("没有找到匹配的已立项项目，请尝试其他关键词。"));
    } else if (search.isEmpty()) {
        m_deliveryProjectHint->setText(
            QStringLiteral("共 %1 个已立项项目，点击任意一行查看详情。").arg(projects.size()));
    } else {
        m_deliveryProjectHint->setText(
            QStringLiteral("找到 %1 个匹配项目，点击任意一行查看详情。").arg(projects.size()));
    }
}

void MainWindow::selectDeliveryProject(const QString& id) {
    if (id.isEmpty()) {
        return;
    }
    try {
        const RfqOrder& order = m_service.requireOrder(id);
        if (isPendingInquiry(order)) {
            showPendingInquiryBlocked(this, order, QStringLiteral("“交付与追踪”"));
            return;
        }
        m_activeProjectId = id;
        if (m_projectCombo) {
            const QSignalBlocker blocker(m_projectCombo);
            const int index = m_projectCombo->findData(id);
            if (index >= 0) {
                m_projectCombo->setCurrentIndex(index);
                if (m_projectCombo->lineEdit()) {
                    m_projectCombo->lineEdit()->setCursorPosition(0);
                }
            }
        }
        refreshDelivery();
    } catch (const std::exception& error) {
        showError(QStringLiteral("选择交付项目"), error);
    }
}

void MainWindow::refreshDelivery() {
    if (!m_deliveryTable) {
        return;
    }
    refreshDeliveryProjects();
    m_deliveryTable->setRowCount(0);
    if (m_activeProjectId.isEmpty()) {
        if (m_deliveryEditProjectButton) m_deliveryEditProjectButton->setEnabled(false);
        if (m_deliveryCompleteProjectButton) {
            m_deliveryCompleteProjectButton->setEnabled(false);
            m_deliveryCompleteProjectButton->setText(QStringLiteral("确认项目完成"));
        }
        m_deliverySummary->setHtml(QStringLiteral("<p>当前没有出口项目。请先到“项目立项”处理询盘。</p>"));
        return;
    }
    try {
        const RfqOrder& project = m_service.requireOrder(m_activeProjectId);
        if (isPendingInquiry(project)) {
            if (m_deliveryEditProjectButton) m_deliveryEditProjectButton->setEnabled(false);
            if (m_deliveryCompleteProjectButton) {
                m_deliveryCompleteProjectButton->setEnabled(false);
                m_deliveryCompleteProjectButton->setText(QStringLiteral("确认项目完成"));
            }
            m_deliverySummary->setHtml(QStringLiteral(
                "<p><b>该询盘尚未确认立项。</b></p>"
                "<p>请先在“项目立项”完成 AI 可接性分析与确认立项，"
                "之后才能创建交付任务、指定节点负责人和确认项目完成。</p>"));
            return;
        }
        const bool projectCompleted = project.status == QStringLiteral("已完成");
        if (m_deliveryEditProjectButton) m_deliveryEditProjectButton->setEnabled(true);
        if (m_deliveryCompleteProjectButton) {
            m_deliveryCompleteProjectButton->setEnabled(!projectCompleted);
            m_deliveryCompleteProjectButton->setText(
                projectCompleted ? QStringLiteral("项目已完成") : QStringLiteral("确认项目完成"));
        }
        int total = 0;
        int completed = 0;
        int risky = 0;
        QVector<const Milestone*> tasks;
        for (const Milestone& item : m_service.milestones()) {
            if (item.orderId != project.id) {
                continue;
            }
            tasks.push_back(&item);
            ++total;
            if (item.status == QStringLiteral("已完成")) ++completed;
            if (item.status == QStringLiteral("有风险") || item.status == QStringLiteral("整改中")) ++risky;
        }
        QString next = QStringLiteral("当前没有待执行任务，可在 AI 行动规划中生成任务。");
        if (!tasks.isEmpty()) {
            const Milestone* pending = nullptr;
            for (const Milestone* task : tasks) {
                if (task->status != QStringLiteral("已完成")) {
                    pending = task;
                    break;
                }
            }
            if (pending) {
                next = QStringLiteral("下一步：%1；负责人：%2；期限：%3。")
                           .arg(pending->title, pending->owner,
                                pending->dueDate.toString(QStringLiteral("yyyy-MM-dd")));
            } else {
                next = QStringLiteral("当前项目全部任务已完成，可以进入项目验收与复盘。");
            }
        }
        QString supplierName = QStringLiteral("尚未选定供应商");
        QString finalDecisionOwner = QStringLiteral("尚未完成采用/不采用决策");
        double finalQuoteCostUsd = 0.0;
        for (const Quotation& quote : m_service.quotes()) {
            if (quote.orderId == project.id && quote.status == QStringLiteral("已中选")) {
                try {
                    supplierName = m_service.requireSupplier(quote.supplierId).name;
                } catch (const CraftFlowException&) {}
                finalDecisionOwner = quote.decisionOwner.isEmpty()
                    ? QStringLiteral("未记录") : quote.decisionOwner;
                finalQuoteCostUsd = quote.totalUsd(project.quantity);
                break;
            }
        }
        QStringList procurementOwners;
        for (const ProcurementDecision& decision : m_service.procurementDecisions()) {
            if (decision.orderId == project.id) {
                QString supplierNameForDecision = decision.supplierId;
                try {
                    supplierNameForDecision = m_service.requireSupplier(decision.supplierId).name;
                } catch (const CraftFlowException&) {}
                procurementOwners << QStringLiteral("%1：%2（%3）")
                                         .arg(supplierNameForDecision, decision.quoteDecision,
                                              decision.processOwner);
            }
        }
        m_deliverySummary->setHtml(QStringLiteral(
            "<div style='line-height:150%'>"
            "<b style='color:#1e51b6'>%1</b>　%7　·　目标交期 %4<br>"
            "<b>采购方</b>　%5（%6）　·　%2 × %3　·　%8<br>"
            "<b>立项总负责人</b>　%9<br>"
            "<b>询价与负责人</b>　%10<br>"
            "<b>报价决策负责人</b>　%11<br>"
            "<b>中选供应商</b>　%12　·　总成本（美元） %13<br>"
            "<b>定制规格</b>　%14<br>"
            "<b>交付进度</b>　已完成 %15 / %16　·　风险或整改 %17<br>%18</div>")
            .arg(project.title.toHtmlEscaped(), project.category.toHtmlEscaped(), QString::number(project.quantity),
                 project.targetDate.toString(QStringLiteral("yyyy-MM-dd")),
                 project.buyer.toHtmlEscaped(), project.country.toHtmlEscaped(), project.status.toHtmlEscaped(),
                 project.source.toHtmlEscaped())
            .arg(project.owner.toHtmlEscaped(),
                 procurementOwners.isEmpty() ? QStringLiteral("尚未指定") :
                                               procurementOwners.join(QStringLiteral("；")).toHtmlEscaped(),
                 finalDecisionOwner.toHtmlEscaped(), supplierName.toHtmlEscaped(),
                 finalQuoteCostUsd > 0.0 ? QString::number(finalQuoteCostUsd, 'f', 2)
                                         : QStringLiteral("尚未形成中选报价"),
                 project.customization.toHtmlEscaped())
            .arg(completed).arg(total).arg(risky).arg(next.toHtmlEscaped()));

        QStringList procurementInternalOwners;
        QSet<QString> seenProcurementOwners;
        QDateTime latestDecisionAt;
        bool hasProcurementProgress = false;
        for (const ProcurementDecision& decision : m_service.procurementDecisions()) {
            if (decision.orderId != project.id) continue;
            hasProcurementProgress = true;
            if (!latestDecisionAt.isValid() || decision.updatedAt > latestDecisionAt) {
                latestDecisionAt = decision.updatedAt;
            }
            if (!seenProcurementOwners.contains(decision.processOwner)) {
                seenProcurementOwners.insert(decision.processOwner);
                procurementInternalOwners << decision.processOwner;
            }
        }
        for (const Quotation& quote : m_service.quotes()) {
            if (quote.orderId != project.id) continue;
            if (!quote.decisionOwner.isEmpty() && !seenProcurementOwners.contains(quote.decisionOwner)) {
                seenProcurementOwners.insert(quote.decisionOwner);
                procurementInternalOwners << quote.decisionOwner;
            }
            if (!quote.decisionOwner.isEmpty()) hasProcurementProgress = true;
        }
        QString procurementPartner = supplierName;
        if (procurementPartner == QStringLiteral("尚未选定供应商")) {
            const auto recommendations = m_service.recommendSuppliers(project);
            procurementPartner = recommendations.empty()
                ? QStringLiteral("尚未选择候选供应商")
                : QStringLiteral("%1（候选）").arg(recommendations.front().supplier->name);
        }
        const int summaryRow = m_deliveryTable->rowCount();
        m_deliveryTable->insertRow(summaryRow);
        setTableItem(m_deliveryTable, summaryRow, 0, QStringLiteral("项目立项"), QStringLiteral("SUMMARY-PROJECT"));
        setTableItem(m_deliveryTable, summaryRow, 1, QStringLiteral("—"));
        setTableItem(m_deliveryTable, summaryRow, 2, QStringLiteral("已完成"), {}, QStringLiteral("green"));
        setTableItem(m_deliveryTable, summaryRow, 3, project.owner);
        setTableItem(m_deliveryTable, summaryRow, 4, project.buyer);
        setTableItem(m_deliveryTable, summaryRow, 5, QStringLiteral("项目立项"));
        const int procurementRow = m_deliveryTable->rowCount();
        m_deliveryTable->insertRow(procurementRow);
        setTableItem(m_deliveryTable, procurementRow, 0, QStringLiteral("供应商与采购"), QStringLiteral("SUMMARY-PROCUREMENT"));
        setTableItem(m_deliveryTable, procurementRow, 1,
                     latestDecisionAt.isValid()
                         ? latestDecisionAt.toString(QStringLiteral("yyyy-MM-dd")) : QStringLiteral("—"));
        setTableItem(m_deliveryTable, procurementRow, 2,
                     finalDecisionOwner.contains(QStringLiteral("尚未"))
                         ? (hasProcurementProgress ? QStringLiteral("进行中") : QStringLiteral("待开始"))
                         : QStringLiteral("已完成"),
                     {},
                     finalDecisionOwner.contains(QStringLiteral("尚未"))
                         ? (hasProcurementProgress ? QStringLiteral("orange") : QStringLiteral("blue"))
                         : QStringLiteral("green"));
        setTableItem(m_deliveryTable, procurementRow, 3,
                     procurementInternalOwners.isEmpty()
                         ? QStringLiteral("尚未指定") : procurementInternalOwners.join(QStringLiteral("、")));
        setTableItem(m_deliveryTable, procurementRow, 4, procurementPartner);
        setTableItem(m_deliveryTable, procurementRow, 5, QStringLiteral("供应商与采购"));
        for (const Milestone* task : tasks) {
            const int row = m_deliveryTable->rowCount();
            m_deliveryTable->insertRow(row);
            setTableItem(m_deliveryTable, row, 0, task->title, task->id);
            setTableItem(m_deliveryTable, row, 1, task->dueDate.toString(QStringLiteral("yyyy-MM-dd")));
            const QString tone = task->status == QStringLiteral("已完成") ? QStringLiteral("green")
                : task->status == QStringLiteral("有风险") || task->status == QStringLiteral("整改中")
                    ? QStringLiteral("red") : task->status == QStringLiteral("进行中")
                        ? QStringLiteral("orange") : QStringLiteral("blue");
            setTableItem(m_deliveryTable, row, 2, task->status, {}, tone);
            setTableItem(m_deliveryTable, row, 3, task->owner);
            setTableItem(m_deliveryTable, row, 4,
                         task->partner.isEmpty() ? QStringLiteral("无") : task->partner);
            setTableItem(m_deliveryTable, row, 5, task->source);
        }
        finishTableColumns(m_deliveryTable);
    } catch (const std::exception& error) {
        if (m_deliveryEditProjectButton) m_deliveryEditProjectButton->setEnabled(false);
        if (m_deliveryCompleteProjectButton) {
            m_deliveryCompleteProjectButton->setEnabled(false);
            m_deliveryCompleteProjectButton->setText(QStringLiteral("确认项目完成"));
        }
        m_deliverySummary->setHtml(QStringLiteral("<p>读取当前项目失败。</p>"));
        showError(QStringLiteral("刷新交付任务"), error);
    }
}

void MainWindow::refreshEvaluation() {
    if (!m_hasReport) {
        m_evalAccuracy->setValue(QStringLiteral("—"), QStringLiteral("等待模型评测"), QStringLiteral("blue"));
        m_evalPrecision->setValue(QStringLiteral("—"), QStringLiteral("正类：延期交付"), QStringLiteral("purple"));
        m_evalRecall->setValue(QStringLiteral("—"), QStringLiteral("避免漏掉高风险订单"), QStringLiteral("orange"));
        m_evalF1->setValue(QStringLiteral("—"), QStringLiteral("精确率与召回率调和平均"), QStringLiteral("green"));
        m_evalModelTable->setRowCount(0);
        m_confusionTable->setRowCount(0);
        return;
    }
    const ModelMetrics& metrics = m_lastReport.bayesMetrics;
    m_evalAccuracy->setValue(QStringLiteral("%1%").arg(metrics.accuracy() * 100.0, 0, 'f', 1),
                             QStringLiteral("%1 / %2 条预测正确").arg(metrics.correct()).arg(metrics.total()),
                             QStringLiteral("green"));
    m_evalPrecision->setValue(QStringLiteral("%1%").arg(metrics.precision() * 100.0, 0, 'f', 1),
                              QStringLiteral("高危预警中真实延期比例"), QStringLiteral("purple"));
    m_evalRecall->setValue(QStringLiteral("%1%").arg(metrics.recall() * 100.0, 0, 'f', 1),
                           QStringLiteral("实际延期样本被识别比例"), QStringLiteral("orange"));
    m_evalF1->setValue(QString::number(metrics.f1(), 'f', 3),
                       QStringLiteral("精确率与召回率平衡结果"), QStringLiteral("blue"));
    m_evalDatasetInfo->setText(QStringLiteral(
        "已载入 <b>%1</b> 条带标签记录，按固定随机种子切分为 <b>%2</b> 条训练样本和 <b>%3</b> 条独立测试样本。"
        "朴素贝叶斯模型已训练完成，可在“报价与协同”页面直接选择。%4")
        .arg(m_lastReport.recordCount).arg(m_lastReport.trainCount).arg(m_lastReport.testCount)
        .arg(m_trainingPath.isEmpty() ? QString()
             : QStringLiteral("<br>数据路径：%1").arg(m_trainingPath.toHtmlEscaped())));

    m_evalModelTable->setRowCount(0);
    const QVector<ModelMetrics> allMetrics = {m_lastReport.ruleMetrics, m_lastReport.bayesMetrics};
    for (const ModelMetrics& item : allMetrics) {
        const int row = m_evalModelTable->rowCount();
        m_evalModelTable->insertRow(row);
        setTableItem(m_evalModelTable, row, 0, item.modelName);
        setTableItem(m_evalModelTable, row, 1, QStringLiteral("%1%").arg(item.accuracy() * 100.0, 0, 'f', 1));
        setTableItem(m_evalModelTable, row, 2, QStringLiteral("%1%").arg(item.precision() * 100.0, 0, 'f', 1));
        setTableItem(m_evalModelTable, row, 3, QStringLiteral("%1%").arg(item.recall() * 100.0, 0, 'f', 1));
        setTableItem(m_evalModelTable, row, 4, QString::number(item.f1(), 'f', 3),
                     {}, row == 1 ? QStringLiteral("green") : QStringLiteral("blue"));
    }
    finishTableColumns(m_evalModelTable);

    m_confusionTable->setRowCount(2);
    setTableItem(m_confusionTable, 0, 0, QStringLiteral("实际准时"));
    setTableItem(m_confusionTable, 0, 1, QString::number(metrics.trueNegative),
                 {}, QStringLiteral("green"));
    setTableItem(m_confusionTable, 0, 2, QString::number(metrics.falsePositive),
                 {}, QStringLiteral("orange"));
    setTableItem(m_confusionTable, 1, 0, QStringLiteral("实际延期"));
    setTableItem(m_confusionTable, 1, 1, QString::number(metrics.falseNegative),
                 {}, QStringLiteral("red"));
    setTableItem(m_confusionTable, 1, 2, QString::number(metrics.truePositive),
                 {}, QStringLiteral("green"));
    finishTableColumns(m_confusionTable);
}

QString MainWindow::selectedSupplierOrderId() const {
    return m_supplierOrderCombo && m_supplierOrderCombo->currentIndex() >= 0
        ? m_supplierOrderCombo->currentData().toString() : QString();
}

QString MainWindow::selectedQuoteOrderId() const {
    return m_quoteOrderCombo && m_quoteOrderCombo->currentIndex() >= 0
        ? m_quoteOrderCombo->currentData().toString() : QString();
}

QString MainWindow::selectedQuoteId() const {
    return m_quoteTable ? selectedId(m_quoteTable) : QString();
}

QString MainWindow::selectedMilestoneId() const {
    return m_milestoneTable ? selectedId(m_milestoneTable) : QString();
}

QString MainWindow::selectedDeliveryId() const {
    return m_deliveryTable ? selectedId(m_deliveryTable) : QString();
}

namespace {

std::optional<Quotation> quoteDialog(QWidget* parent,
                                     const std::vector<RfqOrder>& orders,
                                     const std::vector<Supplier>& suppliers,
                                     const Quotation* existing,
                                     const QString& preferredOrderId,
                                     const QString& preferredSupplierId = {}) {
    if (orders.empty() || suppliers.empty()) {
        throw ValidationException(QStringLiteral("创建报价前至少需要一个订单和一个供应商。"));
    }
    QDialog dialog(parent);
    dialog.setWindowTitle(existing ? QStringLiteral("编辑供应商报价") : QStringLiteral("录入供应商报价"));
    dialog.setMinimumWidth(540);
    auto* root = new QVBoxLayout(&dialog);
    auto* formWidget = new QWidget;
    auto* form = new QFormLayout(formWidget);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setSpacing(11);
    auto* order = new QComboBox;
    configureCombo(order);
    for (const RfqOrder& item : orders) {
        order->addItem(item.id + QStringLiteral(" · ") + item.title, item.id);
    }
    auto* supplier = new QComboBox;
    configureCombo(supplier);
    for (const Supplier& item : suppliers) {
        supplier->addItem(item.name + QStringLiteral(" · ") + item.category, item.id);
    }
    auto* unitPrice = new QDoubleSpinBox;
    unitPrice->setRange(0.01, 1000000.0);
    unitPrice->setDecimals(2);
    unitPrice->setValue(existing ? existing->unitPrice : 5.0);
    auto* currency = new QComboBox;
    currency->addItems({QStringLiteral("USD"), QStringLiteral("CNY"), QStringLiteral("EUR")});
    currency->setCurrentText(existing ? existing->currency : QStringLiteral("USD"));
    auto* leadDays = new QSpinBox;
    leadDays->setRange(1, 3650);
    leadDays->setValue(existing ? existing->leadDays : 24);
    leadDays->setSuffix(QStringLiteral(" 天"));
    auto* minimum = new QSpinBox;
    minimum->setRange(1, 10000000);
    minimum->setValue(existing ? existing->minQuantity : 300);
    auto* incoterm = new QComboBox;
    incoterm->addItems({QStringLiteral("FOB"), QStringLiteral("CIF"), QStringLiteral("EXW"),
                        QStringLiteral("DAP"), QStringLiteral("DDP")});
    incoterm->setCurrentText(existing ? existing->incoterm : QStringLiteral("FOB"));
    auto* validUntil = new QDateEdit;
    validUntil->setCalendarPopup(true);
    validUntil->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    validUntil->setDate(existing ? existing->validUntil : QDate::currentDate().addDays(14));
    auto* status = new QComboBox;
    status->setEditable(true);
    status->addItems({QStringLiteral("已提交"), QStringLiteral("已中选"),
                      QStringLiteral("未中选"), QStringLiteral("未采用"), QStringLiteral("已撤回")});
    status->setCurrentText(existing ? existing->status : QStringLiteral("已提交"));
    form->addRow(QStringLiteral("关联订单"), order);
    form->addRow(QStringLiteral("供应商"), supplier);
    form->addRow(QStringLiteral("单位报价"), unitPrice);
    form->addRow(QStringLiteral("币种"), currency);
    form->addRow(QStringLiteral("预计交期"), leadDays);
    form->addRow(QStringLiteral("最小起订量"), minimum);
    form->addRow(QStringLiteral("贸易术语"), incoterm);
    form->addRow(QStringLiteral("有效期至"), validUntil);
    form->addRow(QStringLiteral("报价状态"), status);
    root->addWidget(makeFormScroll(formWidget));
    const QString targetOrder = existing ? existing->orderId : preferredOrderId;
    const int orderIndex = order->findData(targetOrder);
    if (orderIndex >= 0) {
        order->setCurrentIndex(orderIndex);
    }
    const int supplierIndex = supplier->findData(
        existing ? existing->supplierId : preferredSupplierId);
    if (supplierIndex >= 0) {
        supplier->setCurrentIndex(supplierIndex);
    }
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("保存报价"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    root->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted) {
        return std::nullopt;
    }
    Quotation result;
    if (existing) {
        result.id = existing->id;
    }
    result.orderId = order->currentData().toString();
    result.supplierId = supplier->currentData().toString();
    result.unitPrice = unitPrice->value();
    result.currency = currency->currentText();
    result.leadDays = leadDays->value();
    result.minQuantity = minimum->value();
    result.incoterm = incoterm->currentText();
    result.validUntil = validUntil->date();
    result.status = status->currentText();
    result.source = existing ? existing->source : QStringLiteral("用户录入");
    result.decisionOwner = existing ? existing->decisionOwner : QString();
    return result;
}

std::optional<Milestone> milestoneDialog(QWidget* parent,
                                         const std::vector<RfqOrder>& orders,
                                         const std::vector<Supplier>& suppliers,
                                         const std::vector<TeamMember>& members,
                                         const Milestone* existing,
                                         const QString& preferredOrderId) {
    if (orders.empty()) {
        throw ValidationException(QStringLiteral("创建里程碑前必须至少有一个订单。"));
    }
    QDialog dialog(parent);
    dialog.setWindowTitle(existing ? QStringLiteral("编辑交付任务") : QStringLiteral("新建交付任务"));
    dialog.setMinimumWidth(680);
    auto* root = new QVBoxLayout(&dialog);
    auto* formWidget = new QWidget;
    auto* form = new QFormLayout(formWidget);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setSpacing(11);
    auto* order = new QComboBox;
    configureCombo(order);
    for (const RfqOrder& item : orders) {
        order->addItem(item.id + QStringLiteral(" · ") + item.title, item.id);
    }
    auto* title = new QLineEdit(existing ? existing->title : QString());
    title->setCursorPosition(0);
    title->setToolTip(title->text());
    QObject::connect(title, &QLineEdit::textChanged, title, &QWidget::setToolTip);
    QObject::connect(order, &QComboBox::currentTextChanged, order, &QWidget::setToolTip);
    order->setToolTip(order->currentText());
    auto* dueDate = new QDateEdit;
    dueDate->setCalendarPopup(true);
    dueDate->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    dueDate->setDate(existing ? existing->dueDate : QDate::currentDate().addDays(10));
    auto* status = new QComboBox;
    status->setEditable(true);
    status->addItems({QStringLiteral("待开始"), QStringLiteral("进行中"), QStringLiteral("已完成"), QStringLiteral("有风险")});
    status->setCurrentText(existing ? existing->status : QStringLiteral("待开始"));
    auto* owner = new QComboBox;
    for (const TeamMember& member : members) {
        if (member.active) {
            owner->addItem(member.name);
        }
    }
    if (existing) {
        owner->setCurrentText(existing->owner);
    }
    auto* partner = new QComboBox;
    partner->setEditable(true);
    partner->addItem(QStringLiteral("无"));
    for (const Supplier& supplier : suppliers) {
        partner->addItem(supplier.name);
    }
    partner->addItem(QStringLiteral("示例检测机构"));
    partner->addItem(QStringLiteral("示例国际货代"));
    partner->setCurrentText(existing ? existing->partner : QStringLiteral("无"));
    form->addRow(QStringLiteral("所属项目"), order);
    form->addRow(QStringLiteral("任务 / 节点名称"), title);
    form->addRow(QStringLiteral("计划日期"), dueDate);
    form->addRow(QStringLiteral("状态"), status);
    owner->setToolTip(QStringLiteral("仅可选择已启用的团队成员"));
    form->addRow(QStringLiteral("任务负责人"), owner);
    form->addRow(QStringLiteral("外部协作方（可选）"), partner);
    root->addWidget(makeFormScroll(formWidget));
    const int targetIndex = order->findData(existing ? existing->orderId : preferredOrderId);
    if (targetIndex >= 0) {
        order->setCurrentIndex(targetIndex);
    }
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("保存任务"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    root->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted) {
        return std::nullopt;
    }
    Milestone result;
    if (existing) {
        result.id = existing->id;
    }
    result.orderId = order->currentData().toString();
    result.title = title->text();
    result.dueDate = dueDate->date();
    result.status = status->currentText();
    result.owner = owner->currentText();
    result.partner = partner->currentText() == QStringLiteral("无")
        ? QString() : partner->currentText();
    result.source = existing ? existing->source : QStringLiteral("人工创建");
    return result;
}

} // namespace

void MainWindow::createOrder() {
    try {
        const auto order = orderDialog(this, nullptr, m_service.teamMembers());
        if (!order) {
            return;
        }
        m_activeProjectId = m_service.addOrder(*order);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("新建订单"), error);
    }
}

QString MainWindow::choosePendingInquiryForAi() {
    QStringList labels;
    QStringList ids;
    for (const RfqOrder& order : m_service.orders()) {
        labels << QStringLiteral("%1｜%2｜%3｜%4｜%5｜负责人：%6")
                      .arg(order.status, order.id, order.projectType,
                           order.title, order.buyer, order.owner);
        ids << order.id;
    }
    if (labels.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("选择待立项询盘"),
                                 QStringLiteral("当前没有可以选择并建立对话的项目。"));
        return {};
    }
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("选择待立项询盘"));
    dialog.setMinimumWidth(720);
    dialog.setMinimumHeight(460);
    auto* layout = new QVBoxLayout(&dialog);
    auto* label = new QLabel(QStringLiteral("滚动选择要建立新对话的项目："));
    auto* list = new QListWidget;
    list->addItems(labels);
    list->setSelectionMode(QAbstractItemView::SingleSelection);
    list->setMinimumHeight(300);
    list->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    list->setAlternatingRowColors(true);
    list->setStyleSheet(QStringLiteral(
        "QListWidget {"
        "  background:#ffffff; alternate-background-color:#f5f8fc;"
        "  color:#1d2f49; border:1px solid #cfdbe9; border-radius:8px;"
        "  outline:none; padding:4px; font-size:14px;"
        "}"
        "QListWidget::item { min-height:40px; padding:7px 10px;"
        "  border-bottom:1px solid #e6edf5; color:#1d2f49;"
        "}"
        "QListWidget::item:hover { background:#eef4ff; color:#16365f; }"
        "QListWidget::item:selected {"
        "  background:#dbe9ff; color:#12345f; border:1px solid #8db5ee;"
        "  border-radius:5px; font-weight:700;"
        "}"
        "QScrollBar:vertical { width:10px; background:#edf2f7; }"
        "QScrollBar::handle:vertical { background:#aabed5; border-radius:5px; min-height:32px; }"));
    const int activeIndex = ids.indexOf(m_activeProjectId);
    list->setCurrentRow(activeIndex >= 0 ? activeIndex : 0);
    layout->addWidget(label);
    layout->addWidget(list, 1);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("选择并创建对话"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QObject::connect(list, &QListWidget::itemDoubleClicked, &dialog,
                     [&dialog](QListWidgetItem*) { dialog.accept(); });
    layout->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted) {
        return {};
    }
    const int index = list->currentRow();
    if (index < 0 || index >= ids.size()) {
        return {};
    }
    m_activeProjectId = ids.at(index);
    return m_activeProjectId;
}

void MainWindow::confirmSelectedInquiry() {
    const QString id = selectedId(m_orderTable);
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("确认询盘"),
                                 QStringLiteral("请先选择一条待确认询盘。"));
        return;
    }
    try {
        RfqOrder inquiry = m_service.requireOrder(id);
        if (inquiry.status != QStringLiteral("待确认询盘")) {
            QMessageBox::information(this, QStringLiteral("确认询盘"),
                                     QStringLiteral("当前选择不是“待确认询盘”，无需重复立项。"));
            return;
        }
        if (inquiry.aiAssessment != QStringLiteral("建议接")) {
            QMessageBox::information(
                this, QStringLiteral("请先完成 AI 可接性分析"),
                inquiry.aiAssessment.isEmpty()
                    ? QStringLiteral("请先点击“AI 分析是否可接”。")
                    : QStringLiteral("当前 AI 结论为“%1”：%2。请补充信息并重新分析。")
                          .arg(inquiry.aiAssessment, inquiry.aiAssessmentReason));
            return;
        }
        if (QMessageBox::question(
                this, QStringLiteral("确认转为正式项目"),
                QStringLiteral("确认客户“%1”的询盘有效，并转为客户询盘型出口项目吗？\n"
                               "确认后可进入 AI 行动规划、供应商与采购、报价与成本。")
                    .arg(inquiry.buyer),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
            return;
        }
        inquiry.status = QStringLiteral("项目立项");
        m_service.updateOrder(inquiry);
        m_activeProjectId = inquiry.id;
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("确认询盘并立项"), error);
    }
}

void MainWindow::analyzeSelectedInquiryWithAi() {
    const QString id = selectedId(m_orderTable);
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("AI 分析询盘"),
                                 QStringLiteral("请先选择一条待确认询盘。"));
        return;
    }
    try {
        const RfqOrder& inquiry = m_service.requireOrder(id);
        if (inquiry.status != QStringLiteral("待确认询盘")) {
            QMessageBox::information(this, QStringLiteral("AI 分析询盘"),
                                     QStringLiteral("只有待确认询盘需要进行可接性分析。"));
            return;
        }
        m_activeProjectId = id;
        navigate(2);
        if (m_navigationGroup && m_navigationGroup->button(2)) {
            m_navigationGroup->button(2)->setChecked(true);
        }
        m_expertWorkspace->analyzeInquiry(id);
    } catch (const std::exception& error) {
        showError(QStringLiteral("AI 分析询盘"), error);
    }
}

void MainWindow::chooseInquiryOwner() {
    const QString id = selectedId(m_orderTable);
    if (id.isEmpty()) {
        return;
    }
    try {
        RfqOrder inquiry = m_service.requireOrder(id);
        if (inquiry.status != QStringLiteral("待确认询盘")) {
            return;
        }
        QStringList names;
        for (const TeamMember& member : m_service.teamMembers()) {
            if (member.active) {
                names << member.name + QStringLiteral(" · ") + member.role;
            }
        }
        bool accepted = false;
        const QString selected = QInputDialog::getItem(
            this, QStringLiteral("选择立项负责人"),
            QStringLiteral("只有启用状态的内部团队成员可以被选为立项负责人："),
            names, 0, false, &accepted);
        if (!accepted) {
            return;
        }
        const int index = names.indexOf(selected);
        if (index < 0) {
            return;
        }
        int activeIndex = 0;
        for (const TeamMember& member : m_service.teamMembers()) {
            if (!member.active) {
                continue;
            }
            if (activeIndex == index) {
                inquiry.owner = member.name;
                break;
            }
            ++activeIndex;
        }
        m_service.updateOrder(inquiry);
        refreshOrders();
        for (int row = 0; row < m_orderTable->rowCount(); ++row) {
            const QTableWidgetItem* item = m_orderTable->item(row, 0);
            if (item && item->data(Qt::UserRole).toString() == id) {
                m_orderTable->setCurrentCell(row, 0);
                break;
            }
        }
        refreshInquiryDetail(id);
    } catch (const std::exception& error) {
        showError(QStringLiteral("选择立项负责人"), error);
    }
}

void MainWindow::openSelectedProjectDelivery() {
    const QString id = selectedId(m_orderTable);
    if (id.isEmpty()) {
        return;
    }
    try {
        const RfqOrder& order = m_service.requireOrder(id);
        if (isPendingInquiry(order)) {
            showPendingInquiryBlocked(this, order, QStringLiteral("“交付与追踪”"));
            return;
        }
    } catch (const CraftFlowException& error) {
        showError(QStringLiteral("打开交付与追踪"), error);
        return;
    }
    m_activeProjectId = id;
    navigate(4);
    if (m_navigationGroup && m_navigationGroup->button(4)) {
        m_navigationGroup->button(4)->setChecked(true);
    }
}

void MainWindow::editSelectedOrder() {
    const QString id = selectedId(m_orderTable);
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("编辑订单"), QStringLiteral("请先选择一条订单。"));
        return;
    }
    try {
        const RfqOrder current = m_service.requireOrder(id);
        const auto edited = orderDialog(this, &current, m_service.teamMembers());
        if (!edited) {
            return;
        }
        m_service.updateOrder(*edited);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("修改订单"), error);
    }
}

void MainWindow::deleteSelectedOrder() {
    const QString id = selectedId(m_orderTable);
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("删除订单"), QStringLiteral("请先选择一条订单。"));
        return;
    }
    if (QMessageBox::warning(this, QStringLiteral("确认删除"),
            QStringLiteral("删除订单 %1 会同时删除它的报价和交付里程碑。此操作会覆盖数据文件，确定继续吗？").arg(id),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    try {
        m_service.removeOrder(id);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("删除订单"), error);
    }
}

void MainWindow::createSupplier() {
    try {
        const auto supplier = supplierDialog(this, nullptr);
        if (!supplier) {
            return;
        }
        m_service.addSupplier(*supplier);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("新建供应商"), error);
    }
}

void MainWindow::editSelectedSupplier() {
    const QString id = selectedId(m_supplierTable);
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("编辑供应商"), QStringLiteral("请先选择一家供应商。"));
        return;
    }
    try {
        const Supplier current = m_service.requireSupplier(id);
        const auto edited = supplierDialog(this, &current);
        if (!edited) {
            return;
        }
        m_service.updateSupplier(*edited);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("修改供应商"), error);
    }
}

void MainWindow::deleteSelectedSupplier() {
    const QString id = selectedId(m_supplierTable);
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("删除供应商"), QStringLiteral("请先选择一家供应商。"));
        return;
    }
    if (QMessageBox::warning(this, QStringLiteral("确认删除"),
            QStringLiteral("确定删除供应商 %1 吗？如果它已有报价记录，系统会拒绝删除以保护数据关联。").arg(id),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    try {
        m_service.removeSupplier(id);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("删除供应商"), error);
    }
}

void MainWindow::showSelectedSupplierDetails() {
    const QString id = selectedId(m_supplierTable);
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("供应商详情"), QStringLiteral("请先选择一家供应商。"));
        return;
    }
    try {
        const Supplier& supplier = m_service.requireSupplier(id);
        QString projectFit = QStringLiteral("尚未选择项目");
        const QString orderId = selectedSupplierOrderId();
        if (!orderId.isEmpty()) {
            const auto recommendations = m_service.recommendSuppliers(
                m_service.requireOrder(orderId));
            const auto it = std::find_if(recommendations.cbegin(), recommendations.cend(),
                                         [&id](const SupplierRecommendation& item) {
                                             return item.supplier->id == id;
                                         });
            if (it != recommendations.cend()) {
                projectFit = QStringLiteral("当前项目匹配分 %1：%2")
                                 .arg(it->score, 0, 'f', 1)
                                 .arg(it->reasons.join(QStringLiteral("；")));
            }
        }
        const int quoteCount = static_cast<int>(std::count_if(
            m_service.quotes().cbegin(), m_service.quotes().cend(),
            [&id](const Quotation& quote) { return quote.supplierId == id; }));
        const QString historyText = supplier.historyOrders > 0
            ? QStringLiteral("%1%（%2 / %3 单）")
                  .arg(supplier.onTimeRate * 100.0, 0, 'f', 1)
                  .arg(supplier.onTimeOrders).arg(supplier.historyOrders)
            : QStringLiteral("暂无历史履约记录（0 单）");
        QDialog dialog(this);
        dialog.setWindowTitle(QStringLiteral("供应商详情 · %1").arg(supplier.name));
        dialog.resize(700, 620);
        auto* dialogLayout = new QVBoxLayout(&dialog);
        auto* browser = new QTextBrowser;
        browser->setOpenExternalLinks(false);
        browser->setHtml(QStringLiteral(
            "<h2 style='margin-bottom:4px'>%1</h2>"
            "<p style='color:#73849c;margin-top:0'>供应商编号 · %2</p>"
            "<h3>基本信息</h3>"
            "<table cellspacing='8'><tr><td><b>国家</b></td><td>%3</td>"
            "<td><b>主营品类</b></td><td>%4</td></tr>"
            "<tr><td><b>最小起订量</b></td><td>%5 件</td>"
            "<td><b>常规交期</b></td><td>%6 天</td></tr>"
            "<tr><td><b>历史准时交付率</b></td><td>%7</td>"
            "<td><b>平均响应</b></td><td>%8 小时</td></tr></table>"
            "<h3>资质与记录</h3>"
            "<p><b>认证文本</b><br>%9</p>"
            "<p><b>历史报价</b> · %10 条　　<b>数据来源</b> · %11</p>"
            "<p><b>资料状态</b> · %12</p>"
            "<h3>当前项目匹配</h3><p>%13</p>"
            "<p style='color:#73849c'>匹配分由品类能力、起订量、历史准时率、交期、响应速度和资料核验构成。"
            "认证及履约记录仍需结合原始材料核实，课程模拟数据不代表真实供应商背书。</p>")
            .arg(supplier.name.toHtmlEscaped(), supplier.id.toHtmlEscaped(),
                 supplier.country.toHtmlEscaped(), supplier.category.toHtmlEscaped())
            .arg(supplier.minQuantity).arg(supplier.leadDays)
            .arg(historyText.toHtmlEscaped()).arg(supplier.responseHours)
            .arg(supplier.certification.toHtmlEscaped(), QString::number(quoteCount),
                 supplier.source.toHtmlEscaped(),
                 supplier.verified ? QStringLiteral("已核验标记") : QStringLiteral("待核验"),
                 projectFit.toHtmlEscaped()));
        dialogLayout->addWidget(browser, 1);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
        buttons->button(QDialogButtonBox::Close)->setText(QStringLiteral("关闭"));
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::accept);
        dialogLayout->addWidget(buttons);
        dialog.exec();
    } catch (const std::exception& error) {
        showError(QStringLiteral("查看供应商详情"), error);
    }
}

void MainWindow::createQuote() {
    try {
        const auto quote = quoteDialog(this, establishedOrders(m_service), m_service.suppliers(), nullptr,
                                       selectedQuoteOrderId(), m_selectedCandidateSupplierId);
        if (!quote) {
            return;
        }
        m_service.addQuote(*quote);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("录入报价"), error);
    }
}

void MainWindow::editSelectedQuote() {
    const QString id = selectedQuoteId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("编辑报价"), QStringLiteral("请先选择一条报价。"));
        return;
    }
    try {
        const auto it = std::find_if(m_service.quotes().cbegin(), m_service.quotes().cend(),
                                     [&id](const Quotation& quote) { return quote.id == id; });
        if (it == m_service.quotes().cend()) {
            throw ValidationException(QStringLiteral("选择的报价已经不存在。"));
        }
        const Quotation current = *it;
        const auto edited = quoteDialog(this, establishedOrders(m_service), m_service.suppliers(),
                                        &current, current.orderId);
        if (!edited) {
            return;
        }
        m_service.updateQuote(*edited);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("修改报价"), error);
    }
}

void MainWindow::deleteSelectedQuote() {
    const QString id = selectedQuoteId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("删除报价"), QStringLiteral("请先选择一条报价。"));
        return;
    }
    if (QMessageBox::warning(this, QStringLiteral("确认删除"), QStringLiteral("确定删除报价 %1 吗？").arg(id),
                             QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    try {
        m_service.removeQuote(id);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("删除报价"), error);
    }
}

QString MainWindow::chooseProcurementDecisionOwner() {
    QStringList labels;
    QStringList names;
    for (const TeamMember& member : m_service.teamMembers()) {
        if (member.active) {
            labels << member.name + QStringLiteral(" · ") + member.role;
            names << member.name;
        }
    }
    if (labels.isEmpty()) {
        return {};
    }
    bool accepted = false;
    const QString selected = QInputDialog::getItem(
        this, QStringLiteral("选择采购流程负责人"),
        QStringLiteral("采用或不采用供应商报价前，必须由一名内部流程负责人确认："),
        labels, 0, false, &accepted);
    if (!accepted) {
        return {};
    }
    const int index = labels.indexOf(selected);
    return index >= 0 && index < names.size() ? names.at(index) : QString();
}

void MainWindow::markSelectedQuoteWon() {
    const QString id = selectedQuoteId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("确认中选"), QStringLiteral("请先选择一条报价。"));
        return;
    }
    const QString owner = chooseProcurementDecisionOwner();
    if (owner.isEmpty()) {
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("确认中选供应商"),
            QStringLiteral("流程负责人 %1 确认采用报价 %2 吗？\n"
                           "同一订单的其他有效报价会标记为未中选，项目进入生产中。").arg(owner, id),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    try {
        m_service.markQuoteWon(id, owner);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("确认中选报价"), error);
    }
}

void MainWindow::rejectSelectedQuote() {
    const QString id = selectedQuoteId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("不采用报价"),
                                 QStringLiteral("请先选择一条供应商报价。"));
        return;
    }
    const QString owner = chooseProcurementDecisionOwner();
    if (owner.isEmpty()) {
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("确认不采用"),
            QStringLiteral("流程负责人 %1 确认不采用报价 %2 吗？").arg(owner, id),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    try {
        m_service.rejectQuote(id, owner);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("不采用供应商报价"), error);
    }
}

void MainWindow::createMilestone() {
    try {
        const auto milestone = milestoneDialog(this, establishedOrders(m_service), m_service.suppliers(), m_service.teamMembers(),
                                               nullptr, selectedQuoteOrderId());
        if (!milestone) {
            return;
        }
        m_service.addMilestone(*milestone);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("新建里程碑"), error);
    }
}

void MainWindow::editSelectedMilestone() {
    const QString id = selectedMilestoneId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("编辑里程碑"), QStringLiteral("请先选择一个交付节点。"));
        return;
    }
    try {
        const auto it = std::find_if(m_service.milestones().cbegin(), m_service.milestones().cend(),
                                     [&id](const Milestone& item) { return item.id == id; });
        if (it == m_service.milestones().cend()) {
            throw ValidationException(QStringLiteral("选择的里程碑已经不存在。"));
        }
        const Milestone current = *it;
        const auto edited = milestoneDialog(this, establishedOrders(m_service), m_service.suppliers(), m_service.teamMembers(),
                                            &current, current.orderId);
        if (!edited) {
            return;
        }
        m_service.updateMilestone(*edited);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("修改里程碑"), error);
    }
}

void MainWindow::completeSelectedMilestone() {
    const QString id = selectedMilestoneId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("完成里程碑"), QStringLiteral("请先选择一个交付节点。"));
        return;
    }
    try {
        const auto it = std::find_if(m_service.milestones().cbegin(), m_service.milestones().cend(),
                                     [&id](const Milestone& item) { return item.id == id; });
        if (it == m_service.milestones().cend()) {
            throw ValidationException(QStringLiteral("选择的里程碑已经不存在。"));
        }
        if (it->status == QStringLiteral("已完成")) {
            QMessageBox::information(this, QStringLiteral("任务已完成"),
                                     QStringLiteral("“%1”已经标记为完成，无需重复操作。").arg(it->title));
            return;
        }
        Milestone updated = *it;
        updated.status = QStringLiteral("已完成");
        m_service.updateMilestone(updated);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("完成里程碑"), error);
    }
}

void MainWindow::deleteSelectedMilestone() {
    const QString id = selectedMilestoneId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("删除里程碑"), QStringLiteral("请先选择一个交付节点。"));
        return;
    }
    if (QMessageBox::warning(this, QStringLiteral("确认删除"), QStringLiteral("确定删除该交付里程碑吗？"),
                             QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    try {
        m_service.removeMilestone(id);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("删除里程碑"), error);
    }
}

void MainWindow::createDeliveryTask() {
    try {
        if (!m_activeProjectId.isEmpty()) {
            const RfqOrder& order = m_service.requireOrder(m_activeProjectId);
            if (isPendingInquiry(order)) {
                showPendingInquiryBlocked(this, order, QStringLiteral("“交付与追踪”"));
                return;
            }
        }
        const auto milestone = milestoneDialog(this, establishedOrders(m_service), m_service.suppliers(), m_service.teamMembers(),
                                               nullptr, m_activeProjectId);
        if (!milestone) {
            return;
        }
        m_service.addMilestone(*milestone);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("新建项目任务"), error);
    }
}

void MainWindow::editSelectedDeliveryTask() {
    const QString id = selectedDeliveryId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("编辑任务"), QStringLiteral("请先选择一个任务。"));
        return;
    }
    if (id.startsWith(QStringLiteral("SUMMARY-"))) {
        QMessageBox::information(this, QStringLiteral("汇总行"),
                                 QStringLiteral("“项目立项”和“供应商与采购”是汇总显示行，请在对应业务页面修改。"));
        return;
    }
    try {
        const auto it = std::find_if(m_service.milestones().cbegin(), m_service.milestones().cend(),
                                     [&id](const Milestone& item) { return item.id == id; });
        if (it == m_service.milestones().cend()) {
            throw ValidationException(QStringLiteral("任务已经不存在。"));
        }
        const Milestone current = *it;
        const auto edited = milestoneDialog(this, establishedOrders(m_service), m_service.suppliers(), m_service.teamMembers(),
                                            &current, current.orderId);
        if (!edited) return;
        m_service.updateMilestone(*edited);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("编辑项目任务"), error);
    }
}

void MainWindow::completeSelectedDeliveryTask() {
    const QString id = selectedDeliveryId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("完成任务"), QStringLiteral("请先选择一个任务。"));
        return;
    }
    if (id.startsWith(QStringLiteral("SUMMARY-"))) {
        QMessageBox::information(this, QStringLiteral("汇总行"),
                                 QStringLiteral("汇总行不能直接标记完成。"));
        return;
    }
    try {
        const auto it = std::find_if(m_service.milestones().cbegin(), m_service.milestones().cend(),
                                     [&id](const Milestone& item) { return item.id == id; });
        if (it == m_service.milestones().cend()) {
            throw ValidationException(QStringLiteral("任务已经不存在。"));
        }
        if (it->status == QStringLiteral("已完成")) {
            QMessageBox::information(
                this, QStringLiteral("任务已完成"),
                QStringLiteral("“%1”已经标记为完成，无需重复操作。").arg(it->title));
            return;
        }
        Milestone updated = *it;
        updated.status = QStringLiteral("已完成");
        m_service.updateMilestone(updated);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("完成项目任务"), error);
    }
}

void MainWindow::markSelectedDeliveryTaskIncomplete() {
    const QString id = selectedDeliveryId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("标记未完成"),
                                 QStringLiteral("请先选择一个任务。"));
        return;
    }
    if (id.startsWith(QStringLiteral("SUMMARY-"))) {
        QMessageBox::information(this, QStringLiteral("汇总行"),
                                 QStringLiteral("汇总行不能直接标记未完成。"));
        return;
    }
    try {
        const auto it = std::find_if(m_service.milestones().cbegin(), m_service.milestones().cend(),
                                     [&id](const Milestone& item) { return item.id == id; });
        if (it == m_service.milestones().cend()) {
            throw ValidationException(QStringLiteral("任务已经不存在。"));
        }
        Milestone updated = *it;
        updated.status = QStringLiteral("进行中");
        m_service.updateMilestone(updated);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("标记任务未完成"), error);
    }
}

void MainWindow::moveSelectedDeliveryTask(int delta) {
    const QString id = selectedDeliveryId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("调整任务顺序"),
                                 QStringLiteral("请先选择一个明细任务。"));
        return;
    }
    if (id.startsWith(QStringLiteral("SUMMARY-"))) {
        QMessageBox::information(this, QStringLiteral("调整任务顺序"),
                                 QStringLiteral("项目立项和供应商与采购是固定必经阶段，始终位于任务表最前面，不能移动。"));
        return;
    }
    try {
        m_service.moveMilestone(id, delta);
        refreshAll();
        for (int row = 0; row < m_deliveryTable->rowCount(); ++row) {
            const QTableWidgetItem* item = m_deliveryTable->item(row, 0);
            if (item && item->data(Qt::UserRole).toString() == id) {
                m_deliveryTable->setCurrentCell(row, 0);
                break;
            }
        }
    } catch (const std::exception& error) {
        showError(QStringLiteral("调整任务顺序"), error);
    }
}

void MainWindow::deleteSelectedDeliveryTask() {
    const QString id = selectedDeliveryId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("删除任务"), QStringLiteral("请先选择一个任务。"));
        return;
    }
    if (id.startsWith(QStringLiteral("SUMMARY-"))) {
        QMessageBox::information(this, QStringLiteral("汇总行"),
                                 QStringLiteral("汇总行不能删除。"));
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("删除任务"), QStringLiteral("确定删除当前任务吗？"),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    try {
        m_service.removeMilestone(id);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("删除项目任务"), error);
    }
}

void MainWindow::editActiveProjectFromDelivery() {
    if (m_activeProjectId.isEmpty()) {
        return;
    }
    try {
        const RfqOrder current = m_service.requireOrder(m_activeProjectId);
        if (isPendingInquiry(current)) {
            showPendingInquiryBlocked(this, current, QStringLiteral("“交付与追踪”"));
            return;
        }
        const auto edited = orderDialog(this, &current, m_service.teamMembers());
        if (!edited) return;
        m_service.updateOrder(*edited);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("编辑当前出口项目"), error);
    }
}

void MainWindow::completeActiveProject() {
    if (m_activeProjectId.isEmpty()) {
        return;
    }
    try {
        RfqOrder project = m_service.requireOrder(m_activeProjectId);
        if (isPendingInquiry(project)) {
            showPendingInquiryBlocked(this, project, QStringLiteral("确认项目完成"));
            return;
        }
        if (project.status == QStringLiteral("已完成")) {
            QMessageBox::information(
                this, QStringLiteral("项目已完成"),
                QStringLiteral("“%1”已经标记为已完成，无需重复确认。").arg(project.title));
            return;
        }
        const int pending = static_cast<int>(std::count_if(
            m_service.milestones().cbegin(), m_service.milestones().cend(),
            [this](const Milestone& item) {
                return item.orderId == m_activeProjectId && item.status != QStringLiteral("已完成");
            }));
        if (pending > 0 && QMessageBox::warning(
                this, QStringLiteral("仍有未完成任务"),
                QStringLiteral("当前还有 %1 个任务未完成。仍要把项目标记为已完成吗？").arg(pending),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
            return;
        }
        const QString completedTitle = project.title;
        const QString completedId = project.id;
        project.status = QStringLiteral("已完成");
        m_service.updateOrder(project);
        refreshAll();
        QMessageBox::information(
            this, QStringLiteral("项目已完成"),
            QStringLiteral("“%1”（%2）已标记为已完成，项目状态和交付信息已保存。")
                .arg(completedTitle, completedId));
    } catch (const std::exception& error) {
        showError(QStringLiteral("确认项目完成"), error);
    }
}

void MainWindow::runBuiltInEvaluation() {
    try {
        m_trainingPath = QDir(m_service.dataDirectory()).filePath(QStringLiteral("risk_training.csv"));
        runEvaluation(m_trainingPath);
    } catch (const std::exception& error) {
        showError(QStringLiteral("运行内置模型评测"), error);
    }
}

void MainWindow::runMonthlySimulation() {
    try {
        const SimulationReport report = SimulationService::runOneMonth(m_service);
        if (!report.primaryProjectId.isEmpty()) {
            m_activeProjectId = report.primaryProjectId;
        }
        refreshAll();
        QMessageBox::information(
            this, QStringLiteral("月度模拟完成"),
            QStringLiteral("批次：%1\n\n"
                           "清理旧模拟项目：%2 个\n"
                           "新询盘：%3 条\n"
                           "完成 AI 可接性分析：%4 条\n"
                           "确认立项：%5 个\n"
                           "形成正式报价：%6 条\n"
                           "生成交付任务：%7 项\n"
                           "记录团队工作：%8 条\n\n"
                           "可在“团队与负责人”中点击成员，查看本月具体工作记录。")
                .arg(report.batchId).arg(report.replacedProjects)
                .arg(report.newInquiries).arg(report.analyzedInquiries)
                .arg(report.confirmedProjects).arg(report.quotations)
                .arg(report.tasks).arg(report.activities));
    } catch (const std::exception& error) {
        showError(QStringLiteral("运行月度系统模拟"), error);
    }
}

void MainWindow::importEvaluationData() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("选择带标签 CSV 数据"), QString(),
        QStringLiteral("CraftFlow 数据文件 (*.csv);;所有文件 (*.*)"));
    if (path.isEmpty()) {
        return;
    }
    try {
        m_trainingPath = QFileInfo(path).absoluteFilePath();
        runEvaluation(m_trainingPath);
    } catch (const std::exception& error) {
        showError(QStringLiteral("导入并评测数据"), error);
    }
}

void MainWindow::runEvaluation(const QString& path) {
    const auto records = m_service.loadTrainingRecords(path);
    m_lastReport = m_service.evaluate(records, m_bayesModel);
    m_hasReport = true;
    refreshEvaluation();
    refreshQuotes();
    QMessageBox::information(this, QStringLiteral("模型评测完成"),
        QStringLiteral("已完成训练与独立测试集评测。\n朴素贝叶斯准确率：%1%\n现在可在“报价与协同”页选择朴素贝叶斯模型。")
            .arg(m_lastReport.bayesMetrics.accuracy() * 100.0, 0, 'f', 1));
}

void MainWindow::validateStoredData() {
    try {
        m_service.validateData();
        QMessageBox::information(this, QStringLiteral("本地数据检查通过"),
            QStringLiteral("这项功能不是业务操作，而是检查本地 CSV 文件有没有损坏："
                           "订单、供应商、报价、交付节点、团队成员、专家会话和聊天消息之间的引用关系是否完整，"
                           "以及日期、数量、币种和编号是否合法。\n\n当前所有本地数据均通过检查。\n数据目录：%1")
                .arg(QDir::toNativeSeparators(m_service.dataDirectory())));
    } catch (const std::exception& error) {
        showError(QStringLiteral("检查本地数据是否完整"), error);
    }
}

void MainWindow::openStorageDirectory() {
    const QUrl url = QUrl::fromLocalFile(m_service.dataDirectory());
    if (!QDesktopServices::openUrl(url)) {
        QMessageBox::warning(this, QStringLiteral("打开数据目录"), QStringLiteral("系统无法打开目录：%1").arg(m_service.dataDirectory()));
    }
}

void MainWindow::showError(const QString& operation, const std::exception& error) {
    QString detail = QString::fromUtf8(error.what());
    QString context;
    if (const auto* craftError = dynamic_cast<const CraftFlowException*>(&error)) {
        detail = craftError->userMessage();
        context = craftError->context();
    }
    const QString message = context.isEmpty()
        ? QStringLiteral("%1失败：\n%2").arg(operation, detail)
        : QStringLiteral("%1失败：\n%2\n\n位置：%3").arg(operation, detail, context);
    QMessageBox::critical(this, operation, message);
}

} // namespace craftflow::ui



