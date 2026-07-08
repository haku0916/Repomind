#ifndef BRANCHSERVICETEST_H
#define BRANCHSERVICETEST_H

#include <QString>
#include "services/branchservice.h"
class BranchServiceTest
{
public:
    BranchServiceTest();

    bool runAll(QString* errorMessage = nullptr);

    // --- 空指针保护测试 ---
    bool listBranchesNullGitService(QString* errorMessage = nullptr);
    bool currentBranchNullGitService(QString* errorMessage = nullptr);
    bool createBranchNullGitService(QString* errorMessage = nullptr);
    bool checkoutBranchNullGitService(QString* errorMessage = nullptr);
    bool deleteBranchNullGitService(QString* errorMessage = nullptr);
    bool mergeBranchNullGitService(QString* errorMessage = nullptr);
    bool renameBranchNullGitService(QString* errorMessage = nullptr);

    // --- 集成测试（需要真实 git 仓库） ---
    bool listBranchesWithTempRepo(QString* errorMessage = nullptr);
    bool currentBranchWithTempRepo(QString* errorMessage = nullptr);
    bool createAndDeleteBranch(QString* errorMessage = nullptr);
    bool checkoutBranch(QString* errorMessage = nullptr);
    bool renameBranch(QString* errorMessage = nullptr);

private:
    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // BRANCHSERVICETEST_H
