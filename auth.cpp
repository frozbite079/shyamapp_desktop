#include "auth.h"

#include <QByteArray>
#include <QCryptographicHash>
#include <QObject>
#include <QPasswordDigestor>
#include <QRandomGenerator>
#include <QSettings>

namespace Auth {
namespace {
constexpr int kIterations = 100000;

QByteArray derive(const QString &password, const QByteArray &salt)
{
    return QPasswordDigestor::deriveKeyPbkdf2(QCryptographicHash::Sha256, password.toUtf8(), salt, kIterations, 32);
}

bool constantTimeEqual(const QByteArray &a, const QByteArray &b)
{
    if (a.size() != b.size())
        return false;
    unsigned char diff = 0;
    for (int i = 0; i < a.size(); ++i)
        diff |= static_cast<unsigned char>(a.at(i) ^ b.at(i));
    return diff == 0;
}

bool passwordMatches(const QString &password)
{
    QSettings s;
    const QByteArray hash = QByteArray::fromHex(s.value("auth/hash").toByteArray());
    if (hash.isEmpty())
        return password == QLatin1String(kDefaultPassword);
    const QByteArray salt = QByteArray::fromHex(s.value("auth/salt").toByteArray());
    return constantTimeEqual(derive(password, salt), hash);
}
} // namespace

bool verify(const QString &username, const QString &password)
{
    const bool userOk = username.trimmed().compare(QLatin1String(kUsername), Qt::CaseInsensitive) == 0;
    const bool passOk = passwordMatches(password); // always evaluated
    return userOk && passOk;
}

bool usingDefaultPassword()
{
    return QSettings().value("auth/hash").toByteArray().isEmpty();
}

QString changePassword(const QString &current, const QString &next)
{
    if (!passwordMatches(current))
        return QObject::tr("The current password is incorrect.");
    if (next.size() < 6)
        return QObject::tr("The new password must be at least 6 characters.");
    QByteArray salt(16, 0);
    for (char &c : salt)
        c = static_cast<char>(QRandomGenerator::system()->bounded(256));
    QSettings s;
    s.setValue("auth/salt", salt.toHex());
    s.setValue("auth/hash", derive(next, salt).toHex());
    return {};
}

} // namespace Auth
