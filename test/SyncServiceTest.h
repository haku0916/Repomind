#ifndef SYNCSERVICETEST_H
#define SYNCSERVICETEST_H

#include <QString>
#include "services/syncservice.h"
class SyncServiceTest
{
public:
    SyncServiceTest();

    bool runAll(QString* errorMessage = nullptr);

    // --- 空指针保护测试 ---
    bool fetchNullGitService(QString* errorMessage = nullptr);
    bool pullNullGitService(QString* errorMessage = nullptr);
    bool pushNullGitService(QString* errorMessage = nullptr);
    bool pushWithRemoteNullGitService(QString* errorMessage = nullptr);
    bool listRemotesNullGitService(QString* errorMessage = nullptr);
    bool addRemoteNullGitService(QString* errorMessage = nullptr);
    bool removeRemoteNullGitService(QString* errorMessage = nullptr);

    // --- 集成测试（需要真实 git 仓库） ---
    bool fetchWithoutRemote(QString* errorMessage = nullptr);
    bool listRemotesWithTempRepo(QString* errorMessage = nullptr);
    bool addAndRemoveRemote(QString* errorMessage = nullptr);

private:
    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // SYNCSERVICETEST_H
