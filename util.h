#pragma once

#include <QAbstractItemModel>
#include <QByteArray>
#include <QString>

namespace Util {

/// Re-encodes any image file as a JPEG (the server always serves image/jpeg).
/// Returns an empty array if the file is not a readable image.
QByteArray jpegFromFile(const QString &path);

/// Writes every visible row and column of [model] as CSV (UTF-8 with BOM so
/// Excel opens it correctly). Returns an error message or an empty string.
QString writeCsv(const QString &path, const QAbstractItemModel &model);

QString csvField(const QString &value);

} // namespace Util
