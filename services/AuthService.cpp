#include "AuthService.h"

#include "CredentialStore.h"
#include "GitHubApiClient.h"

AuthService::AuthService(GitHubApiClient* githubClient,
                         CredentialStore* credentialStore)
    : m_githubClient(githubClient),
    m_credentialStore(credentialStore)
{
}

Result<Account> AuthService::login(const QString& token) const
{
    if (!m_githubClient) {
        return Result<Account>::failure(QStringLiteral("GitHubApiClient is not initialized."));
    }

    if (token.trimmed().isEmpty()) {
        return Result<Account>::failure(QStringLiteral("Token cannot be empty."));
    }

    qDebug() << "[Auth] Attempting login...";

    // 设置 token 并用 /user 接口验证
    m_githubClient->setAuthToken(token.trimmed());

    const Result<QJsonObject> userResult = m_githubClient->getUserInfo();

    if (userResult.isFailure()) {
        qDebug() << "[Auth] Login failed:" << userResult.errorMessage();
        return Result<Account>::failure(userResult.errorMessage());
    }

    const int statusCode = m_githubClient->lastStatusCode();
    if (statusCode == 401 || statusCode == 403) {
        qDebug() << "[Auth] Invalid token (HTTP" << statusCode << ")";
        return Result<Account>::failure(QStringLiteral("Invalid token. Please check your GitHub Personal Access Token."));
    }

    const QJsonObject userObj = userResult.value();

    Account account;
    account.setLogin(userObj.value(QStringLiteral("login")).toString());
    account.setAvatarUrl(userObj.value(QStringLiteral("avatar_url")).toString());
    account.setToken(token.trimmed());
    account.setLoggedIn(true);
    account.setLastLoginAt(QDateTime::currentDateTime());

    qDebug() << "[Auth] Login succeeded — user:" << account.login();

    // 登录成功，保存 token
    if (m_credentialStore) {
        const Result<void> saveResult = m_credentialStore->saveToken(token.trimmed());
        if (saveResult.isFailure()) {
            qDebug() << "[Auth] Warning: token save failed:" << saveResult.errorMessage();
        } else {
            qDebug() << "[Auth] Token saved.";
        }
    }

    return Result<Account>::success(account);
}

Result<void> AuthService::logout() const
{
    if (m_credentialStore) {
        const Result<void> deleteResult = m_credentialStore->deleteToken();
        if (deleteResult.isFailure()) {
            return deleteResult;
        }
    }

    if (m_githubClient) {
        m_githubClient->setAuthToken(QString());
    }

    return Result<void>::success();
}

Result<Account> AuthService::restoreLogin() const
{
    if (!m_credentialStore) {
        return Result<Account>::failure(QStringLiteral("CredentialStore is not initialized."));
    }

    const Result<bool> hasTokenResult = m_credentialStore->hasToken();

    if (hasTokenResult.isFailure()) {
        return Result<Account>::failure(hasTokenResult.errorMessage());
    }

    if (!hasTokenResult.value()) {
        return Result<Account>::failure(QStringLiteral("No saved credentials."));
    }

    const Result<QString> tokenResult = m_credentialStore->loadToken();

    if (tokenResult.isFailure()) {
        return Result<Account>::failure(tokenResult.errorMessage());
    }

    return login(tokenResult.value());
}

bool AuthService::isLoggedIn() const
{
    return m_currentAccount.isLoggedIn();
}

Account AuthService::currentAccount() const
{
    return m_currentAccount;
}
