#pragma once

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPixmap>
#include <functional>

/// Thin async client for the Shyam Inventory FastAPI server.
/// Every call takes a context object; the callback is dropped if it is
/// destroyed before the reply arrives. `error` is empty on success.
class ApiClient : public QObject
{
    Q_OBJECT
public:
    using JsonCallback = std::function<void(const QJsonDocument &doc, const QString &error)>;
    using ImageCallback = std::function<void(const QPixmap &pixmap, const QString &error)>;

    explicit ApiClient(QObject *parent = nullptr);

    QString baseUrl() const { return m_baseUrl; }
    void setBaseUrl(const QString &url);

    void get(const QString &path, QObject *context, JsonCallback cb);
    void postJson(const QString &path, const QJsonObject &body, QObject *context, JsonCallback cb);
    void patchJson(const QString &path, const QJsonObject &body, QObject *context, JsonCallback cb);
    void putBytes(const QString &path, const QByteArray &data, QObject *context, JsonCallback cb);
    void remove(const QString &path, QObject *context, JsonCallback cb);
    void fetchImage(const QString &relativeUrl, QObject *context, ImageCallback cb);

    static QString normalizeUrl(QString url);

private:
    void send(const QByteArray &verb, const QString &path, const QByteArray &body,
              const QByteArray &contentType, QObject *context, JsonCallback cb);

    QNetworkAccessManager m_nam;
    QString m_baseUrl;
};
