#ifndef AUTHSERVICETEST_H
#define AUTHSERVICETEST_H

#include <QString>

class AuthServiceTest
{
public:
    AuthServiceTest();

    bool runAll(QString* errorMessage);

private:
    bool loginSuccessTest(QString* errorMessage);
    bool loginFailureTest(QString* errorMessage);

    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // AUTHSERVICETEST_H
