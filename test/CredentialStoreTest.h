#ifndef CREDENTIALSTORETEST_H
#define CREDENTIALSTORETEST_H

#include <QString>

class CredentialStoreTest
{
public:
    CredentialStoreTest();

    bool runAll(QString* errorMessage);

private:
    bool saveTokenTest(QString* errorMessage);
    bool loadTokenTest(QString* errorMessage);

    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // CREDENTIALSTORETEST_H
