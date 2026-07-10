#ifndef REBASESERVICETEST_H
#define REBASESERVICETEST_H

#include <QString>

class RebaseServiceTest
{
public:
    RebaseServiceTest();

    // 依次执行全部检查，全部通过返回 true
    bool runAll(QString* errorMessage = nullptr);

    // --- 空指针保护测试 ---
    bool rebaseNullGitService(QString* errorMessage = nullptr);
    bool continueRebaseNullGitService(QString* errorMessage = nullptr);
    bool abortRebaseNullGitService(QString* errorMessage = nullptr);
    bool isWorkingTreeCleanNullGitService(QString* errorMessage = nullptr);
    bool isRebasingNullGitService(QString* errorMessage = nullptr);

    // --- 参数校验 ---
    bool rebaseEmptyBranchName(QString* errorMessage = nullptr);

    // --- 集成测试（需要真实 git 仓库） ---
    bool noConflictRebase(QString* errorMessage = nullptr);
    bool rebaseWithConflict(QString* errorMessage = nullptr);
    bool abortRebase(QString* errorMessage = nullptr);
    bool workingTreeCleanCheck(QString* errorMessage = nullptr);

private:
    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // REBASESERVICETEST_H
