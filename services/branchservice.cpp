#include "branchservice.h"

#include "services/gitservice.h"

BranchService::BranchService(GitService* gitService)
    : gitService_(gitService)
{
}

Result<QList<Branch>> BranchService::listBranches(const QString& repoPath) const
{
    if (gitService_ == nullptr) {
        return Result<QList<Branch>>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->branches(repoPath);
}

Result<QString> BranchService::currentBranch(const QString& repoPath) const
{
    if (gitService_ == nullptr) {
        return Result<QString>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->currentBranch(repoPath);
}

Result<void> BranchService::createBranch(const QString& repoPath,
                                         const QString& branchName) const
{
    if (gitService_ == nullptr) {
        return Result<void>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->createBranch(repoPath, branchName);
}

Result<void> BranchService::checkoutBranch(const QString& repoPath,
                                           const QString& branchName) const
{
    if (gitService_ == nullptr) {
        return Result<void>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->checkoutBranch(repoPath, branchName);
}

Result<void> BranchService::deleteBranch(const QString& repoPath,
                                         const QString& branchName,
                                         bool force) const
{
    if (gitService_ == nullptr) {
        return Result<void>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->deleteBranch(repoPath, branchName, force);
}

Result<void> BranchService::mergeBranch(const QString& repoPath,
                                        const QString& branchName) const
{
    if (gitService_ == nullptr) {
        return Result<void>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->merge(repoPath, branchName);
}

Result<void> BranchService::renameBranch(const QString& repoPath,
                                         const QString& oldName,
                                         const QString& newName) const
{
    if (gitService_ == nullptr) {
        return Result<void>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->renameBranch(repoPath, oldName, newName);
}
