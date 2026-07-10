#include "ConflictService.h"

#include "services/gitservice.h"

ConflictService::ConflictService(GitService* gitService)
    : gitService_(gitService)
{
}

Result<bool> ConflictService::hasConflicts(const QString& repoPath) const
{
    if (!gitService_)
        return Result<bool>::failure(QStringLiteral("GitService not initialized"));
    return gitService_->hasConflicts(repoPath);
}

Result<std::vector<ConflictFile>> ConflictService::listFiles(
    const QString& repoPath) const
{
    if (!gitService_)
        return Result<std::vector<ConflictFile>>::failure(
            QStringLiteral("GitService not initialized"));
    return gitService_->listConflictFiles(repoPath);
}

Result<void> ConflictService::acceptOurs(const QString& repoPath,
                                          const QString& filePath) const
{
    if (!gitService_)
        return Result<void>::failure(QStringLiteral("GitService not initialized"));
    return gitService_->checkoutOurs(repoPath, filePath);
}

Result<void> ConflictService::acceptTheirs(const QString& repoPath,
                                            const QString& filePath) const
{
    if (!gitService_)
        return Result<void>::failure(QStringLiteral("GitService not initialized"));
    return gitService_->checkoutTheirs(repoPath, filePath);
}

Result<void> ConflictService::markResolved(const QString& repoPath,
                                            const QString& filePath) const
{
    if (!gitService_)
        return Result<void>::failure(QStringLiteral("GitService not initialized"));
    return gitService_->markResolved(repoPath, filePath);
}
