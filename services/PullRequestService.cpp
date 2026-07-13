#include "PullRequestService.h"

#include "GitHubApiClient.h"

PullRequestService::PullRequestService(GitHubApiClient* githubClient)
    : m_githubClient(githubClient)
{
}

Result<std::vector<PullRequest>> PullRequestService::listPullRequests(
    const QString& owner,
    const QString& repo) const
{
    if (!m_githubClient) {
        return Result<std::vector<PullRequest>>::failure(
            QStringLiteral("GitHubApiClient is not initialized."));
    }

    const Result<QJsonArray> result = m_githubClient->listPullRequests(owner, repo);

    if (result.isFailure()) {
        return Result<std::vector<PullRequest>>::failure(result.error());
    }

    std::vector<PullRequest> prs;
    const QJsonArray array = result.value();

    for (const QJsonValue& val : array) {
        if (val.isObject()) {
            prs.push_back(fromJsonObject(val.toObject()));
        }
    }

    return Result<std::vector<PullRequest>>::success(prs);
}

Result<PullRequest> PullRequestService::getPullRequest(
    const QString& owner,
    const QString& repo,
    int number) const
{
    if (!m_githubClient) {
        return Result<PullRequest>::failure(
            QStringLiteral("GitHubApiClient is not initialized."));
    }

    const Result<QJsonObject> result = m_githubClient->getPullRequest(owner, repo, number);

    if (result.isFailure()) {
        return Result<PullRequest>::failure(result.error());
    }

    return Result<PullRequest>::success(fromJsonObject(result.value()));
}

Result<PullRequest> PullRequestService::createPullRequest(
    const QString& owner,
    const QString& repo,
    const QString& title,
    const QString& body,
    const QString& head,
    const QString& base) const
{
    if (!m_githubClient) {
        return Result<PullRequest>::failure(
            QStringLiteral("GitHubApiClient is not initialized."));
    }

    const Result<QJsonObject> result = m_githubClient->createPullRequest(
        owner, repo, title, body, head, base);

    if (result.isFailure()) {
        return Result<PullRequest>::failure(result.error());
    }

    return Result<PullRequest>::success(fromJsonObject(result.value()));
}

Result<void> PullRequestService::mergePullRequest(
    const QString& owner,
    const QString& repo,
    int number) const
{
    if (!m_githubClient) {
        return Result<void>::failure(
            QStringLiteral("GitHubApiClient is not initialized."));
    }

    const Result<QJsonObject> result = m_githubClient->mergePullRequest(owner, repo, number);

    if (result.isFailure()) {
        return Result<void>::failure(result.error());
    }

    return Result<void>::success();
}

PullRequest PullRequestService::fromJsonObject(const QJsonObject& obj) const
{
    PullRequest pr;
    pr.setNumber(obj.value(QStringLiteral("number")).toInt());
    pr.setTitle(obj.value(QStringLiteral("title")).toString());
    pr.setBody(obj.value(QStringLiteral("body")).toString());
    pr.setState(obj.value(QStringLiteral("state")).toString());
    pr.setUrl(obj.value(QStringLiteral("html_url")).toString());

    // author
    const QJsonObject userObj = obj.value(QStringLiteral("user")).toObject();
    pr.setAuthor(userObj.value(QStringLiteral("login")).toString());

    // head / base
    const QJsonObject headObj = obj.value(QStringLiteral("head")).toObject();
    pr.setHead(headObj.value(QStringLiteral("label")).toString());

    const QJsonObject baseObj = obj.value(QStringLiteral("base")).toObject();
    pr.setBase(baseObj.value(QStringLiteral("label")).toString());

    // dates
    const QString createdStr = obj.value(QStringLiteral("created_at")).toString();
    pr.setCreatedAt(QDateTime::fromString(createdStr, Qt::ISODate));

    const QString updatedStr = obj.value(QStringLiteral("updated_at")).toString();
    pr.setUpdatedAt(QDateTime::fromString(updatedStr, Qt::ISODate));

    return pr;
}
