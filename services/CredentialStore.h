#ifndef CREDENTIALSTORE_H
#define CREDENTIALSTORE_H

#include "infrastructure/result.h"

#include <QString>

class SettingsService;

// 凭据存储——安全保存/读取 GitHub Personal Access Token。
// 使用 QSettings 基础存储，token 经过 Base64 混淆（非强加密，本地工具级别保护）。
class CredentialStore
{
public:
    explicit CredentialStore(SettingsService* settingsService);

    // 保存 token
    Result<void> saveToken(const QString& token) const;

    // 读取 token
    Result<QString> loadToken() const;

    // 删除 token
    Result<void> deleteToken() const;

    // 是否存在已保存的 token
    Result<bool> hasToken() const;

private:
    QString encodeToken(const QString& token) const;
    QString decodeToken(const QString& encoded) const;

    SettingsService* m_settings;
};

#endif // CREDENTIALSTORE_H
