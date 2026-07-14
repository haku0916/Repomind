#include "test/AuthServiceTest.h"

#include "domain/Account.h"
#include "infrastructure/HttpClient.h"
#include "services/AuthService.h"
#include "services/CredentialStore.h"
#include "services/providers/GitHubProvider.h"
#include "services/settingsservice.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

// MockHttpClient —— 重写 sendRequest 返回预设响应，不发起真实网络请求
class MockHttpClient : public HttpClient
{
public:
    explicit MockHttpClient(int status, const QByteArray& body,
                            bool simulateNetworkError = false)
        : m_status(status), m_body(body),
        m_simulateNetworkError(simulateNetworkError) {}

    void setResponse(int status, const QByteArray& body) {
        m_status = status;
        m_body = body;
    }
    void setSimulateNetworkError(bool v) { m_simulateNetworkError = v; }

protected:
    Result<QByteArray> sendRequest(const QString& /*method*/,
                                   const QString& /*fullUrl*/,
                                   const QByteArray& /*bodyData*/) override
    {
        if (m_simulateNetworkError) {
            return Result<QByteArray>::failure(
                Error::gitError(QStringLiteral("Network unreachable")));
        }

        if (m_status >= 400) {
            return Result<QByteArray>::failure(
                Error::gitError(m_body)
                    .withContextValue(QStringLiteral("httpStatusCode"),
                                      QString::number(m_status)));
        }

        return Result<QByteArray>::success(m_body);
    }

private:
    int m_status;
    QByteArray m_body;
    bool m_simulateNetworkError;
};

namespace {
const QByteArray VALID_USER_JSON = R"({
    "login": "testuser",
    "avatar_url": "https://avatars.githubusercontent.com/u/1?v=4"
})";

const QByteArray ERROR_JSON = R"({
    "message": "Bad credentials",
    "documentation_url": "https://docs.github.com/rest"
})";
}

AuthServiceTest::AuthServiceTest() = default;

bool AuthServiceTest::runAll(QString* errorMessage)
{
    if (!loginSuccessTest(errorMessage)) return false;
    if (!loginFailureTest(errorMessage)) return false;
    return true;
}

// 测试 1: 登录成功
bool AuthServiceTest::loginSuccessTest(QString* errorMessage)
{
    QCoreApplication::setOrganizationName(QStringLiteral("RepoMindTest"));
    QCoreApplication::setApplicationName(QStringLiteral("RepoMindTest_Auth1"));

    MockHttpClient* mockHttp = new MockHttpClient(200, VALID_USER_JSON);
    GitHubProvider provider(mockHttp);

    SettingsService settings(QCoreApplication::organizationName(),
                             QCoreApplication::applicationName());
    CredentialStore credentialStore(&settings);
    AuthService authService(&credentialStore);

    const Result<Account> result = authService.login(
        &provider, QStringLiteral("ghp_testvalidtoken123"));

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("login with valid token should succeed: %1")
                        .arg(result.errorMessage()));
    }

    const Account& account = result.value();
    if (account.login() != QStringLiteral("testuser")) {
        return fail(errorMessage,
                    QStringLiteral("account login mismatch: %1").arg(account.login()));
    }

    if (!account.isLoggedIn()) {
        return fail(errorMessage, QStringLiteral("account should be logged in"));
    }

    if (account.token() != QStringLiteral("ghp_testvalidtoken123")) {
        return fail(errorMessage, QStringLiteral("token mismatch"));
    }

    // 清理
    credentialStore.deleteToken();

    return true;
}

// 测试 2: 登录失败
bool AuthServiceTest::loginFailureTest(QString* errorMessage)
{
    QCoreApplication::setOrganizationName(QStringLiteral("RepoMindTest"));
    QCoreApplication::setApplicationName(QStringLiteral("RepoMindTest_Auth2"));

    MockHttpClient* mockHttp = new MockHttpClient(401, ERROR_JSON);
    GitHubProvider provider(mockHttp);

    SettingsService settings(QCoreApplication::organizationName(),
                             QCoreApplication::applicationName());
    CredentialStore credentialStore(&settings);
    AuthService authService(&credentialStore);

    const Result<Account> result = authService.login(
        &provider, QStringLiteral("ghp_invalidtoken"));

    if (result.isSuccess()) {
        return fail(errorMessage, QStringLiteral("login with invalid token should fail"));
    }

    return true;
}

bool AuthServiceTest::fail(QString* errorMessage, const QString& message) const
{
    if (errorMessage) {
        *errorMessage = message;
    }
    return false;
}
