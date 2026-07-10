#ifndef REMOTESERVICETEST_H
#define REMOTESERVICETEST_H

#include <QString>

class RemoteServiceTest
{
public:
    RemoteServiceTest();

    bool runAll(QString* errorMessage);

private:
    // 集成测试
    bool addRemoteTest(QString* errorMessage);
    bool removeRemoteTest(QString* errorMessage);
    bool setRemoteUrlTest(QString* errorMessage);
    bool renameRemoteTest(QString* errorMessage);
    bool duplicateRemoteNameTest(QString* errorMessage);

    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // REMOTESERVICETEST_H
