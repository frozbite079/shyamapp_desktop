#include "appliancemodel.h"

#include <QColor>

namespace {
QString formatDate(const QDateTime &dt)
{
    return dt.isValid() ? dt.toString("dd MMM yyyy, hh:mm") : QString();
}
} // namespace

ApplianceModel::ApplianceModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

void ApplianceModel::setItems(const QVector<Appliance> &items)
{
    beginResetModel();
    m_items = items;
    endResetModel();
}

int ApplianceModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_items.size();
}

int ApplianceModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QString ApplianceModel::columnTitle(int column)
{
    switch (column) {
    case Id: return tr("ID");
    case Name: return tr("Name");
    case Category: return tr("Category");
    case Model: return tr("Model");
    case Serial: return tr("Serial number");
    case Color: return tr("Color");
    case Price: return tr("Price (₹)");
    case Status: return tr("Status");
    case Customer: return tr("Customer");
    case Added: return tr("Added");
    case SoldOn: return tr("Sold on");
    case Package: return tr("Package");
    }
    return {};
}

QString ApplianceModel::cellText(const Appliance &a, int column)
{
    switch (column) {
    case Id: return QString::number(a.id);
    case Name: return a.name;
    case Category: return a.category;
    case Model: return a.model;
    case Serial: return a.serial;
    case Color: return a.color;
    case Price: return a.priceText();
    case Status: return a.statusText();
    case Customer:
        if (!a.sold)
            return {};
        return a.customerPhone.isEmpty() ? a.customerName
                                         : QStringLiteral("%1 (%2)").arg(a.customerName, a.customerPhone);
    case Added: return formatDate(a.createdAt);
    case SoldOn: return formatDate(a.soldAt);
    case Package: return a.batchId > 0 ? QStringLiteral("#%1").arg(a.batchId) : QString();
    }
    return {};
}

QVariant ApplianceModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size())
        return {};
    const Appliance &a = m_items.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
        return cellText(a, index.column());
    case Qt::UserRole: // sort key
        switch (index.column()) {
        case Id: return a.id;
        case Price: return a.price;
        case Added: return a.createdAt;
        case SoldOn: return a.soldAt;
        case Package: return a.batchId;
        default: return cellText(a, index.column());
        }
    case Qt::ForegroundRole:
        if (a.damaged && !a.sold)
            return QColor(0xd3, 0x2f, 0x2f);
        return {};
    case Qt::ToolTipRole:
        if (a.damaged)
            return tr("Damaged: %1").arg(a.damageNote);
        return {};
    default:
        return {};
    }
}

QVariant ApplianceModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole)
        return columnTitle(section);
    return QAbstractTableModel::headerData(section, orientation, role);
}

ApplianceFilterProxy::ApplianceFilterProxy(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setSortRole(Qt::UserRole);
    setSortCaseSensitivity(Qt::CaseInsensitive);
}

void ApplianceFilterProxy::setMode(Mode mode)
{
    beginFilterChange();
    m_mode = mode;
    endFilterChange();
}

void ApplianceFilterProxy::setText(const QString &text)
{
    beginFilterChange();
    m_text = text.trimmed();
    endFilterChange();
}

bool ApplianceFilterProxy::filterAcceptsRow(int sourceRow, const QModelIndex &) const
{
    const auto *model = static_cast<const ApplianceModel *>(sourceModel());
    const Appliance &a = model->at(sourceRow);
    switch (m_mode) {
    case InStock:
        if (a.sold)
            return false;
        break;
    case Sold:
        if (!a.sold)
            return false;
        break;
    case Damaged:
        if (!a.damaged)
            return false;
        break;
    case All:
        break;
    }
    if (m_text.isEmpty())
        return true;
    for (int c = 0; c < ApplianceModel::ColumnCount; ++c) {
        if (ApplianceModel::cellText(a, c).contains(m_text, Qt::CaseInsensitive))
            return true;
    }
    return a.customerEmail.contains(m_text, Qt::CaseInsensitive)
           || a.damageNote.contains(m_text, Qt::CaseInsensitive);
}
