#include "apiclient.h"

#include <QJsonArray>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

namespace {
constexpr int kTimeoutMs = 15000;
constexpr int kUploadTimeoutMs = 90000; // photos on slow links

QString errorText(QNetworkReply *reply, const QByteArray &data)
{
    const QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isObject()) {
        const QJsonValue detail = doc.object().value("detail");
        if (detail.isString())
            return detail.toString();
    }
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status > 0)
        return QStringLiteral("HTTP %1: %2").arg(status).arg(reply->errorString());
    return reply->errorString();
}
} // namespace

ApiClient::ApiClient(QObject *parent)
    : QObject(parent)
{
}

QString ApiClient::normalizeUrl(QString url)
{
    url = url.trimmed();
    while (url.endsWith('/'))
        url.chop(1);
    return url;
}

void ApiClient::setBaseUrl(const QString &url)
{
    m_baseUrl = normalizeUrl(url);
}

void ApiClient::send(const QByteArray &verb, const QString &path, const QByteArray &body,
                     const QByteArray &contentType, QObject *context, JsonCallback cb)
{
    QNetworkRequest req{QUrl(m_baseUrl + path)};
    req.setTransferTimeout(body.isEmpty() ? kTimeoutMs : kUploadTimeoutMs);
    if (!contentType.isEmpty())
        req.setHeader(QNetworkRequest::ContentTypeHeader, contentType);

    QNetworkReply *reply = verb == "GET" ? m_nam.get(req) : m_nam.sendCustomRequest(req, verb, body);
    connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
    connect(reply, &QNetworkReply::finished, context ? context : this, [reply, cb]() {
        const QByteArray data = reply->readAll();
        if (reply->error() != QNetworkReply::NoError) {
            cb({}, errorText(reply, data));
            return;
        }
        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
        if (parseError.error != QJsonParseError::NoError && !data.isEmpty()) {
            cb({}, QObject::tr("Unexpected response from the server"));
            return;
        }
        cb(doc, QString());
    });
}

void ApiClient::get(const QString &path, QObject *context, JsonCallback cb)
{
    send("GET", path, {}, {}, context, std::move(cb));
}

void ApiClient::postJson(const QString &path, const QJsonObject &body, QObject *context, JsonCallback cb)
{
    send("POST", path, QJsonDocument(body).toJson(QJsonDocument::Compact), "application/json", context,
         std::move(cb));
}

void ApiClient::patchJson(const QString &path, const QJsonObject &body, QObject *context, JsonCallback cb)
{
    send("PATCH", path, QJsonDocument(body).toJson(QJsonDocument::Compact), "application/json", context,
         std::move(cb));
}

void ApiClient::putBytes(const QString &path, const QByteArray &data, QObject *context, JsonCallback cb)
{
    send("PUT", path, data, "application/octet-stream", context, std::move(cb));
}

void ApiClient::remove(const QString &path, QObject *context, JsonCallback cb)
{
    send("DELETE", path, {}, {}, context, std::move(cb));
}

void ApiClient::fetchImage(const QString &relativeUrl, QObject *context, ImageCallback cb)
{
    QNetworkRequest req{QUrl(m_baseUrl + relativeUrl)};
    req.setTransferTimeout(kTimeoutMs);
    QNetworkReply *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
    connect(reply, &QNetworkReply::finished, context ? context : this, [reply, cb]() {
        const QByteArray data = reply->readAll();
        if (reply->error() != QNetworkReply::NoError) {
            cb({}, errorText(reply, data));
            return;
        }
        QPixmap pixmap;
        if (!pixmap.loadFromData(data)) {
            cb({}, QObject::tr("The photo could not be decoded"));
            return;
        }
        cb(pixmap, QString());
    });
}
