#ifndef GITSERVICE_H
#define GITSERVICE_H

#include "domain/branch.h"
#include "domain/commit.h"
#include "domain/diff.h"
#include "domain/filechange.h"
#include "domain/repository.h"
#include "domain/Remote.h"
#include "domain/Stash.h"
#include "infrastructure/gitcommandexecutor.h"
#include "infrastructure/result.h"

#include <QList>
#include <QString>
#include <QStringList>

class GitService
{
public:
    // 创建 Git 服务对象，并持有一个内部 GitCommandExecutor
    GitService();

    // 返回当前 git 可执行文件路径
    QString gitExecutablePath() const;

    // 设置 git 可执行文件路径
    void setGitExecutablePath(const QString& gitExecutablePath);

    // 返回 Git 命令超时时间，单位毫秒
    int timeoutMs() const;

    // 设置 Git 命令超时时间，单位毫秒
    void setTimeoutMs(int timeoutMs);

    // 检查当前环境是否可以执行 git 命令
    Result<void> checkGitAvailable() const;

    // 打开并读取一个本地 Git 仓库的基础信息
    Result<Repository> openRepository(const QString& repositoryPath) const;

    // 读取仓库当前工作区文件变更
    Result<QList<FileChange>> status(const QString& repositoryPath) const;

    // 读取指定文件或整个仓库的原始 diff 文本
    Result<QString> rawDiff(const QString& repositoryPath,
                            const QString& filePath = QString()) const;

    Result<QString> rawCommitDiff(const QString& repositoryPath,
                                  const QString& commitHash) const;

    // 读取指定文件或整个仓库的结构化 diff 对象
    Result<Diff> diff(const QString& repositoryPath,
                      const QString& filePath = QString()) const;

    // 读取提交历史列表
    Result<QList<Commit>> commitHistory(const QString& repositoryPath,
                                        int maxCount = 100) const;

    // 读取本地分支和远程分支列表
    Result<QList<Branch>> branches(const QString& repositoryPath) const;

    // 读取当前分支名称
    Result<QString> currentBranch(const QString& repositoryPath) const;

    // 暂存指定文件
    Result<void> stageFile(const QString& repositoryPath,
                           const QString& filePath) const;

    // 取消暂存指定文件
    Result<void> unstageFile(const QString& repositoryPath,
                             const QString& filePath) const;

    // 创建一次提交
    Result<void> commit(const QString& repositoryPath,
                        const QString& message) const;

    // 从远程仓库获取最新信息
    Result<void> fetch(const QString& repositoryPath,
                       const QString& remoteName = QStringLiteral("origin")) const;

    // 拉取当前分支的远程更新
    Result<void> pull(const QString& repositoryPath) const;

    // 推送当前分支或指定分支到远程仓库
    Result<void> push(const QString& repositoryPath,
                      const QString& remoteName = QString(),
                      const QString& branchName = QString()) const;

    // --- 仓库初始化与克隆 ---

    // 在指定路径初始化一个新的 Git 仓库
    Result<void> init(const QString& path) const;

    // 克隆远程仓库到本地目标路径
    Result<void> clone(const QString& url,
                       const QString& targetPath) const;

    // 判断指定路径是否为 Git 仓库
    Result<bool> isGitRepository(const QString& path) const;

    // --- 分支管理 ---

    // 在指定仓库中创建新分支
    Result<void> createBranch(const QString& repoPath,
                              const QString& branchName) const;

    // 切换到指定分支
    Result<void> checkoutBranch(const QString& repoPath,
                                const QString& branchName) const;

    // 删除指定分支
    Result<void> deleteBranch(const QString& repoPath,
                              const QString& branchName,
                              bool force = false) const;

    // 将指定分支合并到当前分支
    Result<void> merge(const QString& repoPath,
                       const QString& branchName) const;

    // 重命名分支
    Result<void> renameBranch(const QString& repoPath,
                              const QString& oldName,
                              const QString& newName) const;

    // --- Remote 管理 ---

    // 列出指定仓库的所有 remote 名称
    Result<QStringList> listRemotes(const QString& repoPath) const;

    // 添加一个 remote
    Result<void> addRemote(const QString& repoPath,
                           const QString& name,
                           const QString& url) const;

    // 移除一个 remote
    Result<void> removeRemote(const QString& repoPath,
                              const QString& name) const;

    // 获取 remote 详细信息列表（名称、fetch URL、push URL）
    Result<std::vector<Remote>> remoteDetails(const QString& repoPath) const;

    // 重命名 remote
    Result<void> renameRemote(const QString& repoPath,
                              const QString& oldName,
                              const QString& newName) const;

    // 修改 remote URL
    Result<void> setRemoteUrl(const QString& repoPath,
                              const QString& name,
                              const QString& url) const;

    // --- Stash 管理 ---

    // 列出指定仓库的所有 stash
    Result<std::vector<Stash>> listStashes(const QString& repoPath) const;

    // 创建一个新的 stash
    Result<void> createStash(const QString& repoPath, const QString& message) const;

    // 应用指定索引的 stash
    Result<void> applyStash(const QString& repoPath, int index) const;

    // 删除指定索引的 stash
    Result<void> dropStash(const QString& repoPath, int index) const;

    // 显示指定索引的 stash diff
    Result<Diff> showStashDiff(const QString& repoPath, int index) const;

private:
    // 底层 Git 命令执行器
    GitCommandExecutor m_executor;
};

#endif // GITSERVICE_H
