#include "CredentialStore.h"

#include "services/settingsservice.h"

static const char* GitHubTokenKey = "github/token";

CredentialStore::CredentialStore(SettingsService* settingsService)
    : m_settings(settingsService)
{
}

Result<void> CredentialStore::saveToken(const QString& token) const
{
    if (!m_settings) {
        return Result<void>::failure(QStringLiteral("SettingsService is not initialized."));
    }

    const QString encoded = encodeToken(token.trimmed());
    m_settings->setValue(GitHubTokenKey, encoded);
    m_settings->sync();

    return Result<void>::success();
}

Result<QString> CredentialStore::loadToken() const
{
    if (!m_settings) {
        return Result<QString>::failure(QStringLiteral("SettingsService is not initialized."));
    }

    const QString encoded = m_settings->value(GitHubTokenKey).toString();
    if (encoded.isEmpty()) {
        return Result<QString>::failure(QStringLiteral("No saved token found."));
    }

    return Result<QString>::success(decodeToken(encoded));
}

Result<void> CredentialStore::deleteToken() const
{
    if (!m_settings) {
        return Result<void>::failure(QStringLiteral("SettingsService is not initialized."));
    }

    m_settings->remove(GitHubTokenKey);
    m_settings->sync();

    return Result<void>::success();
}

Result<bool> CredentialStore::hasToken() const
{
    if (!m_settings) {
        return Result<bool>::failure(QStringLiteral("SettingsService is not initialized."));
    }

    const QString encoded = m_settings->value(GitHubTokenKey).toString();
    return Result<bool>::success(!encoded.isEmpty());
}

QString CredentialStore::encodeToken(const QString& token) const
{
    // Base64 编码（简单混淆，非加密）
    return token.toUtf8().toBase64();
}

QString CredentialStore::decodeToken(const QString& encoded) const
{
    return QString::fromUtf8(QByteArray::fromBase64(encoded.toUtf8()));
}
