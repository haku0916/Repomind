#include "StashService.h"

#include "services/gitservice.h"

StashService::StashService(GitService* gitService)
    : gitService_(gitService)
{
}

Result<std::vector<Stash>> StashService::list(const QString& repoPath) const
{
    if (gitService_ == nullptr) {
        return Result<std::vector<Stash>>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->listStashes(repoPath);
}

Result<void> StashService::save(const QString& repoPath, const QString& message) const
{
    if (gitService_ == nullptr) {
        return Result<void>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->createStash(repoPath, message);
}

Result<void> StashService::apply(const QString& repoPath, int index) const
{
    if (gitService_ == nullptr) {
        return Result<void>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->applyStash(repoPath, index);
}

Result<void> StashService::drop(const QString& repoPath, int index) const
{
    if (gitService_ == nullptr) {
        return Result<void>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->dropStash(repoPath, index);
}

Result<Diff> StashService::diff(const QString& repoPath, int index) const
{
    if (gitService_ == nullptr) {
        return Result<Diff>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->showStashDiff(repoPath, index);
}
