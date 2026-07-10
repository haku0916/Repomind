#include "MergeService.h"

#include "services/gitservice.h"

MergeService::MergeService(GitService* gitService)
    : gitService_(gitService)
{
}

Result<GitOperationResult> MergeService::merge(const QString& repoPath,
                                                const QString& branchName) const
{
    if (gitService_ == nullptr) {
        return Result<GitOperationResult>::failure(
            QStringLiteral("GitService is not initialized."));
    }

    const QString cleanName = branchName.trimmed();
    if (cleanName.isEmpty()) {
        return Result<GitOperationResult>::failure(
            QStringLiteral("Branch name cannot be empty."));
    }

    // 前置检查：仓库是否已在合并状态中
    const Result<bool> mergingCheck = gitService_->isMerging(repoPath);
    if (mergingCheck.isSuccess() && mergingCheck.value()) {
        return Result<GitOperationResult>::failure(
            QStringLiteral("仓库当前处于合并状态，请先解决冲突或中止合并。"));
    }

    // 执行合并
    return gitService_->mergeBranch(repoPath, cleanName);
}

Result<void> MergeService::abort(const QString& repoPath) const
{
    if (gitService_ == nullptr) {
        return Result<void>::failure(
            QStringLiteral("GitService is not initialized."));
    }

    return gitService_->abortMerge(repoPath);
}

Result<bool> MergeService::isWorkingTreeClean(const QString& repoPath) const
{
    if (gitService_ == nullptr) {
        return Result<bool>::failure(
            QStringLiteral("GitService is not initialized."));
    }

    return gitService_->isWorkingTreeClean(repoPath);
}

Result<bool> MergeService::isMerging(const QString& repoPath) const
{
    if (gitService_ == nullptr) {
        return Result<bool>::failure(
            QStringLiteral("GitService is not initialized."));
    }

    return gitService_->isMerging(repoPath);
}
