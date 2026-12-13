#pragma once

#include <QString>

/// Local sign-in for the desktop panel. This only gates the UI on this machine;
/// the server API itself has no authentication.
namespace Auth {

constexpr const char *kUsername = "admin";
constexpr const char *kDefaultPassword = "admin123";

bool verify(const QString &username, const QString &password);
/// True while the password has never been changed from the default.
bool usingDefaultPassword();
/// Returns an error message, or an empty string on success.
QString changePassword(const QString &current, const QString &next);

} // namespace Auth
