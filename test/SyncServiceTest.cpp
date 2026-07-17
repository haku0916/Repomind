#include "test/SyncServiceTest.h"

#include "infrastructure/gitcommandexecutor.h"
#include "services/gitservice.h"

#include <QTemporaryDir>

namespace {

bool initTempRepo(const QString& path, QString* errorMessage)
{
    GitCommandExecutor executor;
    executor.setTimeoutMs(10000);

    const auto result = executor.run(QStringList() << QStringLiteral("init"), path);

    if (result.isFailure()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("git init process failed: %1").arg(result.errorMessage());
        }
        return false;
    }

    const auto cmdResult = result.value();

    if (!cmdResult.isSuccess()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("git init returned non-zero: %1").arg(cmdResult.message());
        }
        return false;
    }

    // 创建初始提交，使远程操作可测试
    {
        const auto commitResult = executor.run(
            QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                          << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                          << QStringLiteral("commit")
                          << QStringLiteral("--allow-empty")
                          << QStringLiteral("-m") << QStringLiteral("initial commit"),
            path);

        if (commitResult.isFailure() || !commitResult.value().isSuccess()) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("git commit failed in temp repo");
            }
            return false;
        }
    }

    return true;
}

} // anonymous namespace

// ============================================================================
// 构造 / runAll
// ============================================================================

SyncServiceTest::SyncServiceTest() = default;

bool SyncServiceTest::runAll(QString* errorMessage)
{
    // 空指针保护
    if (!fetchNullGitService(errorMessage)) return false;
    if (!pullNullGitService(errorMessage)) return false;
    if (!pushNullGitService(errorMessage)) return false;
    if (!pushWithRemoteNullGitService(errorMessage)) return false;
    if (!listRemotesNullGitService(errorMessage)) return false;
    if (!addRemoteNullGitService(errorMessage)) return false;
    if (!removeRemoteNullGitService(errorMessage)) return false;

    // 集成测试
    if (!fetchWithoutRemote(errorMessage)) return false;
    if (!listRemotesWithTempRepo(errorMessage)) return false;
    if (!addAndRemoveRemote(errorMessage)) return false;

    return true;
}

// ============================================================================
// 空指针保护测试
// ============================================================================

bool SyncServiceTest::fetchNullGitService(QString* errorMessage)
{
    SyncService service(nullptr);

    const Result<void> result = service.fetch(QStringLiteral("/some/repo"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("fetch with null GitService should fail"));
    }

    return true;
}

bool SyncServiceTest::pullNullGitService(QString* errorMessage)
{
    SyncService service(nullptr);

    const Result<void> result = service.pull(QStringLiteral("/some/repo"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("pull with null GitService should fail"));
    }

    return true;
}

bool SyncServiceTest::pushNullGitService(QString* errorMessage)
{
    SyncService service(nullptr);

    const Result<void> result = service.push(QStringLiteral("/some/repo"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("push with null GitService should fail"));
    }

    return true;
}

bool SyncServiceTest::pushWithRemoteNullGitService(QString* errorMessage)
{
    SyncService service(nullptr);

    const Result<void> result =
        service.push(QStringLiteral("/some/repo"),
                     QStringLiteral("origin"),
                     QStringLiteral("main"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("push(remote, branch) with null GitService should fail"));
    }

    return true;
}

bool SyncServiceTest::listRemotesNullGitService(QString* errorMessage)
{
    SyncService service(nullptr);

    const Result<QStringList> result = service.listRemotes(QStringLiteral("/some/repo"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("listRemotes with null GitService should fail"));
    }

    return true;
}

bool SyncServiceTest::addRemoteNullGitService(QString* errorMessage)
{
    SyncService service(nullptr);

    const Result<void> result =
        service.addRemote(QStringLiteral("/some/repo"),
                          QStringLiteral("origin"),
                          QStringLiteral("https://example.com/repo.git"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("addRemote with null GitService should fail"));
    }

    return true;
}

bool SyncServiceTest::removeRemoteNullGitService(QString* errorMessage)
{
    SyncService service(nullptr);

    const Result<void> result =
        service.removeRemote(QStringLiteral("/some/repo"), QStringLiteral("origin"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("removeRemote with null GitService should fail"));
    }

    return true;
}

// ============================================================================
// 集成测试（需要真实 git 仓库）
// ============================================================================

bool SyncServiceTest::fetchWithoutRemote(QString* errorMessage)
{
    // 验证 fetch 的两种行为（与 git CLI 语义一致）：
    // 1. 不指定远程时执行 git fetch，在没有 remote 的仓库里是无操作、成功返回
    // 2. 显式指定不存在的远程时应该失败，而非崩溃
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    GitService gitService;
    SyncService service(&gitService);

    // 不指定远程：git fetch 在无 remote 仓库中为无操作，应成功
    const Result<void> plainResult = service.fetch(tempDir.path());
    if (plainResult.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("plain fetch in repo without remote should be a no-op success, "
                                   "but failed: %1").arg(plainResult.errorMessage()));
    }

    // 显式指定不存在的远程：应失败
    const Result<void> result =
        service.fetch(tempDir.path(), QStringLiteral("nonexistent-remote"));
    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("fetch with nonexistent remote should fail, but succeeded"));
    }

    return true;
}

bool SyncServiceTest::listRemotesWithTempRepo(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    GitService gitService;
    SyncService service(&gitService);

    const Result<QStringList> result = service.listRemotes(tempDir.path());

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("listRemotes on valid repo failed: %1")
                        .arg(result.errorMessage()));
    }

    // 新初始化的仓库没有配置 remote，列表应为空
    const QStringList remotes = result.value();

    if (!remotes.isEmpty()) {
        return fail(errorMessage,
                    QStringLiteral("new repo should have no remotes, got %1").arg(remotes.size()));
    }

    return true;
}

bool SyncServiceTest::addAndRemoveRemote(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    GitService gitService;
    SyncService service(&gitService);

    const QString repoPath = tempDir.path();
    const QString remoteName = QStringLiteral("origin");
    const QString remoteUrl = QStringLiteral("https://github.com/test/example.git");

    // 添加 remote
    {
        const Result<void> result = service.addRemote(repoPath, remoteName, remoteUrl);

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("addRemote failed: %1").arg(result.errorMessage()));
        }
    }

    // 验证 remote 已出现在列表中
    {
        const Result<QStringList> listResult = service.listRemotes(repoPath);

        if (listResult.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("listRemotes after add failed: %1")
                            .arg(listResult.errorMessage()));
        }

        const QStringList remotes = listResult.value();

        if (!remotes.contains(remoteName)) {
            return fail(errorMessage,
                        QStringLiteral("added remote '%1' not found in list: %2")
                            .arg(remoteName, remotes.join(QStringLiteral(", "))));
        }
    }

    // 移除 remote
    {
        const Result<void> result = service.removeRemote(repoPath, remoteName);

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("removeRemote failed: %1").arg(result.errorMessage()));
        }
    }

    // 验证 remote 已从列表中移除
    {
        const Result<QStringList> listResult = service.listRemotes(repoPath);

        if (listResult.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("listRemotes after remove failed: %1")
                            .arg(listResult.errorMessage()));
        }

        const QStringList remotes = listResult.value();

        if (remotes.contains(remoteName)) {
            return fail(errorMessage,
                        QStringLiteral("removed remote '%1' should not be in list").arg(remoteName));
        }
    }

    return true;
}

// ============================================================================
// fail 工具方法
// ============================================================================

bool SyncServiceTest::fail(QString* errorMessage, const QString& message) const
{
    if (errorMessage) {
        *errorMessage = message;
    }
    return false;
}
