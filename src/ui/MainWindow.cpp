#include "ui/MainWindow.h"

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
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QSplitter>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>

namespace craftflow::ui {
namespace {

QString pageStyles() {
    return QStringLiteral(R"QSS(
        * { font-family: "Microsoft YaHei UI", "Segoe UI"; font-size: 13px; color: #1c2d48; }
        QMainWindow, QWidget#root { background: #f3f6fb; }
        QFrame#sidebar { background: #0d1b31; border: none; }
        QLabel#brand { color: #ffffff; font-size: 21px; font-weight: 800; letter-spacing: 1px; }
        QLabel#brandSub { color: #7184a4; font-size: 10px; font-weight: 700; letter-spacing: 1px; }
        QPushButton#navButton {
            color: #93a4bf; background: transparent; border: none; border-radius: 10px;
            text-align: left; padding: 12px 15px; font-size: 14px; font-weight: 600;
        }
        QPushButton#navButton:hover { background: #142742; color: #dce8ff; }
        QPushButton#navButton:checked { background: #1a365e; color: #ffffff; border-left: 3px solid #ff7a45; }
        QLabel#storageLabel { color: #7890ae; background: #10233e; border-radius: 10px; padding: 10px; }
        QWidget#topbar { background: #ffffff; border-bottom: 1px solid #e7edf5; }
        QLabel#pageTitle { color: #10233f; font-size: 25px; font-weight: 800; }
        QLabel#pageSubtitle { color: #7d8da5; font-size: 12px; }
        QFrame#card, QFrame#statCard {
            background: #ffffff; border: 1px solid #e3eaf3; border-radius: 14px;
        }
        QFrame#introBanner {
            background: #eaf1ff; border: 1px solid #cfdef8; border-radius: 12px;
        }
        QLabel#introTitle { color: #173861; font-size: 14px; font-weight: 750; }
        QLabel#introBody { color: #536b8c; font-size: 12px; }
        QLabel#statTitle { color: #75859d; font-size: 12px; font-weight: 600; }
        QLabel#statValue { font-size: 30px; font-weight: 800; }
        QLabel#statHint { color: #8997aa; font-size: 11px; }
        QLabel#sectionTitle { color: #162c4c; font-size: 16px; font-weight: 750; }
        QLabel#muted { color: #7b8ca5; }
        QPushButton {
            border: 1px solid #dbe4ef; border-radius: 8px; background: #ffffff;
            color: #30445f; padding: 8px 14px; font-weight: 600;
        }
        QPushButton:hover { background: #f4f7fc; border-color: #bccbdb; }
        QPushButton[role="primary"] { background: #2f6fed; color: white; border-color: #2f6fed; }
        QPushButton[role="primary"]:hover { background: #245ed1; }
        QPushButton[role="primary"]:focus, QPushButton[role="primary"]:pressed {
            background: #245ed1; color: white; border-color: #245ed1;
        }
        QPushButton[role="accent"] { background: #ff7a45; color: white; border-color: #ff7a45; }
        QPushButton[role="accent"]:hover { background: #e96534; }
        QPushButton[role="accent"]:focus, QPushButton[role="accent"]:pressed {
            background: #e96534; color: white; border-color: #e96534;
        }
        QPushButton[role="danger"] { color: #c43e3e; }
        QPushButton:disabled { color: #9eabbc; background: #f1f4f8; border-color: #e4e9f0; }
        QLineEdit, QComboBox, QDateEdit, QSpinBox, QDoubleSpinBox, QTextEdit {
            background: #fbfcfe; border: 1px solid #dbe4ef; border-radius: 8px;
            padding: 7px 9px; selection-background-color: #2f6fed;
        }
        QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QSpinBox:focus,
        QDoubleSpinBox:focus, QTextEdit:focus { border: 1px solid #2f6fed; background: #ffffff; }
        QComboBox::drop-down, QDateEdit::drop-down { border: none; width: 28px; }
        QComboBox QAbstractItemView { background: white; border: 1px solid #dbe4ef; outline: none; }
        QTableWidget {
            background: #ffffff; alternate-background-color: #f8fafd; border: none;
            gridline-color: transparent; selection-background-color: #e9f0ff;
            selection-color: #193b72; outline: none;
        }
        QTableWidget::item { padding: 8px; border-bottom: 1px solid #edf1f6; }
        QHeaderView { background: #f4f7fb; }
        QHeaderView::section {
            background: #f4f7fb; color: #63758f; border: none; border-bottom: 1px solid #e2e9f2;
            padding: 9px; font-weight: 700;
        }
        QScrollBar:vertical { width: 9px; background: #eef2f7; }
        QScrollBar::handle:vertical { background: #c8d3e1; border-radius: 4px; min-height: 30px; }
        QScrollBar:horizontal { height: 9px; background: #eef2f7; }
        QScrollBar::handle:horizontal { background: #c8d3e1; border-radius: 4px; min-width: 30px; }
        QScrollBar::add-line, QScrollBar::sub-line { height: 0; }
        QScrollArea { background: #f3f6fb; border: none; }
        QWidget#evalViewport { background: #f3f6fb; }
        QWidget#pageCanvas { background: #f3f6fb; }
        QDialog { background: #f5f7fb; }
        QGroupBox { font-weight: 700; border: 1px solid #dfe7f0; border-radius: 10px; margin-top: 12px; padding-top: 12px; }
        QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; }
        QMenuBar { background: #ffffff; color: #314560; border-bottom: 1px solid #e5ebf3; }
        QMenuBar::item:selected { background: #edf3fb; }
        QMenu { background: #ffffff; border: 1px solid #dce5ef; padding: 6px; }
        QMenu::item { padding: 8px 28px 8px 12px; border-radius: 5px; }
        QMenu::item:selected { background: #edf3fb; }
    )QSS");
}

QFrame* makeCard(QWidget* parent = nullptr) {
    auto* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("card"));
    return card;
}

QFrame* makePageIntro(const QString& title, const QString& body, QWidget* parent = nullptr) {
    auto* banner = new QFrame(parent);
    banner->setObjectName(QStringLiteral("introBanner"));
    auto* layout = new QHBoxLayout(banner);
    layout->setContentsMargins(16, 10, 16, 10);
    auto* marker = new QLabel(QStringLiteral("说明"));
    marker->setAlignment(Qt::AlignCenter);
    marker->setStyleSheet(QStringLiteral(
        "background:#2f6fed;color:white;border-radius:9px;padding:4px 9px;font-weight:750;"));
    auto* textLayout = new QVBoxLayout;
    textLayout->setSpacing(2);
    auto* titleLabel = new QLabel(title);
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
    table->setShowGrid(false);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(43);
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

std::optional<RfqOrder> orderDialog(QWidget* parent, const RfqOrder* existing,
                                    const std::vector<TeamMember>& members) {
    QDialog dialog(parent);
    dialog.setWindowTitle(existing ? QStringLiteral("编辑出口项目") : QStringLiteral("新建出口项目"));
    dialog.setMinimumWidth(590);
    auto* root = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;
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
    complexity->setToolTip(QStringLiteral("1=现货改标，2=简单印刷，3=常规定制，4=私模或多工艺，5=复杂电子/多配件联动"));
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
    form->addRow(QStringLiteral("产品与定制规格"), customization);
    form->addRow(QStringLiteral("订单状态"), status);
    form->addRow(QStringLiteral("项目负责人"), owner);
    form->addRow(QStringLiteral("备注"), notes);
    root->addLayout(form);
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
    dialog.setMinimumWidth(560);
    auto* root = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;
    form->setSpacing(11);
    auto* name = new QLineEdit(existing ? existing->name : QString());
    auto* country = new QLineEdit(existing ? existing->country : QStringLiteral("China"));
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
    auto* onTime = new QDoubleSpinBox;
    onTime->setRange(0.0, 100.0);
    onTime->setDecimals(1);
    onTime->setSuffix(QStringLiteral(" %"));
    onTime->setValue(existing ? existing->onTimeRate * 100.0 : 92.0);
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
    verified->setChecked(existing ? existing->verified : true);
    form->addRow(QStringLiteral("供应商名称"), name);
    form->addRow(QStringLiteral("所在国家"), country);
    form->addRow(QStringLiteral("能力标签"), category);
    form->addRow(QStringLiteral("最小起订量"), minQty);
    form->addRow(QStringLiteral("常规交期"), leadDays);
    form->addRow(QStringLiteral("历史准时率"), onTime);
    form->addRow(QStringLiteral("平均响应时间"), response);
    form->addRow(QStringLiteral("参考单价"), price);
    form->addRow(QStringLiteral("认证/资质"), certification);
    form->addRow(QString(), verified);
    root->addLayout(form);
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
    supplier.onTimeRate = onTime->value() / 100.0;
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
    setWindowTitle(QStringLiteral("CraftFlow — 演唱会周边与派对用品跨境定制协同"));
    resize(1460, 900);
    setMinimumSize(1180, 760);
    buildInterface();
    applyTheme();
    buildMenus();
    refreshAll();
}

void MainWindow::applyTheme() {
    setStyleSheet(pageStyles());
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
    sidebar->setFixedWidth(228);
    auto* sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(18, 24, 18, 18);
    sidebarLayout->setSpacing(8);

    auto* brand = new QLabel(QStringLiteral("CRAFTFLOW"));
    brand->setObjectName(QStringLiteral("brand"));
    auto* brandSub = new QLabel(QStringLiteral("AI COMMERCE OPERATIONS"));
    brandSub->setObjectName(QStringLiteral("brandSub"));
    sidebarLayout->addWidget(brand);
    sidebarLayout->addWidget(brandSub);
    sidebarLayout->addSpacing(26);

    m_navigationGroup = new QButtonGroup(this);
    m_navigationGroup->setExclusive(true);
    const QStringList names = {
        QStringLiteral("◫  项目总览"),
        QStringLiteral("▤  项目立项"),
        QStringLiteral("◎  AI 行动规划"),
        QStringLiteral("⌕  供应商与采购"),
        QStringLiteral("◈  报价与成本"),
        QStringLiteral("✓  交付与追踪"),
        QStringLiteral("♙  团队与负责人"),
        QStringLiteral("⇩  数据来源与导入"),
        QStringLiteral("⚙  系统设置")
    };
    for (int index = 0; index < names.size(); ++index) {
        auto* button = new QPushButton(names.at(index));
        button->setObjectName(QStringLiteral("navButton"));
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        m_navigationGroup->addButton(button, index);
        sidebarLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, index]() { navigate(index); });
    }
    m_navigationGroup->button(0)->setChecked(true);
    sidebarLayout->addStretch();

    m_storageLabel = new QLabel(QStringLiteral("● 本地文件已连接\nCRAFTFLOW_V3 · 自动保存"));
    m_storageLabel->setObjectName(QStringLiteral("storageLabel"));
    sidebarLayout->addWidget(m_storageLabel);

    auto* workspace = new QWidget;
    auto* workspaceLayout = new QVBoxLayout(workspace);
    workspaceLayout->setContentsMargins(0, 0, 0, 0);
    workspaceLayout->setSpacing(0);

    auto* topbar = new QWidget;
    topbar->setObjectName(QStringLiteral("topbar"));
    topbar->setFixedHeight(82);
    auto* topbarLayout = new QHBoxLayout(topbar);
    topbarLayout->setContentsMargins(28, 12, 28, 12);
    auto* headingLayout = new QVBoxLayout;
    headingLayout->setSpacing(2);
    m_pageTitle = new QLabel(QStringLiteral("项目总览"));
    m_pageTitle->setObjectName(QStringLiteral("pageTitle"));
    m_pageSubtitle = new QLabel(QStringLiteral("把应援棒、小卡、派对用品的询盘、报价和交付节点放进同一张协同视图"));
    m_pageSubtitle->setObjectName(QStringLiteral("pageSubtitle"));
    headingLayout->addWidget(m_pageTitle);
    headingLayout->addWidget(m_pageSubtitle);
    topbarLayout->addLayout(headingLayout);
    topbarLayout->addStretch();
    auto* projectContextLabel = new QLabel(QStringLiteral("当前项目"));
    projectContextLabel->setObjectName(QStringLiteral("pageSubtitle"));
    m_projectCombo = new QComboBox;
    configureCombo(m_projectCombo);
    m_projectCombo->setMinimumWidth(450);
    m_projectCombo->setEditable(true);
    m_projectCombo->setInsertPolicy(QComboBox::NoInsert);
    m_projectCombo->lineEdit()->setPlaceholderText(QStringLiteral("输入编号、产品、客户或负责人搜索"));
    auto* projectCompleter = new QCompleter(m_projectCombo->model(), m_projectCombo);
    projectCompleter->setCaseSensitivity(Qt::CaseInsensitive);
    projectCompleter->setFilterMode(Qt::MatchContains);
    projectCompleter->setCompletionMode(QCompleter::PopupCompletion);
    m_projectCombo->setCompleter(projectCompleter);
    m_projectCombo->setToolTip(QStringLiteral("切换后，AI 规划、供应商、报价、成本和交付任务都只处理当前项目。"));
    connect(m_projectCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) {
                m_activeProjectId = m_projectCombo->currentData().toString();
                refreshAll();
            });
    topbarLayout->addWidget(projectContextLabel);
    topbarLayout->addWidget(m_projectCombo);
    auto* projectSearchButton = makeButton(QString(), QStringLiteral("primary"));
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
    projectSearchButton->setIcon(QIcon(searchPixmap));
    projectSearchButton->setIconSize(QSize(18, 18));
    projectSearchButton->setFixedSize(38, 38);
    projectSearchButton->setToolTip(QStringLiteral("搜索当前项目"));
    projectSearchButton->setAccessibleName(QStringLiteral("搜索当前项目"));
    connect(projectSearchButton, &QPushButton::clicked, this, [this]() {
        m_projectCombo->setFocus(Qt::ShortcutFocusReason);
        if (m_projectCombo->lineEdit()) {
            m_projectCombo->lineEdit()->selectAll();
        }
        if (m_projectCombo->completer()) {
            m_projectCombo->completer()->complete();
        }
    });
    topbarLayout->addWidget(projectSearchButton);
    topbarLayout->addSpacing(10);
    auto* refreshButton = makeButton(QStringLiteral("刷新"), QStringLiteral("primary"));
    connect(refreshButton, &QPushButton::clicked, this, [this]() { refreshAll(); });
    topbarLayout->addWidget(refreshButton);
    workspaceLayout->addWidget(topbar);

    m_pages = new QStackedWidget;
    m_pages->addWidget(buildDashboardPage());
    m_pages->addWidget(buildOrdersPage());
    m_expertWorkspace = new ExpertWorkspace(
        m_service,
        [this]() { createOrder(); },
        [this]() { m_activeProjectId.clear(); refreshAll(); });
    m_pages->addWidget(m_expertWorkspace);
    m_pages->addWidget(buildSuppliersPage());
    m_pages->addWidget(buildQuotesPage());
    m_pages->addWidget(buildDeliveryPage());
    m_teamPage = new TeamPage(m_service, [this]() { refreshAll(); });
    m_pages->addWidget(m_teamPage);
    m_importPage = new DataImportPage(m_service, [this]() { refreshAll(); });
    m_pages->addWidget(m_importPage);
    m_pages->addWidget(buildEvaluationPage());
    workspaceLayout->addWidget(m_pages, 1);

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(workspace, 1);
    setCentralWidget(central);
}

void MainWindow::navigate(int pageIndex) {
    static const QStringList titles = {
        QStringLiteral("项目总览"), QStringLiteral("项目立项"), QStringLiteral("AI 行动规划"),
        QStringLiteral("供应商与采购"), QStringLiteral("报价与成本"), QStringLiteral("交付与追踪"),
        QStringLiteral("团队与负责人"), QStringLiteral("数据来源与导入"), QStringLiteral("系统设置 · 风险模型验证")
    };
    static const QStringList subtitles = {
        QStringLiteral("查看出口项目的阶段、负责人、进度和下一步任务"),
        QStringLiteral("定义产品、客户、数量、预算、交期、合规与项目负责人"),
        QStringLiteral("让财务、采购、选品、合规专家读取当前项目并生成行动任务"),
        QStringLiteral("围绕当前项目筛选候选工厂、记录联系和资格核验状态"),
        QStringLiteral("录入当前项目报价、计算总成本并解释延期风险"),
        QStringLiteral("查看当前项目每个阶段的负责人、期限、状态和完成证据"),
        QStringLiteral("管理 1–10 人共享团队并查看每人负责的项目和任务"),
        QStringLiteral("导入阿里国际站询盘、供应商和报价 CSV，并保留数据来源"),
        QStringLiteral("验证风险模型准确率、召回率和 F1；该页面不参与日常业务流转")
    };
    m_pages->setCurrentIndex(pageIndex);
    m_pageTitle->setText(titles.at(pageIndex));
    m_pageSubtitle->setText(subtitles.at(pageIndex));
    refreshAll();
}

QWidget* MainWindow::buildDashboardPage() {
    auto* content = new QWidget;
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(18);

    layout->addWidget(makePageIntro(
        QStringLiteral("项目总览 · 用来快速判断当前项目“现在最该处理什么”"),
        QStringLiteral("这里不录入数据，而是把已有订单、报价风险、供应商匹配和交付节点汇总成决策看板：先看高风险与临期任务，再看优先供应商。")));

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
    layout->addLayout(middle, 2);

    auto* portfolioCard = makeCard();
    auto* portfolioLayout = new QVBoxLayout(portfolioCard);
    portfolioLayout->setContentsMargins(18, 14, 18, 16);
    auto* portfolioHeader = new QHBoxLayout;
    auto* portfolioTitle = new QLabel(QStringLiteral("项目组合排序与进度"));
    portfolioTitle->setObjectName(QStringLiteral("sectionTitle"));
    auto* portfolioHint = new QLabel(QStringLiteral("单击切换当前项目，双击打开交付详情；默认按进行阶段和目标日期排序"));
    portfolioHint->setObjectName(QStringLiteral("muted"));
    portfolioHeader->addWidget(portfolioTitle);
    portfolioHeader->addStretch();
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
            m_activeProjectId = item->data(Qt::UserRole).toString();
            refreshAll();
            navigate(5);
            m_navigationGroup->button(5)->setChecked(true);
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
        QStringLiteral("本地模拟或导入的真实客户询盘先显示为“待确认询盘”。项目负责人确认需求真实、采购方和产品信息有效后，点击“确认询盘并立项”转为正式客户询盘型出口项目；也可以点击“新建出口项目”直接录入已有客户项目。")));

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
    auto* addButton = makeButton(QStringLiteral("＋ 新建出口项目"), QStringLiteral("primary"));
    auto* confirmButton = makeButton(QStringLiteral("确认询盘并立项"));
    auto* editButton = makeButton(QStringLiteral("编辑"));
    auto* deleteButton = makeButton(QStringLiteral("删除"), QStringLiteral("danger"));
    toolbar->addWidget(m_orderSearch);
    toolbar->addWidget(searchButton);
    toolbar->addWidget(m_orderStatusFilter);
    toolbar->addStretch();
    toolbar->addWidget(addButton);
    toolbar->addWidget(confirmButton);
    toolbar->addWidget(editButton);
    toolbar->addWidget(deleteButton);
    layout->addWidget(toolbarCard);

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
    layout->addWidget(tableCard, 1);

    connect(m_orderSearch, &QLineEdit::textChanged, this, [this]() { refreshOrders(); });
    connect(searchButton, &QPushButton::clicked, this, [this]() { refreshOrders(); });
    connect(m_orderStatusFilter, &QComboBox::currentTextChanged, this, [this]() { refreshOrders(); });
    connect(addButton, &QPushButton::clicked, this, [this]() { createOrder(); });
    connect(confirmButton, &QPushButton::clicked, this, [this]() { confirmSelectedInquiry(); });
    connect(editButton, &QPushButton::clicked, this, [this]() { editSelectedOrder(); });
    connect(deleteButton, &QPushButton::clicked, this, [this]() { deleteSelectedOrder(); });
    connect(m_orderTable, &QTableWidget::cellDoubleClicked, this, [this](int, int) { editSelectedOrder(); });
    return content;
}

QWidget* MainWindow::buildSuppliersPage() {
    auto* content = new QWidget;
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(16);

    layout->addWidget(makePageIntro(
        QStringLiteral("供应商发现 · 为订单找到能做、做得稳、来得及的合作工厂"),
        QStringLiteral("这里维护候选工厂的品类能力、起订量、交期和履约档案。匹配分 = 品类能力 32 + 起订量 20 + 历史准时交付率 25 + 交期 13 + 响应 5 + 资料核验 5；历史准时交付率表示过去按约定日期完成交付的比例。双击供应商可查看完整信息和对当前项目的判断。")));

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

    auto* splitter = new QSplitter(Qt::Horizontal);
    splitter->setHandleWidth(12);
    auto* supplierCard = makeCard();
    auto* supplierLayout = new QVBoxLayout(supplierCard);
    supplierLayout->setContentsMargins(16, 16, 16, 16);
    auto* supplierTitle = new QLabel(QStringLiteral("供应商能力池"));
    supplierTitle->setObjectName(QStringLiteral("sectionTitle"));
    supplierLayout->addWidget(supplierTitle);
    m_supplierTable = makeTable({QStringLiteral("供应商"), QStringLiteral("国家"), QStringLiteral("能力"),
                                 QStringLiteral("起订量"), QStringLiteral("交期"),
                                 QStringLiteral("历史准时交付率"), QStringLiteral("响应"), QStringLiteral("资料状态"),
                                 QStringLiteral("数据来源")});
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
    recHeader->addWidget(recTitle);
    recHeader->addStretch();
    recHeader->addWidget(m_supplierOrderCombo);
    recLayout->addLayout(recHeader);
    auto* recHint = new QLabel(QStringLiteral("评分综合定制能力、起订量、历史准时率、交期、响应速度与资质核验。"));
    recHint->setObjectName(QStringLiteral("muted"));
    recHint->setWordWrap(true);
    recLayout->addWidget(recHint);
    m_recommendationTable = makeTable({QStringLiteral("排名"), QStringLiteral("推荐供应商"),
                                       QStringLiteral("匹配分"), QStringLiteral("判断依据")});
    m_recommendationTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    recLayout->addWidget(m_recommendationTable);
    splitter->addWidget(supplierCard);
    splitter->addWidget(recCard);
    splitter->setSizes({760, 570});
    layout->addWidget(splitter, 1);

    connect(m_supplierSearch, &QLineEdit::textChanged, this, [this]() { refreshSuppliers(); });
    connect(m_supplierOrderCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { refreshRecommendations(); });
    connect(addButton, &QPushButton::clicked, this, [this]() { createSupplier(); });
    connect(detailButton, &QPushButton::clicked, this, [this]() { showSelectedSupplierDetails(); });
    connect(editButton, &QPushButton::clicked, this, [this]() { editSelectedSupplier(); });
    connect(deleteButton, &QPushButton::clicked, this, [this]() { deleteSelectedSupplier(); });
    connect(m_supplierTable, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { showSelectedSupplierDetails(); });
    return content;
}

QWidget* MainWindow::buildQuotesPage() {
    auto* content = new QWidget;
    content->setObjectName(QStringLiteral("pageCanvas"));
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(14);

    layout->addWidget(makePageIntro(
        QStringLiteral("报价与成本 · 比较当前项目收到的供应商报价"),
        QStringLiteral("业务关系是：供应商与采购模块先找到候选工厂 → 工厂针对当前项目提交报价 → 本页把单价和币种折算成预计总成本，并按匹配能力、历史准时交付率、交期和定制难度预测延期风险 → 选定报价后，到“交付与追踪”维护打样、生产、质检和运输任务。")));

    auto* controlCard = makeCard();
    auto* controls = new QHBoxLayout(controlCard);
    controls->setContentsMargins(18, 13, 18, 13);
    auto* orderLabel = new QLabel(QStringLiteral("当前项目"));
    orderLabel->setObjectName(QStringLiteral("muted"));
    m_quoteOrderCombo = new QComboBox;
    configureCombo(m_quoteOrderCombo);
    m_quoteOrderCombo->setMinimumWidth(370);
    auto* modelLabel = new QLabel(QStringLiteral("延期风险判断方式"));
    modelLabel->setObjectName(QStringLiteral("muted"));
    m_predictorCombo = new QComboBox;
    m_predictorCombo->addItems({QStringLiteral("规则解释（直接可用）"), QStringLiteral("统计预测（系统设置中测试后可用）")});
    configureCombo(m_predictorCombo);
    auto* analyzeButton = makeButton(QStringLiteral("重新评估"), QStringLiteral("primary"));
    auto* addButton = makeButton(QStringLiteral("＋ 报价"));
    auto* editButton = makeButton(QStringLiteral("编辑"));
    auto* deleteButton = makeButton(QStringLiteral("删除"), QStringLiteral("danger"));
    auto* awardButton = makeButton(QStringLiteral("选定该报价"), QStringLiteral("accent"));
    controls->addWidget(orderLabel);
    controls->addWidget(m_quoteOrderCombo);
    controls->addSpacing(10);
    controls->addWidget(modelLabel);
    controls->addWidget(m_predictorCombo);
    controls->addWidget(analyzeButton);
    controls->addStretch();
    controls->addWidget(addButton);
    controls->addWidget(editButton);
    controls->addWidget(deleteButton);
    controls->addWidget(awardButton);
    layout->addWidget(controlCard);

    auto* quoteCard = makeCard();
    auto* quoteLayout = new QVBoxLayout(quoteCard);
    quoteLayout->setContentsMargins(16, 15, 16, 16);
    auto* quoteHeader = new QHBoxLayout;
    auto* quoteTitle = new QLabel(QStringLiteral("当前项目供应商报价比较"));
    quoteTitle->setObjectName(QStringLiteral("sectionTitle"));
    auto* quoteHint = new QLabel(QStringLiteral("延期风险看交期缺口、工艺难度、历史准时交付率和数量/起订量；推荐分 = 能力 42% + 风险 28% + 成本 16% + 交期 14%"));
    quoteHint->setObjectName(QStringLiteral("muted"));
    quoteHeader->addWidget(quoteTitle);
    quoteHeader->addStretch();
    quoteHeader->addWidget(quoteHint);
    quoteLayout->addLayout(quoteHeader);
    m_quoteTable = makeTable({QStringLiteral("供应商"), QStringLiteral("报价"), QStringLiteral("单价"),
                              QStringLiteral("总成本 USD"), QStringLiteral("交期"),
                              QStringLiteral("延期概率"), QStringLiteral("风险等级"),
                              QStringLiteral("推荐分"), QStringLiteral("状态"), QStringLiteral("数据来源")});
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
                    "<div style='line-height:150%%'>"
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
        QStringLiteral("交付与追踪 · 当前项目做到哪一步、谁负责、何时完成"),
        QStringLiteral("这里显示当前出口项目的所有行动任务和交付节点。AI 行动规划生成的任务、补资料、找供应商、打样、生产、质检、物流都应由团队成员负责，并更新状态和证据。")));
    auto* summaryCard = makeCard();
    auto* summaryLayout = new QHBoxLayout(summaryCard);
    summaryLayout->setContentsMargins(18, 12, 18, 12);
    m_deliverySummary = new QLabel(QStringLiteral("请选择当前项目。"));
    m_deliverySummary->setWordWrap(true);
    m_deliverySummary->setTextFormat(Qt::RichText);
    auto* editProject = makeButton(QStringLiteral("编辑项目信息"));
    auto* completeProject = makeButton(QStringLiteral("确认项目完成"), QStringLiteral("accent"));
    auto* reopenProject = makeButton(QStringLiteral("重新打开项目"));
    summaryLayout->addWidget(m_deliverySummary, 1);
    summaryLayout->addWidget(editProject);
    summaryLayout->addWidget(completeProject);
    summaryLayout->addWidget(reopenProject);
    layout->addWidget(summaryCard);
    auto* panel = makeCard();
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(16, 14, 16, 16);
    auto* header = new QHBoxLayout;
    auto* title = new QLabel(QStringLiteral("项目任务与交付节点"));
    title->setObjectName(QStringLiteral("sectionTitle"));
    auto* add = makeButton(QStringLiteral("＋ 新建任务"), QStringLiteral("primary"));
    auto* edit = makeButton(QStringLiteral("编辑"));
    auto* complete = makeButton(QStringLiteral("标记完成"), QStringLiteral("accent"));
    auto* remove = makeButton(QStringLiteral("删除"), QStringLiteral("danger"));
    header->addWidget(title);
    header->addStretch();
    header->addWidget(add);
    header->addWidget(edit);
    header->addWidget(complete);
    header->addWidget(remove);
    panelLayout->addLayout(header);
    m_deliveryTable = makeTable({
        QStringLiteral("任务 / 阶段"), QStringLiteral("计划日期"), QStringLiteral("状态"),
        QStringLiteral("内部负责人"), QStringLiteral("外部协作方"), QStringLiteral("任务来源")
    });
    panelLayout->addWidget(m_deliveryTable);
    layout->addWidget(panel, 1);
    connect(add, &QPushButton::clicked, this, [this]() { createDeliveryTask(); });
    connect(edit, &QPushButton::clicked, this, [this]() { editSelectedDeliveryTask(); });
    connect(complete, &QPushButton::clicked, this, [this]() { completeSelectedDeliveryTask(); });
    connect(remove, &QPushButton::clicked, this, [this]() { deleteSelectedDeliveryTask(); });
    connect(m_deliveryTable, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { editSelectedDeliveryTask(); });
    connect(editProject, &QPushButton::clicked, this,
            [this]() { editActiveProjectFromDelivery(); });
    connect(completeProject, &QPushButton::clicked, this,
            [this]() { completeActiveProject(); });
    connect(reopenProject, &QPushButton::clicked, this,
            [this]() { reopenActiveProject(); });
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
    auto* introLayout = new QHBoxLayout(introCard);
    introLayout->setContentsMargins(22, 18, 22, 18);
    auto* introText = new QVBoxLayout;
    auto* introTitle = new QLabel(QStringLiteral("高级工具 · 检查系统的延期预测是否可靠"));
    introTitle->setObjectName(QStringLiteral("sectionTitle"));
    auto* introBody = new QLabel(QStringLiteral(
        "这里不是日常业务页面，也不会修改项目。它只回答一个问题：系统在报价页给出的“延期风险”是否可信？"
        "系统把带答案的历史记录当作试卷，用 80% 训练、20% 测试，再比较规则方法和统计分类器。完成测试后，报价页才能启用统计预测；普通用户只需查看报价页给出的风险原因。"));
    introBody->setWordWrap(true);
    introBody->setObjectName(QStringLiteral("muted"));
    introText->addWidget(introTitle);
    introText->addWidget(introBody);
    introLayout->addLayout(introText, 1);
    auto* builtInButton = makeButton(QStringLiteral("用示例数据测试"), QStringLiteral("primary"));
    auto* importButton = makeButton(QStringLiteral("导入外部测试数据"));
    introLayout->addWidget(builtInButton);
    introLayout->addWidget(importButton);
    layout->addWidget(introCard);

    auto* metricsRow = new QHBoxLayout;
    metricsRow->setSpacing(14);
    m_evalAccuracy = new StatCard(QStringLiteral("准确率 Accuracy"));
    m_evalPrecision = new StatCard(QStringLiteral("精确率 Precision"));
    m_evalRecall = new StatCard(QStringLiteral("召回率 Recall"));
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
    methodLayout->setContentsMargins(22, 18, 22, 20);
    auto* methodTitle = new QLabel(QStringLiteral("可解释性与学术诚信说明"));
    methodTitle->setObjectName(QStringLiteral("sectionTitle"));
    auto* methodBody = new QLabel(QStringLiteral(
        "• 输入特征：交期缺口、定制复杂度、供应商历史准时率、订单数量 / 起订量比例。<br>"
        "• 朴素贝叶斯使用拉普拉斯平滑，避免未见特征导致概率为 0。<br>"
        "• 内置数据为固定种子的教学评测数据；导入真实公开数据时，必须在数据来源清单中记录许可证、字段映射与用途。<br>"
        "• 模型结果只作为辅助建议，系统不会自动下单、发送消息或修改人工确认的结果。"));
    methodBody->setWordWrap(true);
    methodBody->setTextFormat(Qt::RichText);
    methodLayout->addWidget(methodTitle);
    methodLayout->addWidget(methodBody);
    layout->addWidget(methodCard);
    layout->addStretch();
    scroll->setWidget(content);

    connect(builtInButton, &QPushButton::clicked, this, [this]() { runBuiltInEvaluation(); });
    connect(importButton, &QPushButton::clicked, this, [this]() { importEvaluationData(); });
    return scroll;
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
    for (const RfqOrder& order : m_service.orders()) {
        m_projectCombo->addItem(order.id + QStringLiteral(" · ") + order.projectType +
                                    QStringLiteral(" · ") + order.title +
                                    QStringLiteral(" · ") + order.buyer +
                                    QStringLiteral(" · ") + order.owner,
                                order.id);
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
    const RfqOrder* activeProject = nullptr;
    try {
        activeProject = &m_service.requireOrder(m_activeProjectId);
    } catch (const CraftFlowException&) {}
    {
        const QSignalBlocker blocker(m_supplierOrderCombo);
        m_supplierOrderCombo->clear();
        if (activeProject) {
            m_supplierOrderCombo->addItem(activeProject->id + QStringLiteral(" · ") + activeProject->title,
                                          activeProject->id);
        }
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
                           QStringLiteral("其中待确认询盘 %1 个").arg(pendingInquiries),
                           QStringLiteral("blue"));
    m_cardQuotes->setValue(QString::number(totalProjects - completedProjects - pendingInquiries),
                           QStringLiteral("已确认并正在执行的出口项目"), QStringLiteral("purple"));
    m_cardRisk->setValue(QString::number(completedProjects), QStringLiteral("已经验收完成的项目"), QStringLiteral("green"));
    m_cardMilestones->setValue(QString::number(pendingTasks), QStringLiteral("全部项目中未完成任务"), QStringLiteral("orange"));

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
        setTableItem(m_portfolioTable, row, 1, order.projectType + QStringLiteral(" · ") + order.title);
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
        setTableItem(m_orderTable, row, 1, order.projectType + QStringLiteral(" · ") + order.title);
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
        setTableItem(m_supplierTable, row, 5, QStringLiteral("%1%").arg(supplier.onTimeRate * 100.0, 0, 'f', 1),
                     {}, supplier.onTimeRate >= 0.9 ? QStringLiteral("green") : QStringLiteral("orange"));
        setTableItem(m_supplierTable, row, 6, QStringLiteral("%1 h").arg(supplier.responseHours));
        setTableItem(m_supplierTable, row, 7, supplier.verified ? QStringLiteral("已核验") : QStringLiteral("待核验"),
                     {}, supplier.verified ? QStringLiteral("green") : QStringLiteral("orange"));
        setTableItem(m_supplierTable, row, 8, supplier.source);
    }
    finishTableColumns(m_supplierTable);
}

void MainWindow::refreshRecommendations() {
    m_recommendationTable->setRowCount(0);
    const QString orderId = selectedSupplierOrderId();
    if (orderId.isEmpty()) {
        return;
    }
    try {
        const auto recommendations = m_service.recommendSuppliers(m_service.requireOrder(orderId));
        for (int index = 0; index < std::min(8, static_cast<int>(recommendations.size())); ++index) {
            const SupplierRecommendation& recommendation = recommendations.at(index);
            const int row = m_recommendationTable->rowCount();
            m_recommendationTable->insertRow(row);
            setTableItem(m_recommendationTable, row, 0, QStringLiteral("#%1").arg(index + 1));
            setTableItem(m_recommendationTable, row, 1, recommendation.supplier->name);
            setTableItem(m_recommendationTable, row, 2, QString::number(recommendation.score, 'f', 1),
                         {}, index == 0 ? QStringLiteral("green") : QStringLiteral("blue"));
            setTableItem(m_recommendationTable, row, 3, recommendation.reasons.join(QStringLiteral(" · ")));
        }
        finishTableColumns(m_recommendationTable);
    } catch (const std::exception& error) {
        showError(QStringLiteral("生成供应商推荐"), error);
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

void MainWindow::refreshDelivery() {
    if (!m_deliveryTable) {
        return;
    }
    m_deliveryTable->setRowCount(0);
    if (m_activeProjectId.isEmpty()) {
        m_deliverySummary->setText(QStringLiteral("当前没有出口项目。请先到“项目立项”创建项目。"));
        return;
    }
    try {
        const RfqOrder& project = m_service.requireOrder(m_activeProjectId);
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
        std::sort(tasks.begin(), tasks.end(),
                  [](const Milestone* left, const Milestone* right) { return left->dueDate < right->dueDate; });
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
        for (const Quotation& quote : m_service.quotes()) {
            if (quote.orderId == project.id && quote.status == QStringLiteral("已中选")) {
                try {
                    supplierName = m_service.requireSupplier(quote.supplierId).name;
                } catch (const CraftFlowException&) {}
                break;
            }
        }
        m_deliverySummary->setText(QStringLiteral(
            "<b>%1</b> · 产品：%2 · 数量：%3 · 目标交期：%4<br>"
            "采购方：%5 · 国家：%6 · 当前阶段：%7<br>"
            "项目总负责人：%8 · 已选供应商：%9<br>"
            "产品规格：%10<br>"
            "任务完成 %11 / %12，风险或整改 %13。%14")
            .arg(project.title.toHtmlEscaped(), project.category, QString::number(project.quantity),
                 project.targetDate.toString(QStringLiteral("yyyy-MM-dd")),
                 project.buyer.toHtmlEscaped(), project.country.toHtmlEscaped(), project.status,
                 project.owner.toHtmlEscaped(), supplierName.toHtmlEscaped(),
                 project.customization.toHtmlEscaped())
            .arg(completed).arg(total).arg(risky).arg(next.toHtmlEscaped()));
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
        m_deliverySummary->setText(QStringLiteral("读取当前项目失败。"));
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
                                     const QString& preferredOrderId) {
    if (orders.empty() || suppliers.empty()) {
        throw ValidationException(QStringLiteral("创建报价前至少需要一个订单和一个供应商。"));
    }
    QDialog dialog(parent);
    dialog.setWindowTitle(existing ? QStringLiteral("编辑供应商报价") : QStringLiteral("录入供应商报价"));
    dialog.setMinimumWidth(540);
    auto* root = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;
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
                      QStringLiteral("未中选"), QStringLiteral("已撤回")});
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
    root->addLayout(form);
    const QString targetOrder = existing ? existing->orderId : preferredOrderId;
    const int orderIndex = order->findData(targetOrder);
    if (orderIndex >= 0) {
        order->setCurrentIndex(orderIndex);
    }
    const int supplierIndex = supplier->findData(existing ? existing->supplierId : QString());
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
    dialog.setMinimumWidth(500);
    auto* root = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;
    form->setSpacing(11);
    auto* order = new QComboBox;
    configureCombo(order);
    for (const RfqOrder& item : orders) {
        order->addItem(item.id + QStringLiteral(" · ") + item.title, item.id);
    }
    auto* title = new QLineEdit(existing ? existing->title : QString());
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
    form->addRow(QStringLiteral("内部负责人（仅团队成员）"), owner);
    form->addRow(QStringLiteral("外部协作方（可选）"), partner);
    root->addLayout(form);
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
        if (!m_activeProjectId.isEmpty()) {
            const auto recommendations = m_service.recommendSuppliers(
                m_service.requireOrder(m_activeProjectId));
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
        QMessageBox::information(this, QStringLiteral("供应商详情"),
            QStringLiteral("%1（%2）\n\n"
                           "国家：%3\n"
                           "主营/能做品类：%4\n"
                           "最小起订量：%5 件\n"
                           "常规交期：%6 天\n"
                           "历史准时交付率：%7%\n"
                           "平均响应时间：%8 小时\n"
                           "资质/认证文本：%9\n"
                           "历史报价记录：%10 条\n"
                           "数据来源：%11\n"
                           "资料状态：%12\n\n"
                           "对当前项目的判断：%13\n\n"
                           "说明：准时交付率是历史按约定日期完成交付的比例；匹配分=品类能力 32 + 起订量 20 + 准时率 25 + 交期 13 + 响应 5 + 资料核验 5。"
                           "认证和准时率必须结合原始报告及真实履约记录核验，模拟数据不能作为真实供应商背书。")
                .arg(supplier.name, supplier.id, supplier.country, supplier.category)
                .arg(supplier.minQuantity).arg(supplier.leadDays)
                .arg(supplier.onTimeRate * 100.0, 0, 'f', 1).arg(supplier.responseHours)
                .arg(supplier.certification, QString::number(quoteCount), supplier.source,
                     supplier.verified ? QStringLiteral("当前文本标记为资料已核验") : QStringLiteral("资料待核验"),
                     projectFit));
    } catch (const std::exception& error) {
        showError(QStringLiteral("查看供应商详情"), error);
    }
}

void MainWindow::createQuote() {
    try {
        const auto quote = quoteDialog(this, m_service.orders(), m_service.suppliers(), nullptr,
                                       selectedQuoteOrderId());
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
        const auto edited = quoteDialog(this, m_service.orders(), m_service.suppliers(), &current, current.orderId);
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

void MainWindow::markSelectedQuoteWon() {
    const QString id = selectedQuoteId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("确认中选"), QStringLiteral("请先选择一条报价。"));
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("确认中选供应商"),
            QStringLiteral("确认将报价 %1 设为中选吗？同一订单的其他有效报价会标记为未中选，订单状态会更新为生产中。").arg(id),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    try {
        m_service.markQuoteWon(id);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("确认中选报价"), error);
    }
}

void MainWindow::createMilestone() {
    try {
        const auto milestone = milestoneDialog(this, m_service.orders(), m_service.suppliers(), m_service.teamMembers(),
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
        const auto edited = milestoneDialog(this, m_service.orders(), m_service.suppliers(), m_service.teamMembers(),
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
        const auto milestone = milestoneDialog(this, m_service.orders(), m_service.suppliers(), m_service.teamMembers(),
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
    try {
        const auto it = std::find_if(m_service.milestones().cbegin(), m_service.milestones().cend(),
                                     [&id](const Milestone& item) { return item.id == id; });
        if (it == m_service.milestones().cend()) {
            throw ValidationException(QStringLiteral("任务已经不存在。"));
        }
        const Milestone current = *it;
        const auto edited = milestoneDialog(this, m_service.orders(), m_service.suppliers(), m_service.teamMembers(),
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
    try {
        const auto it = std::find_if(m_service.milestones().cbegin(), m_service.milestones().cend(),
                                     [&id](const Milestone& item) { return item.id == id; });
        if (it == m_service.milestones().cend()) {
            throw ValidationException(QStringLiteral("任务已经不存在。"));
        }
        Milestone updated = *it;
        updated.status = QStringLiteral("已完成");
        m_service.updateMilestone(updated);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("完成项目任务"), error);
    }
}

void MainWindow::deleteSelectedDeliveryTask() {
    const QString id = selectedDeliveryId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("删除任务"), QStringLiteral("请先选择一个任务。"));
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
        project.status = QStringLiteral("已完成");
        m_service.updateOrder(project);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("确认项目完成"), error);
    }
}

void MainWindow::reopenActiveProject() {
    if (m_activeProjectId.isEmpty()) {
        return;
    }
    try {
        RfqOrder project = m_service.requireOrder(m_activeProjectId);
        project.status = QStringLiteral("生产中");
        m_service.updateOrder(project);
        refreshAll();
    } catch (const std::exception& error) {
        showError(QStringLiteral("重新打开项目"), error);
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



