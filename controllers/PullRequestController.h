#ifndef PULLREQUESTCONTROLLER_H
#define PULLREQUESTCONTROLLER_H

#include "domain/PullRequest.h"
#include "infrastructure/result.h"

#include <QObject>
#include <QString>

class PullRequestModel;
class PullRequestService;

class PullRequestController : public QObject
{
    Q_OBJECT

public:
    explicit PullRequestController(PullRequestService* prService,
                                   PullRequestModel* prModel,
                                   QObject* parent = nullptr);

    void loadPullRequests(const QString& owner, const QString& repo);
    Result<PullRequest> createPullRequest(
        const QString& owner, const QString& repo,
        const QString& title, const QString& body,
        const QString& head, const QString& base);
    Result<void> mergePullRequest(
        const QString& owner, const QString& repo, int number);

    PullRequestModel* pullRequestModel() const;
    void clear();

signals:
    void pullRequestsLoaded(bool success, const QString& errorMessage);
    void operationFinished(const QString& operation, bool success,
                           const QString& errorMessage);
    void errorOccurred(const QString& operation, const QString& errorMessage);

private:
    PullRequestService* m_prService;
    PullRequestModel* m_prModel;
};

#endif // PULLREQUESTCONTROLLER_H
