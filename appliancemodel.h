#pragma once

#include "models.h"

#include <QAbstractTableModel>
#include <QSortFilterProxyModel>
#include <QVector>

class ApplianceModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    enum Column {
        Id,
        Name,
        Category,
        Model,
        Serial,
        Color,
        Price,
        Status,
        Customer,
        Added,
        SoldOn,
        Package,
        ColumnCount
    };

    explicit ApplianceModel(QObject *parent = nullptr);

    void setItems(const QVector<Appliance> &items);
    const QVector<Appliance> &items() const { return m_items; }
    const Appliance &at(int row) const { return m_items.at(row); }

    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    static QString columnTitle(int column);
    static QString cellText(const Appliance &a, int column);

private:
    QVector<Appliance> m_items;
};

/// Filters by stock state and free text; sorts on typed values rather than text.
class ApplianceFilterProxy : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    enum Mode { All, InStock, Sold, Damaged };

    explicit ApplianceFilterProxy(QObject *parent = nullptr);

    void setMode(Mode mode);
    void setText(const QString &text);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    Mode m_mode = All;
    QString m_text;
};
