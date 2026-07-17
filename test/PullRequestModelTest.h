#ifndef PULLREQUESTMODELTEST_H
#define PULLREQUESTMODELTEST_H

#include <QString>

class PullRequestModelTest
{
public:
    PullRequestModelTest();

    bool runAll(QString* errorMessage);

private:
    bool modelRowCountTest(QString* errorMessage);
    bool modelDataTest(QString* errorMessage);
    bool modelClearTest(QString* errorMessage);

    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // PULLREQUESTMODELTEST_H
