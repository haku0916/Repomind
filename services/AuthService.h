#ifndef AUTHSERVICE_H
#define AUTHSERVICE_H

#include "domain/Account.h"
#include "infrastructure/result.h"

#include <QString>

class CredentialStore;
class GitHubApiClient;

class AuthService
{
public:
    explicit AuthService(GitHubApiClient* githubClient,
                         CredentialStore* credentialStore);

    // 使用 token 登录，返回 Account 信息
    Result<Account> login(const QString& token) const;

    // 登出并清除已保存的 token
    Result<void> logout() const;

    // 尝试恢复之前保存的登录状态
    Result<Account> restoreLogin() const;

    // 是否已登录
    bool isLoggedIn() const;

    // 当前登录账户
    Account currentAccount() const;

private:
    GitHubApiClient* m_githubClient;
    CredentialStore* m_credentialStore;
    Account m_currentAccount;
};

#endif // AUTHSERVICE_H
