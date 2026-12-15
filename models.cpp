#include "models.h"

#include "util.h"

#include <QObject>

static QDateTime parseDate(const QJsonValue &v)
{
    return QDateTime::fromString(v.toString(), Qt::ISODate);
}

Appliance Appliance::fromJson(const QJsonObject &o)
{
    Appliance a;
    a.id = o.value("id").toInt();
    a.name = o.value("name").toString();
    a.category = o.value("category").toString();
    a.serial = o.value("serial_number").toString();
    a.model = o.value("model").toString();
    a.type = o.value("type").toString();
    a.color = o.value("color").toString();
    a.capacity = o.value("capacity_liters").toString();
    a.customerName = o.value("customer_name").toString();
    a.customerPhone = o.value("customer_phone").toString();
    a.customerEmail = o.value("customer_email").toString();
    a.customerAddress = o.value("customer_address").toString();
    a.damageNote = o.value("damage_note").toString();
    a.imageUrl = o.value("image_url").toString();
    a.createdAt = parseDate(o.value("created_at"));
    a.soldAt = parseDate(o.value("sold_at"));
    a.sold = o.value("is_sold").toBool();
    a.damaged = o.value("is_damaged").toBool();
    a.batchId = o.value("batch_id").toInt(0);
    const QJsonValue price = o.value("price");
    a.price = price.isDouble() ? price.toDouble() : -1;
    return a;
}

QString Appliance::priceText() const
{
    if (!hasPrice())
        return {};
    return Util::formatRupees(price);
}

QString Appliance::statusText() const
{
    if (sold)
        return QObject::tr("Sold");
    return damaged ? QObject::tr("In stock – damaged") : QObject::tr("In stock");
}

Batch Batch::fromJson(const QJsonObject &o)
{
    Batch b;
    b.id = o.value("id").toInt();
    b.name = o.value("name").toString();
    b.model = o.value("model").toString();
    b.category = o.value("category").toString();
    b.createdAt = parseDate(o.value("created_at"));
    b.total = o.value("total").toInt();
    b.inStock = o.value("in_stock").toInt();
    b.damaged = o.value("damaged").toInt();
    return b;
}
