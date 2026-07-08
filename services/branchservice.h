#ifndef BRANCHSERVICE_H
#define BRANCHSERVICE_H

#include "domain/branch.h"
#include "infrastructure/result.h"

#include <QList>
#include <QString>

class GitService;

class BranchService
{
public:
    // 创建分支服务，依赖 GitService
    explicit BranchService(GitService* gitService);

    // 列出指定仓库的所有分支
    Result<QList<Branch>> listBranches(const QString& repoPath) const;

    // 获取指定仓库的当前分支名
    Result<QString> currentBranch(const QString& repoPath) const;

    // 创建新分支
    Result<void> createBranch(const QString& repoPath,
                              const QString& branchName) const;

    // 切换到指定分支
    Result<void> checkoutBranch(const QString& repoPath,
                                const QString& branchName) const;

    // 删除分支
    Result<void> deleteBranch(const QString& repoPath,
                              const QString& branchName,
                              bool force = false) const;

    // 合并指定分支到当前分支
    Result<void> mergeBranch(const QString& repoPath,
                             const QString& branchName) const;

    // 重命名分支
    Result<void> renameBranch(const QString& repoPath,
                              const QString& oldName,
                              const QString& newName) const;

private:
    // Git 核心服务
    GitService* gitService_;
};

#endif // BRANCHSERVICE_H
