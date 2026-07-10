#ifndef MERGESERVICE_H
#define MERGESERVICE_H

#include "domain/GitOperationResult.h"
#include "infrastructure/result.h"

#include <QString>

class GitService;

class MergeService
{
public:
    explicit MergeService(GitService* gitService);

    // 执行合并操作：将 branchName 合并到当前分支
    // 返回包含冲突信息的详细结果
    Result<GitOperationResult> merge(const QString& repoPath,
                                     const QString& branchName) const;

    // 中止正在进行的合并
    Result<void> abort(const QString& repoPath) const;

    // 检查工作区是否干净（快捷委托）
    Result<bool> isWorkingTreeClean(const QString& repoPath) const;

    // 检查是否处于合并状态
    Result<bool> isMerging(const QString& repoPath) const;

private:
    GitService* gitService_;
};

#endif // MERGESERVICE_H
