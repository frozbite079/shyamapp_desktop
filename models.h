#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QString>

struct Appliance
{
    int id = 0;
    QString name;
    QString category;
    QString serial;
    QString model;
    QString type;
    QString color;
    QString capacity;
    QString customerName;
    QString customerPhone;
    QString customerEmail;
    QString customerAddress;
    QString damageNote;
    QString imageUrl; // relative to the server, empty when there is no photo
    QDateTime createdAt;
    QDateTime soldAt;
    bool sold = false;
    bool damaged = false;
    int batchId = 0; // 0 = not part of a package
    double price = -1; // rupees; negative = not set

    static Appliance fromJson(const QJsonObject &o);
    QString statusText() const;
    bool hasPrice() const { return price >= 0; }
    QString priceText() const; // "₹ 12,999", empty when not set
};

struct Batch
{
    int id = 0;
    QString name;
    QString model;
    QString category;
    QDateTime createdAt;
    int total = 0;
    int inStock = 0;
    int damaged = 0;

    static Batch fromJson(const QJsonObject &o);
};
