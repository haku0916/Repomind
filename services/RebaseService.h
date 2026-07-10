#ifndef REBASESERVICE_H
#define REBASESERVICE_H

#include "domain/GitOperationResult.h"
#include "infrastructure/result.h"

#include <QString>

class GitService;

class RebaseService
{
public:
    explicit RebaseService(GitService* gitService);

    // 执行变基操作：将当前分支变基到 branchName 之上
    // 返回包含冲突信息的详细结果
    Result<GitOperationResult> rebase(const QString& repoPath,
                                      const QString& branchName) const;

    // 继续变基（冲突解决后调用）
    Result<void> continueRebase(const QString& repoPath) const;

    // 中止变基
    Result<void> abortRebase(const QString& repoPath) const;

    // 检查工作区是否干净
    Result<bool> isWorkingTreeClean(const QString& repoPath) const;

    // 检查是否处于变基状态
    Result<bool> isRebasing(const QString& repoPath) const;

private:
    GitService* gitService_;
};

#endif // REBASESERVICE_H
