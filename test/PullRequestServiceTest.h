#ifndef PULLREQUESTSERVICETEST_H
#define PULLREQUESTSERVICETEST_H

#include <QString>

class PullRequestServiceTest
{
public:
    PullRequestServiceTest();

    bool runAll(QString* errorMessage);

private:
    bool listPullRequestsTest(QString* errorMessage);
    bool createPullRequestTest(QString* errorMessage);
    bool mergePullRequestTest(QString* errorMessage);
    bool networkErrorTest(QString* errorMessage);

    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // PULLREQUESTSERVICETEST_H
