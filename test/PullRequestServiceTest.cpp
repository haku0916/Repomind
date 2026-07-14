#include "test/PullRequestServiceTest.h"

#include "domain/PullRequest.h"
#include "infrastructure/HttpClient.h"
#include "services/providers/GitHubProvider.h"
#include "services/PullRequestService.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

// 复用 AuthServiceTest 中定义的 MockHttpClient
class MockHttpClient : public HttpClient
{
public:
    MockHttpClient(int status, const QByteArray& body,
                   bool simulateNetworkError = false)
        : m_status(status), m_body(body),
        m_simulateNetworkError(simulateNetworkError) {}

    void setResponse(int status, const QByteArray& body) {
        m_status = status; m_body = body;
    }
    void setSimulateNetworkError(bool v) { m_simulateNetworkError = v; }

protected:
    Result<QByteArray> sendRequest(const QString&, const QString&,
                                   const QByteArray&) override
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

const QByteArray PR_LIST_JSON = R"([
    {
        "number": 1,
        "title": "Add login feature",
        "body": "Implements OAuth login",
        "state": "open",
        "html_url": "https://github.com/test/repo/pull/1",
        "user": { "login": "dev1" },
        "head": { "label": "test:feature-login" },
        "base": { "label": "test:main" },
        "created_at": "2026-07-01T10:00:00Z",
        "updated_at": "2026-07-05T12:00:00Z"
    },
    {
        "number": 2,
        "title": "Fix memory leak",
        "body": "Fixes issue #42",
        "state": "open",
        "html_url": "https://github.com/test/repo/pull/2",
        "user": { "login": "dev2" },
        "head": { "label": "test:fix-memory" },
        "base": { "label": "test:main" },
        "created_at": "2026-07-02T08:00:00Z",
        "updated_at": "2026-07-06T14:00:00Z"
    }
])";

const QByteArray CREATE_PR_JSON = R"({
    "number": 3,
    "title": "New feature",
    "body": "A brand new feature",
    "state": "open",
    "html_url": "https://github.com/test/repo/pull/3",
    "user": { "login": "testuser" },
    "head": { "label": "test:new-feature" },
    "base": { "label": "test:main" },
    "created_at": "2026-07-10T09:00:00Z",
    "updated_at": "2026-07-10T09:00:00Z"
})";

const QByteArray MERGE_PR_JSON = R"({
    "sha": "abc123def456",
    "merged": true,
    "message": "Pull request successfully merged"
})";

} // anonymous namespace

PullRequestServiceTest::PullRequestServiceTest() = default;

bool PullRequestServiceTest::runAll(QString* errorMessage)
{
    if (!listPullRequestsTest(errorMessage)) return false;
    if (!createPullRequestTest(errorMessage)) return false;
    if (!mergePullRequestTest(errorMessage)) return false;
    if (!networkErrorTest(errorMessage)) return false;
    return true;
}

// 测试 5: PR 列表读取
bool PullRequestServiceTest::listPullRequestsTest(QString* errorMessage)
{
    MockHttpClient* mockHttp = new MockHttpClient(200, PR_LIST_JSON);
    GitHubProvider provider(mockHttp);
    PullRequestService service;

    const Result<std::vector<PullRequest>> result =
        service.listPullRequests(&provider,
                                 QStringLiteral("test"), QStringLiteral("repo"));

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("listPullRequests failed: %1").arg(result.errorMessage()));
    }

    const std::vector<PullRequest>& prs = result.value();
    if (prs.size() != 2) {
        return fail(errorMessage,
                    QStringLiteral("expected 2 PRs, got %1").arg(static_cast<int>(prs.size())));
    }

    if (prs[0].number() != 1 || prs[0].title() != QStringLiteral("Add login feature")) {
        return fail(errorMessage, QStringLiteral("PR #1 data mismatch"));
    }

    if (prs[1].number() != 2 || prs[1].title() != QStringLiteral("Fix memory leak")) {
        return fail(errorMessage, QStringLiteral("PR #2 data mismatch"));
    }

    return true;
}

// 测试 6: 创建 PR
bool PullRequestServiceTest::createPullRequestTest(QString* errorMessage)
{
    MockHttpClient* mockHttp = new MockHttpClient(201, CREATE_PR_JSON);
    GitHubProvider provider(mockHttp);
    PullRequestService service;

    const Result<PullRequest> result = service.createPullRequest(
        &provider,
        QStringLiteral("test"), QStringLiteral("repo"),
        QStringLiteral("New feature"),
        QStringLiteral("A brand new feature"),
        QStringLiteral("new-feature"),
        QStringLiteral("main"));

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("createPullRequest failed: %1").arg(result.errorMessage()));
    }

    const PullRequest& pr = result.value();
    if (pr.number() != 3) {
        return fail(errorMessage, QStringLiteral("created PR number should be 3"));
    }

    if (pr.state() != QStringLiteral("open")) {
        return fail(errorMessage, QStringLiteral("created PR should be open"));
    }

    return true;
}

// 测试 7: 合并 PR
bool PullRequestServiceTest::mergePullRequestTest(QString* errorMessage)
{
    MockHttpClient* mockHttp = new MockHttpClient(200, MERGE_PR_JSON);
    GitHubProvider provider(mockHttp);
    PullRequestService service;

    const Result<void> result = service.mergePullRequest(
        &provider, QStringLiteral("test"), QStringLiteral("repo"), 1);

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("mergePullRequest failed: %1").arg(result.errorMessage()));
    }

    return true;
}

// 测试 8: 网络错误处理
bool PullRequestServiceTest::networkErrorTest(QString* errorMessage)
{
    MockHttpClient* mockHttp = new MockHttpClient(0, QByteArray(), true);
    GitHubProvider provider(mockHttp);
    PullRequestService service;

    const Result<std::vector<PullRequest>> result =
        service.listPullRequests(&provider,
                                 QStringLiteral("test"), QStringLiteral("repo"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("listPullRequests should fail on network error"));
    }

    return true;
}

bool PullRequestServiceTest::fail(QString* errorMessage, const QString& message) const
{
    if (errorMessage) {
        *errorMessage = message;
    }
    return false;
}
