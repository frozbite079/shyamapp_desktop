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
#include <QLineEdit>
#include <QMap>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QStandardItemModel>
#include <QStatusBar>
#include <QTableView>
#include <QTabWidget>
#include <QTimer>
#include <QToolBar>
#include <QVBoxLayout>

#include <algorithm>

namespace {
constexpr int kAutoRefreshMs = 60 * 1000;

QString fmtDate(const QDateTime &dt)
{
    return dt.isValid() ? dt.toString("dd MMM yyyy, hh:mm") : QString();
}

void setupTable(QTableView *table)
{
    table->setAlternatingRowColors(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSortingEnabled(true);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setStretchLastSection(true);
}

QLabel *makeCard(QWidget *parent, const QString &title, const QString &color, QLabel **valueOut)
{
    auto *card = new QLabel(parent);
    card->setFrameShape(QFrame::StyledPanel);
    card->setMinimumHeight(86);
    auto *layout = new QVBoxLayout(card);
    auto *value = new QLabel("–");
    value->setStyleSheet(QStringLiteral("font-size: 30px; font-weight: 600; color: %1;").arg(color));
    auto *label = new QLabel(title);
    label->setStyleSheet("color: gray;");
    layout->addWidget(value);
    layout->addWidget(label);
    *valueOut = value;
    return card;
}
} // namespace

MainWindow::MainWindow(const QString &serverUrl, QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("Shyam Inventory – Admin"));
    resize(1180, 720);
    m_api.setBaseUrl(serverUrl);

    m_model = new ApplianceModel(this);
    m_proxy = new ApplianceFilterProxy(this);
    m_proxy->setSourceModel(m_model);

    buildActions();

    m_banner = new QLabel;
    m_banner->setWordWrap(true);
    m_banner->setStyleSheet("background:#fdecea; color:#b71c1c; padding:8px; border:1px solid #f5c6cb;");
    m_banner->hide();

    m_tabs = new QTabWidget;
    m_tabs->addTab(buildDashboard(), tr("Dashboard"));
    m_tabs->addTab(buildInventory(), tr("Inventory"));
    m_tabs->addTab(buildPackages(), tr("Packages"));

    auto *central = new QWidget;
    auto *layout = new QVBoxLayout(central);
    layout->addWidget(m_banner);
    layout->addWidget(m_tabs, 1);
    setCentralWidget(central);

    m_connection = new QLabel;
    m_count = new QLabel;
    statusBar()->addWidget(m_connection, 1);
    statusBar()->addPermanentWidget(m_count);

    auto *bar = addToolBar(tr("Main"));
    bar->setMovable(false);
    bar->setToolButtonStyle(Qt::ToolButtonTextOnly);
    bar->addAction(m_refreshAct);
    bar->addAction(m_addAct);
    bar->addAction(m_exportAct);
    bar->addSeparator();
    bar->addAction(m_settingsAct);

    m_timer = new QTimer(this);
    m_timer->setInterval(kAutoRefreshMs);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::reload);
    m_timer->start();

    updateActions();
    QTimer::singleShot(0, this, &MainWindow::reload);
}

void MainWindow::buildActions()
{
    m_refreshAct = new QAction(tr("Refresh"), this);
    m_refreshAct->setShortcuts({QKeySequence::Refresh, QKeySequence(Qt::CTRL | Qt::Key_R)});
    connect(m_refreshAct, &QAction::triggered, this, &MainWindow::reload);

    m_addAct = new QAction(tr("Add item…"), this);
    m_addAct->setShortcut(QKeySequence::New);
    connect(m_addAct, &QAction::triggered, this, &MainWindow::addItem);

    m_exportAct = new QAction(tr("Export CSV…"), this);
    m_exportAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_E));
    connect(m_exportAct, &QAction::triggered, this, &MainWindow::exportCsv);

    m_settingsAct = new QAction(tr("Settings…"), this);
    m_settingsAct->setShortcut(QKeySequence::Preferences);
    connect(m_settingsAct, &QAction::triggered, this, &MainWindow::openSettings);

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
    cards->addWidget(makeCard(page, tr("In stock"), "#1565c0", &m_cardStock));
    cards->addWidget(makeCard(page, tr("Sold"), "#2e7d32", &m_cardSold));
    cards->addWidget(makeCard(page, tr("Damaged in stock"), "#d32f2f", &m_cardDamaged));
    cards->addWidget(makeCard(page, tr("Packages"), "#6a1b9a", &m_cardPackages));
    cards->addWidget(makeCard(page, tr("Total items"), "#37474f", &m_cardTotal));

    m_categoryModel = new QStandardItemModel(this);
    m_categoryModel->setHorizontalHeaderLabels({tr("Category"), tr("In stock"), tr("Sold"), tr("Damaged")});
    m_categoryTable = new QTableView;
    m_categoryTable->setModel(m_categoryModel);
    setupTable(m_categoryTable);

    m_salesModel = new QStandardItemModel(this);
    m_salesModel->setHorizontalHeaderLabels({tr("Sold on"), tr("Item"), tr("Model"), tr("Customer")});
    m_salesTable = new QTableView;
    m_salesTable->setModel(m_salesModel);
    setupTable(m_salesTable);
    m_salesTable->setSortingEnabled(false);

    auto *catBox = new QGroupBox(tr("Stock by category"));
    auto *catLayout = new QVBoxLayout(catBox);
    catLayout->addWidget(m_categoryTable);
    auto *salesBox = new QGroupBox(tr("Recent sales"));
    auto *salesLayout = new QVBoxLayout(salesBox);
    salesLayout->addWidget(m_salesTable);

    auto *tables = new QHBoxLayout;
    tables->addWidget(catBox, 2);
    tables->addWidget(salesBox, 3);

    auto *layout = new QVBoxLayout(page);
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
    m_table->sortByColumn(ApplianceModel::Id, Qt::DescendingOrder);
    m_table->setContextMenuPolicy(Qt::CustomContextMenu);
    m_table->setColumnWidth(ApplianceModel::Name, 190);
    m_table->setColumnWidth(ApplianceModel::Category, 140);
    m_table->setColumnWidth(ApplianceModel::Model, 130);
    m_table->setColumnWidth(ApplianceModel::Serial, 150);
    m_table->setColumnWidth(ApplianceModel::Customer, 170);
    m_table->setColumnWidth(ApplianceModel::Added, 140);
    m_table->setColumnWidth(ApplianceModel::SoldOn, 140);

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
    hint->setStyleSheet("color: gray;");
    auto *layout = new QVBoxLayout(page);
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
    m_categoryTable->resizeColumnsToContents();
    m_categoryTable->horizontalHeader()->setStretchLastSection(true);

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
    m_salesTable->resizeColumnsToContents();
    m_salesTable->horizontalHeader()->setStretchLastSection(true);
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
    m_packageTable->sortByColumn(0, Qt::DescendingOrder);
}

void MainWindow::openPackage(const QModelIndex &index)
{
    const int id = m_packageModel->index(index.row(), 0).data().toInt();
    for (const Batch &b : m_batches) {
        if (b.id == id) {
            PackageDialog dialog(m_api, b, this);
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

void MainWindow::addItem()
{
    AddItemDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    const QJsonObject payload = dialog.payload();
    const QString serial = dialog.serial();

    auto create = [this, payload]() {
        m_api.postJson("/appliances", payload, this, [this](const QJsonDocument &, const QString &error) {
            report(error, tr("Item added"));
        });
    };

    // The server does not enforce unique serials, so warn before duplicating.
    m_api.get("/appliances/serial-exists?serial=" + QString::fromLatin1(QUrl::toPercentEncoding(serial)), this,
              [this, create, serial](const QJsonDocument &doc, const QString &error) {
                  if (error.isEmpty() && doc.object().value("exists").toBool()) {
                      const auto answer = QMessageBox::question(
                          this, tr("Duplicate serial number"),
                          tr("An item with serial number \"%1\" already exists. Save anyway?").arg(serial));
                      if (answer != QMessageBox::Yes)
                          return;
                  }
                  create();
              });
}

void MainWindow::showDetails(const Appliance &item)
{
    const int id = item.id;
    DetailDialog dialog(m_api, item, this);
    dialog.exec();
    if (dialog.requestedAction() == DetailDialog::None)
        return;
    if (const Appliance *a = applianceById(id))
        runAction(*a, dialog.requestedAction());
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
