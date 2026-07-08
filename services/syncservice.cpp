#include "syncservice.h"

#include "services/gitservice.h"

SyncService::SyncService(GitService* gitService)
    : gitService_(gitService)
{
}

Result<void> SyncService::fetch(const QString& repoPath) const
{
    if (gitService_ == nullptr) {
        return Result<void>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->fetch(repoPath);
}

Result<void> SyncService::pull(const QString& repoPath) const
{
    if (gitService_ == nullptr) {
        return Result<void>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->pull(repoPath);
}

Result<void> SyncService::push(const QString& repoPath) const
{
    if (gitService_ == nullptr) {
        return Result<void>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->push(repoPath);
}

Result<void> SyncService::push(const QString& repoPath,
                               const QString& remote,
                               const QString& branch) const
{
    if (gitService_ == nullptr) {
        return Result<void>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->push(repoPath, remote, branch);
}

Result<QStringList> SyncService::listRemotes(const QString& repoPath) const
{
    if (gitService_ == nullptr) {
        return Result<QStringList>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->listRemotes(repoPath);
}

Result<void> SyncService::addRemote(const QString& repoPath,
                                    const QString& name,
                                    const QString& url) const
{
    if (gitService_ == nullptr) {
        return Result<void>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->addRemote(repoPath, name, url);
}

Result<void> SyncService::removeRemote(const QString& repoPath,
                                       const QString& name) const
{
    if (gitService_ == nullptr) {
        return Result<void>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->removeRemote(repoPath, name);
}
