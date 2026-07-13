#ifndef PULLREQUESTSERVICE_H
#define PULLREQUESTSERVICE_H

#include "domain/PullRequest.h"
#include "infrastructure/result.h"

#include <QString>
#include <vector>

class GitHubApiClient;

class PullRequestService
{
public:
    explicit PullRequestService(GitHubApiClient* githubClient);

    Result<std::vector<PullRequest>> listPullRequests(
        const QString& owner,
        const QString& repo) const;

    Result<PullRequest> getPullRequest(
        const QString& owner,
        const QString& repo,
        int number) const;

    Result<PullRequest> createPullRequest(
        const QString& owner,
        const QString& repo,
        const QString& title,
        const QString& body,
        const QString& head,
        const QString& base) const;

    Result<void> mergePullRequest(
        const QString& owner,
        const QString& repo,
        int number) const;

private:
    PullRequest fromJsonObject(const QJsonObject& obj) const;

    GitHubApiClient* m_githubClient;
};

#endif // PULLREQUESTSERVICE_H
