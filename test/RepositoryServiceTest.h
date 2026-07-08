#ifndef REPOSITORYSERVICETEST_H
#define REPOSITORYSERVICETEST_H

#include <QString>
#include "services/repositoryservice.h"
class RepositoryServiceTest
{
public:
    RepositoryServiceTest();

    bool runAll(QString* errorMessage = nullptr);

    // --- 空指针保护测试 ---
    bool openRepositoryNullGitService(QString* errorMessage = nullptr);
    bool initRepositoryNullGitService(QString* errorMessage = nullptr);
    bool cloneRepositoryNullGitService(QString* errorMessage = nullptr);
    bool currentBranchNullGitService(QString* errorMessage = nullptr);
    bool isGitRepositoryNullGitService(QString* errorMessage = nullptr);

    // --- currentRepository 状态管理 ---
    bool currentRepositoryWhenNoneOpen(QString* errorMessage = nullptr);
    bool closeRepositoryMatchingPath(QString* errorMessage = nullptr);
    bool closeRepositoryNonMatchingPath(QString* errorMessage = nullptr);

    // --- 集成测试（需要真实 git 仓库） ---
    bool openRepositoryWithTempRepo(QString* errorMessage = nullptr);
    bool initRepositoryThroughService(QString* errorMessage = nullptr);
    bool currentBranchWithTempRepo(QString* errorMessage = nullptr);
    bool isGitRepositoryWithTempRepo(QString* errorMessage = nullptr);

    // --- SettingsService 委托测试 ---
    bool recentRepositoriesNullSettingsService(QString* errorMessage = nullptr);
    bool recentRepositoryPathsNullSettingsService(QString* errorMessage = nullptr);
    bool addRecentRepositoryNullSettingsService(QString* errorMessage = nullptr);
    bool removeRecentRepositoryNullSettingsService(QString* errorMessage = nullptr);
    bool recentRepositoriesDelegation(QString* errorMessage = nullptr);
    bool recentRepositoryPathsDelegation(QString* errorMessage = nullptr);

private:
    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // REPOSITORYSERVICETEST_H
