#include "RebaseService.h"

#include "services/gitservice.h"

RebaseService::RebaseService(GitService* gitService)
    : gitService_(gitService)
{
}

Result<GitOperationResult> RebaseService::rebase(const QString& repoPath,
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

    // 前置检查：仓库是否已在变基状态中
    const Result<bool> rebasingCheck = gitService_->isRebasing(repoPath);
    if (rebasingCheck.isSuccess() && rebasingCheck.value()) {
        return Result<GitOperationResult>::failure(
            QStringLiteral("仓库当前处于变基状态，请先继续或中止变基。"));
    }

    // 执行变基
    return gitService_->rebaseBranch(repoPath, cleanName);
}

Result<void> RebaseService::continueRebase(const QString& repoPath) const
{
    if (gitService_ == nullptr) {
        return Result<void>::failure(
            QStringLiteral("GitService is not initialized."));
    }

    return gitService_->continueRebase(repoPath);
}

Result<void> RebaseService::abortRebase(const QString& repoPath) const
{
    if (gitService_ == nullptr) {
        return Result<void>::failure(
            QStringLiteral("GitService is not initialized."));
    }

    return gitService_->abortRebase(repoPath);
}

Result<bool> RebaseService::isWorkingTreeClean(const QString& repoPath) const
{
    if (gitService_ == nullptr) {
        return Result<bool>::failure(
            QStringLiteral("GitService is not initialized."));
    }

    return gitService_->isWorkingTreeClean(repoPath);
}

Result<bool> RebaseService::isRebasing(const QString& repoPath) const
{
    if (gitService_ == nullptr) {
        return Result<bool>::failure(
            QStringLiteral("GitService is not initialized."));
    }

    return gitService_->isRebasing(repoPath);
}
