#include "util.h"

#include <QBuffer>
#include <QFile>
#include <QImage>
#include <QObject>
#include <QTextStream>

namespace Util {

QByteArray jpegFromFile(const QString &path)
{
    QImage image(path);
    if (image.isNull())
        return {};
    constexpr int kMaxSide = 1600;
    if (image.width() > kMaxSide || image.height() > kMaxSide)
        image = image.scaled(kMaxSide, kMaxSide, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    // JPEG has no alpha channel
    if (!image.convertToFormat(QImage::Format_RGB32).save(&buffer, "JPG", 85))
        return {};
    return bytes;
}

QString csvField(const QString &value)
{
    QString v = value;
    // Stop spreadsheet apps from running cell contents as formulas.
    // Signed numbers such as phone numbers (+91…) are left alone.
    const bool signedNumber = v.size() > 1 && (v.at(0) == '+' || v.at(0) == '-') && v.at(1).isDigit();
    if (!v.isEmpty() && QStringLiteral("=+-@").contains(v.at(0)) && !signedNumber)
        v.prepend('\'');
    if (v.contains(',') || v.contains('"') || v.contains('\n') || v.contains('\r'))
        return '"' + v.replace('"', "\"\"") + '"';
    return v;
}

QString writeCsv(const QString &path, const QAbstractItemModel &model)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
        return QObject::tr("Cannot write %1: %2").arg(path, file.errorString());
    QTextStream out(&file);
    out.setGenerateByteOrderMark(true);

    QStringList header;
    for (int c = 0; c < model.columnCount(); ++c)
        header << csvField(model.headerData(c, Qt::Horizontal).toString());
    out << header.join(',') << "\r\n";

    for (int r = 0; r < model.rowCount(); ++r) {
        QStringList row;
        for (int c = 0; c < model.columnCount(); ++c)
            row << csvField(model.index(r, c).data().toString());
        out << row.join(',') << "\r\n";
    }
    out.flush();
    return file.error() == QFileDevice::NoError ? QString() : file.errorString();
}

} // namespace Util
