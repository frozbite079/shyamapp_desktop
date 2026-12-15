#include "dialogs.h"

#include "logindialog.h"

#include <QDateTimeEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QTableView>
#include <QVBoxLayout>

namespace {
QJsonValue textOrNull(const QString &text)
{
    const QString t = text.trimmed();
    return t.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(t);
}
} // namespace

// -------------------------------------------------------------- SellDialog

SellDialog::SellDialog(const Appliance &item, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Sell %1").arg(item.name));
    setMinimumWidth(420);

    m_name = new QLineEdit;
    m_phone = new QLineEdit;
    m_email = new QLineEdit;
    m_address = new QPlainTextEdit;
    m_address->setFixedHeight(64);
    m_soldAt = new QDateTimeEdit(QDateTime::currentDateTime());
    m_soldAt->setCalendarPopup(true);
    m_soldAt->setDisplayFormat("dd MMM yyyy, hh:mm");

    auto *form = new QFormLayout;
    form->addRow(new QLabel(tr("<b>%1</b> · %2 · %3").arg(item.name.toHtmlEscaped(), item.model.toHtmlEscaped(),
                                                          item.serial.toHtmlEscaped())));
    form->addRow(tr("Customer name *"), m_name);
    form->addRow(tr("Phone *"), m_phone);
    form->addRow(tr("Email"), m_email);
    form->addRow(tr("Address"), m_address);
    form->addRow(tr("Sold on"), m_soldAt);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Save)->setText(tr("Mark as sold"));
    connect(buttons, &QDialogButtonBox::accepted, this, &SellDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);
}

void SellDialog::accept()
{
    if (m_name->text().trimmed().isEmpty() || m_phone->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, tr("Missing details"), tr("Customer name and phone are required."));
        return;
    }
    QDialog::accept();
}

QJsonObject SellDialog::payload() const
{
    QJsonObject o;
    o["customer_name"] = m_name->text().trimmed();
    o["customer_phone"] = m_phone->text().trimmed();
    o["customer_email"] = textOrNull(m_email->text());
    o["customer_address"] = textOrNull(m_address->toPlainText());
    o["sold_at"] = m_soldAt->dateTime().toString(Qt::ISODate);
    return o;
}

// ---------------------------------------------------------- SettingsDialog

SettingsDialog::SettingsDialog(ApiClient &api, QWidget *parent)
    : QDialog(parent)
    , m_api(api)
{
    setWindowTitle(tr("Server settings"));
    setMinimumWidth(460);

    m_url = new QLineEdit(api.baseUrl());
    m_url->setPlaceholderText("http://44.220.142.216:8000");
    m_status = new QLabel;
    m_status->setWordWrap(true);
    auto *test = new QPushButton(tr("Test connection"));
    connect(test, &QPushButton::clicked, this, &SettingsDialog::testConnection);

    auto *row = new QHBoxLayout;
    row->addWidget(test);
    row->addWidget(m_status, 1);

    auto *form = new QFormLayout;
    form->addRow(tr("Server address"), m_url);
    form->addRow(QString(), new QLabel(tr("The Shyam Inventory API that the mobile app uses.")));

    auto *changePw = new QPushButton(tr("Change password…"));
    connect(changePw, &QPushButton::clicked, this, [this]() { ChangePasswordDialog(this).exec(); });

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &SettingsDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addLayout(row);
    layout->addSpacing(8);
    layout->addWidget(changePw, 0, Qt::AlignLeft);
    layout->addWidget(buttons);
}

QString SettingsDialog::serverUrl() const
{
    return ApiClient::normalizeUrl(m_url->text());
}

void SettingsDialog::accept()
{
    const QString url = serverUrl();
    if (!url.startsWith("http://") && !url.startsWith("https://")) {
        QMessageBox::warning(this, tr("Server address"), tr("Enter an address such as http://44.220.142.216:8000"));
        return;
    }
    QDialog::accept();
}

void SettingsDialog::testConnection()
{
    const QString url = serverUrl();
    if (!url.startsWith("http://") && !url.startsWith("https://")) {
        m_status->setText(tr("Enter a valid address first."));
        return;
    }
    // Probe with a throwaway client so the saved address is untouched.
    auto *probe = new ApiClient(this);
    probe->setBaseUrl(url);
    m_status->setText(tr("Connecting…"));
    probe->get("/health", this, [this, probe](const QJsonDocument &doc, const QString &error) {
        probe->deleteLater();
        if (!error.isEmpty()) {
            m_status->setText(tr("<span style='color:#d32f2f'>Cannot connect: %1</span>").arg(error.toHtmlEscaped()));
            return;
        }
        const bool ok = doc.object().value("status").toString() == "ok";
        m_status->setText(ok ? tr("<span style='color:#2e7d32'>Connected</span>")
                             : tr("<span style='color:#d32f2f'>Not a Shyam Inventory server</span>"));
    });
}

// ------------------------------------------------------------ DetailDialog

DetailDialog::DetailDialog(ApiClient &api, const Appliance &item, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("%1 – details").arg(item.name));
    setMinimumWidth(720);

    m_photo = new QLabel(item.imageUrl.isEmpty() ? tr("No photo") : tr("Loading photo…"));
    m_photo->setAlignment(Qt::AlignCenter);
    m_photo->setFixedSize(300, 300);
    m_photo->setFrameShape(QFrame::StyledPanel);
    m_fullSize = new QPushButton(tr("View full size"));
    m_fullSize->setEnabled(false);
    connect(m_fullSize, &QPushButton::clicked, this, &DetailDialog::showFullSize);

    auto *left = new QVBoxLayout;
    left->addWidget(m_photo);
    left->addWidget(m_fullSize);
    left->addStretch();

    auto addRow = [](QFormLayout *form, const QString &label, const QString &value) {
        if (value.isEmpty())
            return;
        auto *v = new QLabel(value);
        v->setTextInteractionFlags(Qt::TextSelectableByMouse);
        v->setWordWrap(true);
        form->addRow(label, v);
    };
    auto fmt = [](const QDateTime &dt) { return dt.isValid() ? dt.toString("dd MMM yyyy, hh:mm") : QString(); };

    auto *form = new QFormLayout;
    form->addRow(new QLabel(QStringLiteral("<h3>%1</h3>").arg(item.name.toHtmlEscaped())));
    addRow(form, tr("Status"), item.statusText());
    addRow(form, tr("Price"), item.hasPrice() ? item.priceText() : tr("Not set"));
    addRow(form, tr("Category"), item.category);
    addRow(form, tr("Model"), item.model);
    addRow(form, tr("Serial number"), item.serial);
    addRow(form, tr("Type"), item.type);
    addRow(form, tr("Color"), item.color);
    addRow(form, tr("Capacity"), item.capacity.isEmpty() ? QString() : item.capacity + " L");
    addRow(form, tr("Package"), item.batchId > 0 ? QStringLiteral("#%1").arg(item.batchId) : QString());
    addRow(form, tr("Added"), fmt(item.createdAt));
    if (item.damaged)
        addRow(form, tr("Damage"), item.damageNote.isEmpty() ? tr("Damaged") : item.damageNote);
    if (item.sold) {
        addRow(form, tr("Sold on"), fmt(item.soldAt));
        addRow(form, tr("Customer"), item.customerName);
        addRow(form, tr("Phone"), item.customerPhone);
        addRow(form, tr("Email"), item.customerEmail);
        addRow(form, tr("Address"), item.customerAddress);
    }

    auto *sell = new QPushButton(tr("Mark as sold…"));
    sell->setEnabled(!item.sold);
    auto *damage = new QPushButton(tr("Report damage…"));
    damage->setEnabled(!item.damaged);
    auto *price = new QPushButton(tr("Set price…"));
    auto *photo = new QPushButton(tr("Change photo…"));
    auto *del = new QPushButton(tr("Delete…"));
    auto *close = new QPushButton(tr("Close"));
    close->setDefault(true);
    connect(sell, &QPushButton::clicked, this, [this]() { request(Sell); });
    connect(damage, &QPushButton::clicked, this, [this]() { request(Damage); });
    connect(price, &QPushButton::clicked, this, [this]() { request(SetPrice); });
    connect(photo, &QPushButton::clicked, this, [this]() { request(ChangePhoto); });
    connect(del, &QPushButton::clicked, this, [this]() { request(Delete); });
    connect(close, &QPushButton::clicked, this, &QDialog::reject);

    auto *actions = new QHBoxLayout;
    actions->addWidget(sell);
    actions->addWidget(damage);
    actions->addWidget(price);
    actions->addWidget(photo);
    actions->addWidget(del);
    actions->addStretch();
    actions->addWidget(close);

    auto *top = new QHBoxLayout;
    top->addLayout(left);
    top->addLayout(form, 1);
    auto *layout = new QVBoxLayout(this);
    layout->addLayout(top);
    layout->addLayout(actions);

    if (!item.imageUrl.isEmpty()) {
        api.fetchImage(item.imageUrl, this, [this](const QPixmap &pixmap, const QString &error) {
            if (!error.isEmpty()) {
                m_photo->setText(tr("Photo unavailable"));
                return;
            }
            m_pixmap = pixmap;
            m_photo->setPixmap(pixmap.scaled(m_photo->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
            m_fullSize->setEnabled(true);
        });
    }
}

void DetailDialog::request(Action action)
{
    m_action = action;
    accept();
}

void DetailDialog::showFullSize()
{
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Photo"));
    auto *label = new QLabel;
    label->setPixmap(m_pixmap);
    auto *scroll = new QScrollArea;
    scroll->setWidget(label);
    auto *layout = new QVBoxLayout(&dialog);
    layout->addWidget(scroll);
    const QSize avail = screen()->availableGeometry().size() * 0.8;
    dialog.resize(m_pixmap.size().boundedTo(avail) + QSize(24, 24));
    dialog.exec();
}

// ----------------------------------------------------------- PackageDialog

PackageDialog::PackageDialog(ApiClient &api, const Batch &batch, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Package #%1 – %2").arg(batch.id).arg(batch.name));
    resize(900, 480);

    m_model = new ApplianceModel(this);
    auto *proxy = new ApplianceFilterProxy(this);
    proxy->setSourceModel(m_model);
    auto *table = new QTableView;
    table->setModel(proxy);
    table->setSortingEnabled(true);
    table->setAlternatingRowColors(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setStretchLastSection(true);
    table->hideColumn(ApplianceModel::Customer);
    table->hideColumn(ApplianceModel::SoldOn);
    table->hideColumn(ApplianceModel::Package);
    connect(table, &QTableView::doubleClicked, this, [this, proxy](const QModelIndex &index) {
        const QModelIndex src = proxy->mapToSource(index);
        if (src.isValid())
            emit unitActivated(m_model->at(src.row()));
    });

    m_status = new QLabel(tr("Loading…"));
    auto *summary = new QLabel(tr("%1 · %2 · %3 units, %4 in stock, %5 damaged")
                                   .arg(batch.model, batch.category)
                                   .arg(batch.total)
                                   .arg(batch.inStock)
                                   .arg(batch.damaged));
    auto *hint = new QLabel(tr("Double-click a unit to see its details."));
    hint->setObjectName("pageSub");
    auto *close = new QPushButton(tr("Close"));
    connect(close, &QPushButton::clicked, this, &QDialog::accept);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(summary);
    layout->addWidget(table, 1);
    layout->addWidget(m_status);
    layout->addWidget(hint);
    layout->addWidget(close, 0, Qt::AlignRight);

    api.get(QStringLiteral("/batches/%1/appliances").arg(batch.id), this,
            [this, table](const QJsonDocument &doc, const QString &error) {
                if (!error.isEmpty()) {
                    m_status->setText(tr("<span style='color:#d32f2f'>Could not load units: %1</span>")
                                          .arg(error.toHtmlEscaped()));
                    return;
                }
                QVector<Appliance> items;
                for (const QJsonValue &v : doc.array())
                    items.append(Appliance::fromJson(v.toObject()));
                m_model->setItems(items);
                m_status->setText(tr("%1 unit(s)").arg(items.size()));
                table->resizeColumnsToContents();
            });
}
