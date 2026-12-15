#include "mainwindow.h"

#include "dialogs.h"
#include "util.h"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDateTime>
#include <QFileDialog>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QJsonArray>
#include <QLabel>
#include <QPixmap>
#include <QLineEdit>
#include <QMap>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardItemModel>
#include <QStatusBar>
#include <QTableView>
#include <QStackedWidget>
#include <QStyle>
#include <QVariantAnimation>
#include <QButtonGroup>
#include <QFrame>
#include <QTimer>
#include <QToolBar>
#include <QVBoxLayout>

#include <algorithm>

namespace {
constexpr int kAutoRefreshMs = 60 * 1000;
constexpr int kSidebarOpen = 232;
constexpr int kSidebarClosed = 64;
constexpr int kNarrowWidth = 960;

QString fmtDate(const QDateTime &dt)
{
    return dt.isValid() ? dt.toString("dd MMM yyyy, hh:mm") : QString();
}

void setupTable(QTableView *table)
{
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->verticalHeader()->setDefaultSectionSize(36);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSortingEnabled(true);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
}

QFrame *makeCard(const QString &title, bool dark, QLabel **valueOut)
{
    auto *card = new QFrame;
    card->setObjectName(dark ? "cardDark" : "card");
    card->setMinimumHeight(96);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 14, 18, 14);
    auto *value = new QLabel("–");
    value->setObjectName("cardValue");
    auto *label = new QLabel(title);
    label->setObjectName("cardLabel");
    layout->addWidget(value);
    layout->addWidget(label);
    *valueOut = value;
    return card;
}

QWidget *wrapPage(const QString &title, const QString &subtitle, QWidget *content)
{
    auto *page = new QWidget;
    page->setObjectName("content");
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(32, 28, 32, 16);
    layout->setSpacing(14);
    auto *t = new QLabel(title);
    t->setObjectName("pageTitle");
    auto *sub = new QLabel(subtitle);
    sub->setObjectName("pageSub");
    layout->addWidget(t);
    layout->addWidget(sub);
    layout->addSpacing(6);
    layout->addWidget(content, 1);
    return page;
}
} // namespace

MainWindow::MainWindow(const QString &serverUrl, QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("Shyam Agencies Dabhoi – Inventory Admin"));
    resize(1180, 720);
    m_api.setBaseUrl(serverUrl);

    m_model = new ApplianceModel(this);
    m_proxy = new ApplianceFilterProxy(this);
    m_proxy->setSourceModel(m_model);

    buildActions();

    m_banner = new QLabel;
    m_banner->setObjectName("banner");
    m_banner->setWordWrap(true);
    m_banner->hide();

    m_stack = new QStackedWidget;
    m_stack->addWidget(wrapPage(tr("Dashboard"), tr("Overview of stock and recent sales"), buildDashboard()));
    m_stack->addWidget(wrapPage(tr("Inventory"), tr("Search, filter and manage every item"), buildInventory()));
    m_stack->addWidget(wrapPage(tr("Packages"), tr("Bulk batches and their units"), buildPackages()));

    auto *content = new QWidget;
    content->setObjectName("content");
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);
    auto *bannerHolder = new QWidget;
    auto *bannerLayout = new QVBoxLayout(bannerHolder);
    bannerLayout->setContentsMargins(32, 16, 32, 0);
    bannerLayout->addWidget(m_banner);
    contentLayout->addWidget(bannerHolder);
    contentLayout->addWidget(m_stack, 1);

    auto *central = new QWidget;
    auto *rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);
    rootLayout->addWidget(buildSidebar());
    rootLayout->addWidget(content, 1);
    setCentralWidget(central);

    m_connection = new QLabel;
    m_count = new QLabel;
    statusBar()->setSizeGripEnabled(false);
    m_connection->setContentsMargins(12, 0, 0, 0);
    m_count->setContentsMargins(0, 0, 12, 0);
    statusBar()->addWidget(m_connection, 1);
    statusBar()->addPermanentWidget(m_count);

    m_timer = new QTimer(this);
    m_timer->setInterval(kAutoRefreshMs);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::reload);
    m_timer->start();

    updateActions();
    QTimer::singleShot(0, this, &MainWindow::reload);
}

QWidget *MainWindow::buildSidebar()
{
    m_sidebar = new QFrame;
    m_sidebar->setObjectName("sidebar");
    m_sidebar->setFixedWidth(kSidebarOpen);
    auto *layout = new QVBoxLayout(m_sidebar);
    layout->setContentsMargins(12, 20, 12, 14);
    layout->setSpacing(4);

    m_toggleBtn = new QPushButton(QStringLiteral("☰"));
    m_toggleBtn->setObjectName("sideToggle");
    m_toggleBtn->setCursor(Qt::PointingHandCursor);
    m_toggleBtn->setToolTip(tr("Collapse / expand menu (Ctrl+B)"));
    m_toggleBtn->setFixedSize(38, 38);
    connect(m_toggleBtn, &QPushButton::clicked, this, [this]() { setSidebarCollapsed(!m_collapsed, true); });
    auto *toggleShortcut = new QAction(this);
    toggleShortcut->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_B));
    connect(toggleShortcut, &QAction::triggered, m_toggleBtn, &QPushButton::click);
    addAction(toggleShortcut);

    m_brand = new QLabel("SHYAM");
    m_brand->setObjectName("brand");
    auto *head = new QHBoxLayout;
    head->setContentsMargins(0, 0, 0, 0);
    head->addWidget(m_toggleBtn);
    head->addWidget(m_brand, 1);
    layout->addLayout(head);

    auto *tile = new QLabel;
    tile->setObjectName("logoTile");
    tile->setFixedSize(44, 44);
    tile->setAlignment(Qt::AlignCenter);
    tile->setPixmap(QPixmap(QStringLiteral(":/logo_mark.png"))
                        .scaled(26, 36, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    auto *sub = new QLabel(tr("AGENCIES DABHOI\nINVENTORY ADMIN"));
    sub->setObjectName("brandSub");
    m_collapsibleLabels << tile << sub;
    auto *logoRow = new QHBoxLayout;
    logoRow->setContentsMargins(0, 6, 0, 0);
    logoRow->setSpacing(10);
    logoRow->addWidget(tile);
    logoRow->addWidget(sub, 1);
    layout->addLayout(logoRow);
    layout->addSpacing(22);

    auto section = [&](const QString &text) {
        auto *l = new QLabel(text);
        l->setObjectName("sideSection");
        m_collapsibleLabels << l;
        layout->addWidget(l);
        layout->addSpacing(2);
    };

    auto addNav = [&](const QString &glyph, const QString &text, QPushButton *btn) {
        btn->setCursor(Qt::PointingHandCursor);
        btn->setToolTip(text);
        m_sideButtons.append({btn, glyph, text});
        layout->addWidget(btn);
    };

    section(tr("MENU"));
    m_navGroup = new QButtonGroup(this);
    m_navGroup->setExclusive(true);
    const QList<QPair<QString, QString>> pages = {
        {QStringLiteral("▦"), tr("Dashboard")}, {QStringLiteral("▤"), tr("Inventory")}, {QStringLiteral("❐"), tr("Packages")}};
    for (int i = 0; i < pages.size(); ++i) {
        auto *btn = new QPushButton;
        btn->setCheckable(true);
        btn->setChecked(i == 0);
        m_navGroup->addButton(btn, i);
        addNav(pages.at(i).first, pages.at(i).second, btn);
    }
    connect(m_navGroup, &QButtonGroup::idClicked, m_stack, &QStackedWidget::setCurrentIndex);

    layout->addSpacing(16);
    section(tr("ACTIONS"));
    auto addAction = [&](const QString &glyph, QAction *act) {
        auto *btn = new QPushButton;
        btn->setEnabled(act->isEnabled());
        connect(btn, &QPushButton::clicked, act, &QAction::trigger);
        connect(act, &QAction::changed, btn, [btn, act]() { btn->setEnabled(act->isEnabled()); });
        QString text = act->text();
        text.remove(QStringLiteral("…"));
        addNav(glyph, text, btn);
    };
    addAction(QStringLiteral("↻"), m_refreshAct);
    addAction(QStringLiteral("⇩"), m_exportAct);

    layout->addStretch();
    addAction(QStringLiteral("⚙"), m_settingsAct);
    addAction(QStringLiteral("⎋"), m_signOutAct);
    auto *footer = new QLabel(tr("Auto-refresh every 60 s"));
    footer->setObjectName("sideFooter");
    m_collapsibleLabels << footer;
    layout->addWidget(footer);

    m_sidebarAnim = new QVariantAnimation(this);
    m_sidebarAnim->setDuration(180);
    m_sidebarAnim->setEasingCurve(QEasingCurve::InOutCubic);
    connect(m_sidebarAnim, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &v) { m_sidebar->setFixedWidth(v.toInt()); });

    applySidebarState();
    return m_sidebar;
}

void MainWindow::applySidebarState()
{
    for (const SideButton &b : std::as_const(m_sideButtons))
        b.button->setText(m_collapsed ? b.glyph : QStringLiteral("%1   %2").arg(b.glyph, b.text));
    for (QLabel *l : std::as_const(m_collapsibleLabels))
        l->setVisible(!m_collapsed);
    m_brand->setVisible(!m_collapsed);
    m_sidebar->setProperty("collapsed", m_collapsed);
    // Re-evaluate the [collapsed] style rules.
    for (QWidget *w : m_sidebar->findChildren<QWidget *>()) {
        w->style()->unpolish(w);
        w->style()->polish(w);
    }
    m_sidebar->style()->unpolish(m_sidebar);
    m_sidebar->style()->polish(m_sidebar);
}

void MainWindow::setSidebarCollapsed(bool collapsed, bool manual)
{
    if (manual)
        m_autoCollapsed = false;
    if (collapsed == m_collapsed)
        return;
    m_collapsed = collapsed;
    const int target = collapsed ? kSidebarClosed : kSidebarOpen;
    if (!collapsed)
        applySidebarState(); // show labels before widening so text isn't clipped late
    m_sidebarAnim->stop();
    m_sidebarAnim->setStartValue(m_sidebar->width());
    m_sidebarAnim->setEndValue(target);
    if (collapsed) {
        disconnect(m_sidebarAnim, &QVariantAnimation::finished, nullptr, nullptr);
        connect(m_sidebarAnim, &QVariantAnimation::finished, this, &MainWindow::applySidebarState,
                Qt::SingleShotConnection);
    }
    m_sidebarAnim->start();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    if (!m_sidebar)
        return;
    // Responsive: fold the menu on narrow windows, restore it when there is room again.
    if (width() < kNarrowWidth && !m_collapsed) {
        m_autoCollapsed = true;
        setSidebarCollapsed(true, false);
    } else if (width() >= kNarrowWidth && m_collapsed && m_autoCollapsed) {
        setSidebarCollapsed(false, false);
        m_autoCollapsed = false;
    }
}

void MainWindow::lock()
{
    m_timer->stop();
    m_model->setItems({});
    m_batches.clear();
    refreshDashboard();
    refreshPackages();
    setBanner({});
    m_connection->setText({});
    updateActions();
}

void MainWindow::unlock()
{
    showPage(0);
    m_timer->start();
    reload();
}

void MainWindow::showPage(int index)
{
    if (QAbstractButton *btn = m_navGroup->button(index))
        btn->click();
}

void MainWindow::buildActions()
{
    m_refreshAct = new QAction(tr("Refresh"), this);
    m_refreshAct->setShortcuts({QKeySequence::Refresh, QKeySequence(Qt::CTRL | Qt::Key_R)});
    connect(m_refreshAct, &QAction::triggered, this, &MainWindow::reload);

    m_exportAct = new QAction(tr("Export CSV…"), this);
    m_exportAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_E));
    connect(m_exportAct, &QAction::triggered, this, &MainWindow::exportCsv);

    m_settingsAct = new QAction(tr("Settings…"), this);
    m_settingsAct->setShortcut(QKeySequence::Preferences);
    connect(m_settingsAct, &QAction::triggered, this, &MainWindow::openSettings);

    m_signOutAct = new QAction(tr("Sign out"), this);
    connect(m_signOutAct, &QAction::triggered, this, &MainWindow::signOutRequested);

    m_detailsAct = new QAction(tr("Details…"), this);
    connect(m_detailsAct, &QAction::triggered, this, &MainWindow::showDetailsForSelection);
    m_sellAct = new QAction(tr("Mark as sold…"), this);
    connect(m_sellAct, &QAction::triggered, this, &MainWindow::sellSelected);
    m_damageAct = new QAction(tr("Report damage…"), this);
    connect(m_damageAct, &QAction::triggered, this, &MainWindow::reportDamage);
    m_photoAct = new QAction(tr("Change photo…"), this);
    connect(m_photoAct, &QAction::triggered, this, &MainWindow::changePhoto);
    m_deleteAct = new QAction(tr("Delete…"), this);
    m_deleteAct->setShortcut(QKeySequence::Delete);
    connect(m_deleteAct, &QAction::triggered, this, &MainWindow::deleteSelected);
}

// --------------------------------------------------------------- UI building

QWidget *MainWindow::buildDashboard()
{
    auto *page = new QWidget;

    auto *cards = new QHBoxLayout;
    cards->addWidget(makeCard(tr("In stock"), true, &m_cardStock));
    cards->addWidget(makeCard(tr("Sold"), false, &m_cardSold));
    cards->addWidget(makeCard(tr("Damaged in stock"), false, &m_cardDamaged));
    cards->addWidget(makeCard(tr("Packages"), false, &m_cardPackages));
    cards->addWidget(makeCard(tr("Total items"), false, &m_cardTotal));

    m_categoryModel = new QStandardItemModel(this);
    m_categoryModel->setHorizontalHeaderLabels({tr("Category"), tr("In stock"), tr("Sold"), tr("Damaged")});
    m_categoryTable = new QTableView;
    m_categoryTable->setModel(m_categoryModel);
    setupTable(m_categoryTable);
    m_categoryTable->horizontalHeader()->setMinimumSectionSize(50);
    m_categoryTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_salesModel = new QStandardItemModel(this);
    m_salesModel->setHorizontalHeaderLabels({tr("Sold on"), tr("Item"), tr("Model"), tr("Customer")});
    m_salesTable = new QTableView;
    m_salesTable->setModel(m_salesModel);
    setupTable(m_salesTable);
    m_salesTable->horizontalHeader()->setMinimumSectionSize(50);
    m_salesTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_salesTable->setSortingEnabled(false);

    auto *catBox = new QGroupBox(tr("Stock by category"));
    auto *catLayout = new QVBoxLayout(catBox);
    catLayout->addWidget(m_categoryTable);
    auto *salesBox = new QGroupBox(tr("Recent sales"));
    auto *salesLayout = new QVBoxLayout(salesBox);
    salesLayout->addWidget(m_salesTable);

    auto *tables = new QHBoxLayout;
    tables->addWidget(catBox, 1);
    tables->addWidget(salesBox, 1);

    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addLayout(cards);
    layout->addLayout(tables, 1);
    return page;
}

QWidget *MainWindow::buildInventory()
{
    auto *page = new QWidget;

    m_search = new QLineEdit;
    m_search->setPlaceholderText(tr("Search name, model, serial, customer…"));
    m_search->setClearButtonEnabled(true);
    m_filter = new QComboBox;
    m_filter->addItems({tr("All items"), tr("In stock"), tr("Sold"), tr("Damaged")});

    connect(m_search, &QLineEdit::textChanged, this, [this](const QString &t) {
        m_proxy->setText(t);
        updateActions();
    });
    connect(m_filter, &QComboBox::currentIndexChanged, this, [this](int i) {
        m_proxy->setMode(static_cast<ApplianceFilterProxy::Mode>(i));
        updateActions();
    });

    m_table = new QTableView;
    m_table->setModel(m_proxy);
    setupTable(m_table);
    m_table->sortByColumn(ApplianceModel::Id, Qt::AscendingOrder);
    m_table->setContextMenuPolicy(Qt::CustomContextMenu);
    m_table->setColumnWidth(ApplianceModel::Name, 150);
    m_table->setColumnWidth(ApplianceModel::Category, 120);
    m_table->setColumnWidth(ApplianceModel::Model, 100);
    m_table->setColumnWidth(ApplianceModel::Serial, 130);
    m_table->setColumnWidth(ApplianceModel::Price, 150);
    m_table->setColumnWidth(ApplianceModel::Customer, 150);
    m_table->setColumnWidth(ApplianceModel::Added, 130);
    m_table->setColumnWidth(ApplianceModel::SoldOn, 130);

    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this]() { updateActions(); });
    connect(m_table, &QTableView::doubleClicked, this, [this]() { showDetailsForSelection(); });
    connect(m_table, &QWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
        const QModelIndex idx = m_table->indexAt(pos);
        if (!idx.isValid())
            return;
        m_table->selectRow(idx.row());
        QMenu menu(this);
        menu.addAction(m_detailsAct);
        menu.addSeparator();
        menu.addAction(m_sellAct);
        menu.addAction(m_damageAct);
        menu.addAction(m_photoAct);
        menu.addSeparator();
        menu.addAction(m_deleteAct);
        menu.exec(m_table->viewport()->mapToGlobal(pos));
    });
    m_table->addAction(m_deleteAct);

    auto *top = new QHBoxLayout;
    top->addWidget(m_search, 1);
    top->addWidget(m_filter);

    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addLayout(top);
    layout->addWidget(m_table, 1);
    return page;
}

QWidget *MainWindow::buildPackages()
{
    auto *page = new QWidget;
    m_packageModel = new QStandardItemModel(this);
    m_packageModel->setHorizontalHeaderLabels(
        {tr("ID"), tr("Name"), tr("Model"), tr("Category"), tr("Created"), tr("Units"), tr("In stock"), tr("Damaged")});
    m_packageTable = new QTableView;
    m_packageTable->setModel(m_packageModel);
    setupTable(m_packageTable);
    connect(m_packageTable, &QTableView::doubleClicked, this, &MainWindow::openPackage);

    auto *hint = new QLabel(tr("Double-click a package to see its units."));
    hint->setObjectName("pageSub");
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_packageTable, 1);
    layout->addWidget(hint);
    return page;
}

// ------------------------------------------------------------------- loading

void MainWindow::setBanner(const QString &message)
{
    m_banner->setText(message);
    m_banner->setVisible(!message.isEmpty());
}

void MainWindow::reload()
{
    if (m_loading)
        return;
    m_loading = true;
    m_pending = 2;
    m_loadFailed = false;
    m_loadError.clear();
    m_loadedItems.clear();
    m_loadedBatches.clear();
    m_connection->setText(tr("Loading from %1…").arg(m_api.baseUrl()));

    m_api.get("/appliances?status=all", this, [this](const QJsonDocument &doc, const QString &error) {
        if (!error.isEmpty()) {
            m_loadFailed = true;
            m_loadError = error;
        } else {
            for (const QJsonValue &v : doc.array())
                m_loadedItems.append(Appliance::fromJson(v.toObject()));
        }
        if (--m_pending == 0)
            finishLoad();
    });
    m_api.get("/batches", this, [this](const QJsonDocument &doc, const QString &error) {
        if (!error.isEmpty()) {
            m_loadFailed = true;
            if (m_loadError.isEmpty())
                m_loadError = error;
        } else {
            for (const QJsonValue &v : doc.array())
                m_loadedBatches.append(Batch::fromJson(v.toObject()));
        }
        if (--m_pending == 0)
            finishLoad();
    });
}

void MainWindow::finishLoad()
{
    m_loading = false;
    if (m_loadFailed) {
        // Keep whatever was loaded before rather than showing an empty app.
        setBanner(tr("Could not reach the server at %1: %2").arg(m_api.baseUrl(), m_loadError));
        m_connection->setText(tr("Offline – showing last loaded data"));
    } else {
        setBanner({});
        const int id = selectedId();
        m_model->setItems(m_loadedItems);
        m_batches = m_loadedBatches;
        refreshDashboard();
        refreshPackages();
        m_connection->setText(tr("Connected to %1 · updated %2")
                                  .arg(m_api.baseUrl(), QTime::currentTime().toString("hh:mm:ss")));
        if (id > 0) {
            for (int r = 0; r < m_proxy->rowCount(); ++r) {
                if (m_proxy->index(r, ApplianceModel::Id).data(Qt::UserRole).toInt() == id) {
                    m_table->selectRow(r);
                    break;
                }
            }
        }
    }
    m_count->setText(tr("%1 shown / %2 total").arg(m_proxy->rowCount()).arg(m_model->rowCount()));
    updateActions();
    if (m_firstLoadDone) {
        auto fn = std::move(m_firstLoadDone);
        m_firstLoadDone = nullptr;
        fn();
    }
}

void MainWindow::refreshDashboard()
{
    const auto &items = m_model->items();
    int inStock = 0, sold = 0, damaged = 0;
    struct Counts { int stock = 0, sold = 0, damaged = 0; };
    QMap<QString, Counts> byCategory;
    for (const Appliance &a : items) {
        Counts &c = byCategory[a.category.isEmpty() ? tr("Other") : a.category];
        if (a.sold) {
            ++sold;
            ++c.sold;
        } else {
            ++inStock;
            ++c.stock;
            if (a.damaged) {
                ++damaged;
                ++c.damaged;
            }
        }
    }
    m_cardStock->setText(QString::number(inStock));
    m_cardSold->setText(QString::number(sold));
    m_cardDamaged->setText(QString::number(damaged));
    m_cardPackages->setText(QString::number(m_batches.size()));
    m_cardTotal->setText(QString::number(items.size()));

    auto numItem = [](int v) {
        auto *it = new QStandardItem;
        it->setData(v, Qt::DisplayRole);
        return it;
    };
    m_categoryModel->removeRows(0, m_categoryModel->rowCount());
    for (auto it = byCategory.cbegin(); it != byCategory.cend(); ++it) {
        m_categoryModel->appendRow({new QStandardItem(it.key()), numItem(it->stock), numItem(it->sold),
                                    numItem(it->damaged)});
    }
    m_categoryTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_categoryTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);

    QVector<Appliance> sales;
    for (const Appliance &a : items) {
        if (a.sold)
            sales.append(a);
    }
    std::sort(sales.begin(), sales.end(), [](const Appliance &x, const Appliance &y) { return x.soldAt > y.soldAt; });
    m_salesModel->removeRows(0, m_salesModel->rowCount());
    for (int i = 0; i < std::min<qsizetype>(sales.size(), 15); ++i) {
        const Appliance &a = sales.at(i);
        m_salesModel->appendRow({new QStandardItem(fmtDate(a.soldAt)), new QStandardItem(a.name),
                                 new QStandardItem(a.model), new QStandardItem(a.customerName)});
    }
    m_salesTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_salesTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
}

void MainWindow::refreshPackages()
{
    m_packageModel->removeRows(0, m_packageModel->rowCount());
    auto numItem = [](int v) {
        auto *it = new QStandardItem;
        it->setData(v, Qt::DisplayRole);
        return it;
    };
    for (const Batch &b : m_batches) {
        m_packageModel->appendRow({numItem(b.id), new QStandardItem(b.name), new QStandardItem(b.model),
                                   new QStandardItem(b.category), new QStandardItem(fmtDate(b.createdAt)),
                                   numItem(b.total), numItem(b.inStock), numItem(b.damaged)});
    }
    m_packageTable->resizeColumnsToContents();
    m_packageTable->horizontalHeader()->setStretchLastSection(true);
    m_packageTable->sortByColumn(0, Qt::AscendingOrder);
}

void MainWindow::openPackage(const QModelIndex &index)
{
    const int id = m_packageModel->index(index.row(), 0).data().toInt();
    for (const Batch &b : m_batches) {
        if (b.id == id) {
            PackageDialog dialog(m_api, b, this);
            connect(&dialog, &PackageDialog::unitActivated, this, [this, &dialog](const Appliance &item) {
                // An action reloads the list, so the package view would be stale; close it.
                if (showDetails(item))
                    dialog.accept();
            });
            dialog.exec();
            return;
        }
    }
}

// ---------------------------------------------------------------- selection

int MainWindow::selectedId() const
{
    if (!m_table)
        return 0;
    const QModelIndexList rows = m_table->selectionModel()->selectedRows(ApplianceModel::Id);
    return rows.isEmpty() ? 0 : rows.first().data(Qt::UserRole).toInt();
}

const Appliance *MainWindow::applianceById(int id) const
{
    for (const Appliance &a : m_model->items()) {
        if (a.id == id)
            return &a;
    }
    return nullptr;
}

const Appliance *MainWindow::selectedAppliance() const
{
    const int id = selectedId();
    return id > 0 ? applianceById(id) : nullptr;
}

void MainWindow::updateActions()
{
    const Appliance *a = selectedAppliance();
    m_detailsAct->setEnabled(a);
    m_sellAct->setEnabled(a && !a->sold);
    m_damageAct->setEnabled(a && !a->damaged);
    m_photoAct->setEnabled(a);
    m_deleteAct->setEnabled(a);
    m_exportAct->setEnabled(m_proxy->rowCount() > 0);
    if (m_count)
        m_count->setText(tr("%1 shown / %2 total").arg(m_proxy->rowCount()).arg(m_model->rowCount()));
}

// ------------------------------------------------------------------- actions

void MainWindow::report(const QString &error, const QString &success)
{
    if (!error.isEmpty()) {
        QMessageBox::critical(this, tr("Request failed"), error);
        return;
    }
    statusBar()->showMessage(success, 5000);
    reload();
}

bool MainWindow::showDetails(const Appliance &item)
{
    const int id = item.id;
    DetailDialog dialog(m_api, item, this);
    dialog.exec();
    if (dialog.requestedAction() == DetailDialog::None)
        return false;
    if (const Appliance *a = applianceById(id)) {
        runAction(*a, dialog.requestedAction());
        return true;
    }
    return false;
}

void MainWindow::showDetailsForSelection()
{
    if (const Appliance *a = selectedAppliance())
        showDetails(*a);
}

void MainWindow::runAction(const Appliance &item, int action)
{
    // Copy: the model is replaced when the list reloads.
    const Appliance copy = item;
    const QString base = QStringLiteral("/appliances/%1").arg(copy.id);
    switch (action) {
    case DetailDialog::Sell: {
        if (copy.sold)
            return;
        SellDialog dialog(copy, this);
        if (dialog.exec() != QDialog::Accepted)
            return;
        m_api.patchJson(base + "/sell", dialog.payload(), this,
                        [this](const QJsonDocument &, const QString &error) { report(error, tr("Marked as sold")); });
        break;
    }
    case DetailDialog::Damage: {
        bool ok = false;
        const QString note = QInputDialog::getMultiLineText(this, tr("Report damage"),
                                                            tr("Describe the damage to %1:").arg(copy.name),
                                                            copy.damageNote, &ok)
                                 .trimmed();
        if (!ok)
            return;
        if (note.isEmpty()) {
            QMessageBox::warning(this, tr("Report damage"), tr("A damage description is required."));
            return;
        }
        m_api.patchJson(base + "/damage", QJsonObject{{"damage_note", note}}, this,
                        [this](const QJsonDocument &, const QString &error) { report(error, tr("Damage recorded")); });
        break;
    }
    case DetailDialog::SetPrice: {
        bool ok = false;
        QString text = QInputDialog::getText(
            this, tr("Set price"),
            tr("Price of %1 in rupees (₹). Leave empty to clear:").arg(copy.name), QLineEdit::Normal,
            copy.hasPrice() ? QString::number(copy.price, 'f', 2).remove(QRegularExpression("\\.?0+$")) : QString(),
            &ok);
        if (!ok)
            return;
        text = text.trimmed();
        QJsonValue value; // null clears the price
        if (!text.isEmpty()) {
            double amount = 0;
            if (!Util::parseRupees(text, &amount)) {
                QMessageBox::warning(this, tr("Set price"), tr("Enter a valid amount, for example 12999 or 12999.50."));
                return;
            }
            value = amount;
        }
        m_api.patchJson(base + "/price", QJsonObject{{"price", value}}, this,
                        [this](const QJsonDocument &, const QString &error) { report(error, tr("Price saved")); });
        break;
    }
    case DetailDialog::ChangePhoto: {
        const QString path = QFileDialog::getOpenFileName(this, tr("Choose a product photo"), QString(),
                                                          tr("Images (*.jpg *.jpeg *.png *.bmp *.webp *.heic)"));
        if (path.isEmpty())
            return;
        const QByteArray jpeg = Util::jpegFromFile(path);
        if (jpeg.isEmpty()) {
            QMessageBox::warning(this, tr("Photo"), tr("That file could not be read as an image."));
            return;
        }
        m_api.putBytes(base + "/image", jpeg, this,
                       [this](const QJsonDocument &, const QString &error) { report(error, tr("Photo updated")); });
        break;
    }
    case DetailDialog::Delete: {
        QMessageBox box(QMessageBox::Warning, tr("Delete item"),
                        tr("Permanently delete \"%1\" (serial %2)? This cannot be undone.").arg(copy.name, copy.serial),
                        QMessageBox::Cancel, this);
        QPushButton *del = box.addButton(tr("Delete"), QMessageBox::DestructiveRole);
        box.setDefaultButton(QMessageBox::Cancel);
        box.exec();
        if (box.clickedButton() != del)
            return;
        m_api.remove(base, this,
                     [this](const QJsonDocument &, const QString &error) { report(error, tr("Item deleted")); });
        break;
    }
    default:
        break;
    }
}

void MainWindow::sellSelected()
{
    if (const Appliance *a = selectedAppliance())
        runAction(*a, DetailDialog::Sell);
}

void MainWindow::reportDamage()
{
    if (const Appliance *a = selectedAppliance())
        runAction(*a, DetailDialog::Damage);
}

void MainWindow::changePhoto()
{
    if (const Appliance *a = selectedAppliance())
        runAction(*a, DetailDialog::ChangePhoto);
}

void MainWindow::deleteSelected()
{
    if (const Appliance *a = selectedAppliance())
        runAction(*a, DetailDialog::Delete);
}

void MainWindow::exportCsv()
{
    const QString suggested = QStringLiteral("inventory-%1.csv").arg(QDate::currentDate().toString("yyyy-MM-dd"));
    const QString path = QFileDialog::getSaveFileName(this, tr("Export visible rows"), suggested,
                                                      tr("CSV files (*.csv)"));
    if (path.isEmpty())
        return;
    const QString error = Util::writeCsv(path, *m_proxy);
    if (!error.isEmpty())
        QMessageBox::critical(this, tr("Export failed"), error);
    else
        statusBar()->showMessage(tr("Exported %1 rows to %2").arg(m_proxy->rowCount()).arg(path), 6000);
}

void MainWindow::openSettings()
{
    SettingsDialog dialog(m_api, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    m_api.setBaseUrl(dialog.serverUrl());
    QSettings().setValue("serverUrl", m_api.baseUrl());
    reload();
}
