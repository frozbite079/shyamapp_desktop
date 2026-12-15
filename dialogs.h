#pragma once

#include "apiclient.h"
#include "appliancemodel.h"
#include "models.h"

#include <QDialog>
#include <QJsonObject>
#include <QPixmap>

class QCheckBox;
class QComboBox;
class QDateTimeEdit;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTableView;

/// Customer details for marking an item as sold.
class SellDialog : public QDialog
{
    Q_OBJECT
public:
    explicit SellDialog(const Appliance &item, QWidget *parent = nullptr);
    QJsonObject payload() const;

protected:
    void accept() override;

private:
    QLineEdit *m_name;
    QLineEdit *m_phone;
    QLineEdit *m_email;
    QPlainTextEdit *m_address;
    QDateTimeEdit *m_soldAt;
};

/// Server address, with a connection test.
class SettingsDialog : public QDialog
{
    Q_OBJECT
public:
    SettingsDialog(ApiClient &api, QWidget *parent = nullptr);
    QString serverUrl() const;

protected:
    void accept() override;

private:
    void testConnection();

    ApiClient &m_api;
    QLineEdit *m_url;
    QLabel *m_status;
};

/// Full details and photo for one item, with the available actions.
class DetailDialog : public QDialog
{
    Q_OBJECT
public:
    enum Action { None, Sell, Damage, ChangePhoto, SetPrice, Delete };

    DetailDialog(ApiClient &api, const Appliance &item, QWidget *parent = nullptr);
    Action requestedAction() const { return m_action; }

private:
    void request(Action action);
    void showFullSize();

    Action m_action = None;
    QLabel *m_photo;
    QPushButton *m_fullSize;
    QPixmap m_pixmap;
};

/// The units that belong to one package.
class PackageDialog : public QDialog
{
    Q_OBJECT
public:
    PackageDialog(ApiClient &api, const Batch &batch, QWidget *parent = nullptr);

signals:
    /// A unit was double-clicked; the receiver shows its details.
    void unitActivated(const Appliance &item);

private:
    ApplianceModel *m_model;
    QLabel *m_status;
};
