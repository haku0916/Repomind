#ifndef MERGESERVICETEST_H
#define MERGESERVICETEST_H

#include <QString>

class MergeServiceTest
{
public:
    MergeServiceTest();

    // 依次执行全部检查，全部通过返回 true
    bool runAll(QString* errorMessage = nullptr);

    // --- 空指针保护测试 ---
    bool mergeNullGitService(QString* errorMessage = nullptr);
    bool abortNullGitService(QString* errorMessage = nullptr);
    bool isWorkingTreeCleanNullGitService(QString* errorMessage = nullptr);
    bool isMergingNullGitService(QString* errorMessage = nullptr);

    // --- 参数校验 ---
    bool mergeEmptyBranchName(QString* errorMessage = nullptr);

    // --- 集成测试（需要真实 git 仓库） ---
    bool fastForwardMerge(QString* errorMessage = nullptr);
    bool threeWayMerge(QString* errorMessage = nullptr);
    bool mergeWithConflict(QString* errorMessage = nullptr);
    bool abortMerge(QString* errorMessage = nullptr);
    bool alreadyUpToDateMerge(QString* errorMessage = nullptr);
    bool isWorkingTreeCleanCheck(QString* errorMessage = nullptr);

private:
    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // MERGESERVICETEST_H
