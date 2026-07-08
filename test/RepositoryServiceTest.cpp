#include "test/RepositoryServiceTest.h"

#include "domain/repository.h"
#include "infrastructure/gitcommandexecutor.h"
#include "services/gitservice.h"
#include "services/settingsservice.h"

#include <QDir>
#include <QTemporaryDir>

namespace {

// 测试专用 org/app 名，隔离 QSettings 避免污染用户真实配置
const QString kTestOrg = QStringLiteral("RepoMindTest_RepositoryService");
const QString kTestApp = QStringLiteral("RepoMindTest");

// 使用 QTemporaryDir + git init + 初始提交创建最小可用仓库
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

    // 创建初始提交，使 HEAD 可解析（否则 currentBranch 会失败）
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

RepositoryServiceTest::RepositoryServiceTest() = default;

bool RepositoryServiceTest::runAll(QString* errorMessage)
{
    // 空指针保护
    if (!openRepositoryNullGitService(errorMessage)) return false;
    if (!initRepositoryNullGitService(errorMessage)) return false;
    if (!cloneRepositoryNullGitService(errorMessage)) return false;
    if (!currentBranchNullGitService(errorMessage)) return false;
    if (!isGitRepositoryNullGitService(errorMessage)) return false;

    // currentRepository 状态管理
    if (!currentRepositoryWhenNoneOpen(errorMessage)) return false;
    if (!closeRepositoryMatchingPath(errorMessage)) return false;
    if (!closeRepositoryNonMatchingPath(errorMessage)) return false;

    // 集成测试
    if (!openRepositoryWithTempRepo(errorMessage)) return false;
    if (!initRepositoryThroughService(errorMessage)) return false;
    if (!currentBranchWithTempRepo(errorMessage)) return false;
    if (!isGitRepositoryWithTempRepo(errorMessage)) return false;

    // SettingsService 委托
    if (!recentRepositoriesNullSettingsService(errorMessage)) return false;
    if (!recentRepositoryPathsNullSettingsService(errorMessage)) return false;
    if (!addRecentRepositoryNullSettingsService(errorMessage)) return false;
    if (!removeRecentRepositoryNullSettingsService(errorMessage)) return false;
    if (!recentRepositoriesDelegation(errorMessage)) return false;
    if (!recentRepositoryPathsDelegation(errorMessage)) return false;

    return true;
}

// ============================================================================
// 空指针保护测试
// ============================================================================

bool RepositoryServiceTest::openRepositoryNullGitService(QString* errorMessage)
{
    SettingsService settings;
    RepositoryService service(nullptr, &settings);

    const Result<Repository> result = service.openRepository(QStringLiteral("/some/path"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("openRepository with null GitService should fail"));
    }

    return true;
}

bool RepositoryServiceTest::initRepositoryNullGitService(QString* errorMessage)
{
    SettingsService settings;
    RepositoryService service(nullptr, &settings);

    const Result<Repository> result = service.initRepository(QStringLiteral("/some/path"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("initRepository with null GitService should fail"));
    }

    return true;
}

bool RepositoryServiceTest::cloneRepositoryNullGitService(QString* errorMessage)
{
    SettingsService settings;
    RepositoryService service(nullptr, &settings);

    const Result<Repository> result =
        service.cloneRepository(QStringLiteral("https://example.com/repo.git"),
                                QStringLiteral("/target"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("cloneRepository with null GitService should fail"));
    }

    return true;
}

bool RepositoryServiceTest::currentBranchNullGitService(QString* errorMessage)
{
    SettingsService settings;
    RepositoryService service(nullptr, &settings);

    const Result<QString> result = service.currentBranch(QStringLiteral("/some/path"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("currentBranch with null GitService should fail"));
    }

    return true;
}

bool RepositoryServiceTest::isGitRepositoryNullGitService(QString* errorMessage)
{
    SettingsService settings;
    RepositoryService service(nullptr, &settings);

    const Result<bool> result = service.isGitRepository(QStringLiteral("/some/path"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("isGitRepository with null GitService should fail"));
    }

    return true;
}

// ============================================================================
// currentRepository 状态管理
// ============================================================================

bool RepositoryServiceTest::currentRepositoryWhenNoneOpen(QString* errorMessage)
{
    GitService gitService;
    SettingsService settings;
    RepositoryService service(&gitService, &settings);

    const Result<Repository> result = service.currentRepository();

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("currentRepository should fail when no repo is open"));
    }

    return true;
}

bool RepositoryServiceTest::closeRepositoryMatchingPath(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    GitService gitService;
    SettingsService settings;
    RepositoryService service(&gitService, &settings);

    // 打开仓库，使 currentRepository_ 有值
    const Result<Repository> openResult = service.openRepository(tempDir.path());
    if (openResult.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("openRepository failed: %1").arg(openResult.errorMessage()));
    }

    // 确认 currentRepository 不再为空
    {
        const Result<Repository> curResult = service.currentRepository();
        if (curResult.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("currentRepository should succeed after open: %1")
                            .arg(curResult.errorMessage()));
        }
    }

    // 关闭匹配路径的仓库
    const Result<void> closeResult = service.closeRepository(tempDir.path());
    if (closeResult.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("closeRepository should succeed: %1")
                        .arg(closeResult.errorMessage()));
    }

    // 关闭后 currentRepository 应为空
    {
        const Result<Repository> curResult = service.currentRepository();
        if (curResult.isSuccess()) {
            return fail(errorMessage,
                        QStringLiteral("currentRepository should fail after close"));
        }
    }

    return true;
}

bool RepositoryServiceTest::closeRepositoryNonMatchingPath(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    GitService gitService;
    SettingsService settings;
    RepositoryService service(&gitService, &settings);

    const Result<Repository> openResult = service.openRepository(tempDir.path());
    if (openResult.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("openRepository failed: %1").arg(openResult.errorMessage()));
    }

    // 关闭一个不同路径的仓库，不应影响 currentRepository_
    const Result<void> closeResult =
        service.closeRepository(QStringLiteral("/completely/different/path"));

    if (closeResult.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("closeRepository with non-matching path should succeed"));
    }

    // currentRepository 应仍然有效
    {
        const Result<Repository> curResult = service.currentRepository();
        if (curResult.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("currentRepository should still be valid after closing non-matching path"));
        }
    }

    return true;
}

// ============================================================================
// 集成测试（需要真实 git 仓库）
// ============================================================================

bool RepositoryServiceTest::openRepositoryWithTempRepo(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    GitService gitService;
    SettingsService settings;
    RepositoryService service(&gitService, &settings);

    const Result<Repository> result = service.openRepository(tempDir.path());

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("openRepository on valid git repo failed: %1")
                        .arg(result.errorMessage()));
    }

    const Repository repo = result.value();
    if (!repo.isValid()) {
        return fail(errorMessage,
                    QStringLiteral("opened repository should be valid"));
    }

    if (repo.localPath().isEmpty()) {
        return fail(errorMessage,
                    QStringLiteral("opened repository should have a localPath"));
    }

    return true;
}

bool RepositoryServiceTest::initRepositoryThroughService(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    // 在临时目录下创建一个子目录用于 init
    const QString repoPath = tempDir.path() + QStringLiteral("/new-repo");

    GitService gitService;
    SettingsService settings;
    RepositoryService service(&gitService, &settings);

    const Result<Repository> result = service.initRepository(repoPath);

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("initRepository failed: %1").arg(result.errorMessage()));
    }

    const Repository repo = result.value();
    if (!repo.isValid()) {
        return fail(errorMessage,
                    QStringLiteral("initRepository result should be valid"));
    }

    // 确认 init 后仓库目录存在
    if (!QDir(repoPath).exists()) {
        return fail(errorMessage,
                    QStringLiteral("repository directory should exist after init"));
    }

    return true;
}

bool RepositoryServiceTest::currentBranchWithTempRepo(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    GitService gitService;
    SettingsService settings;
    RepositoryService service(&gitService, &settings);

    const Result<QString> result = service.currentBranch(tempDir.path());

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("currentBranch on valid repo failed: %1")
                        .arg(result.errorMessage()));
    }

    // 新初始化的仓库默认分支名通常为 "master" 或 "main"
    const QString branch = result.value();
    if (branch.isEmpty()) {
        return fail(errorMessage,
                    QStringLiteral("currentBranch should not be empty for a valid repo"));
    }

    return true;
}

bool RepositoryServiceTest::isGitRepositoryWithTempRepo(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    QTemporaryDir normalDir;
    if (!normalDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create normal directory"));
    }

    GitService gitService;
    SettingsService settings;
    RepositoryService service(&gitService, &settings);

    // 测试 git 仓库路径
    {
        const Result<bool> result = service.isGitRepository(tempDir.path());

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("isGitRepository on valid repo failed: %1")
                            .arg(result.errorMessage()));
        }

        if (!result.value()) {
            return fail(errorMessage,
                        QStringLiteral("isGitRepository should return true for a git repo"));
        }
    }

    // 测试普通目录
    {
        const Result<bool> result = service.isGitRepository(normalDir.path());

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("isGitRepository on normal dir failed: %1")
                            .arg(result.errorMessage()));
        }

        if (result.value()) {
            return fail(errorMessage,
                        QStringLiteral("isGitRepository should return false for a normal directory"));
        }
    }

    return true;
}

// ============================================================================
// SettingsService 委托测试
// ============================================================================

bool RepositoryServiceTest::recentRepositoriesNullSettingsService(QString* errorMessage)
{
    RepositoryService service(nullptr, nullptr);

    const QList<Repository> repos = service.recentRepositories();

    if (!repos.isEmpty()) {
        return fail(errorMessage,
                    QStringLiteral("recentRepositories with null SettingsService should return empty list"));
    }

    return true;
}

bool RepositoryServiceTest::recentRepositoryPathsNullSettingsService(QString* errorMessage)
{
    RepositoryService service(nullptr, nullptr);

    const QStringList paths = service.recentRepositoryPaths();

    if (!paths.isEmpty()) {
        return fail(errorMessage,
                    QStringLiteral("recentRepositoryPaths with null SettingsService should return empty list"));
    }

    return true;
}

bool RepositoryServiceTest::addRecentRepositoryNullSettingsService(QString* errorMessage)
{
    RepositoryService service(nullptr, nullptr);

    Repository repo(QStringLiteral("/test/path"), QStringLiteral("test-repo"));
    // 不应崩溃
    service.addRecentRepository(repo);

    return true;
}

bool RepositoryServiceTest::removeRecentRepositoryNullSettingsService(QString* errorMessage)
{
    RepositoryService service(nullptr, nullptr);

    // 不应崩溃
    service.removeRecentRepository(QStringLiteral("/test/path"));

    return true;
}

bool RepositoryServiceTest::recentRepositoriesDelegation(QString* errorMessage)
{
    // 使用独立的 org/app 名避免污染真实配置
    SettingsService settings(QStringLiteral("RepoMindTest_RepositoriesDelegation"),
                             QStringLiteral("RepoMindTest"));

    GitService gitService;
    RepositoryService service(&gitService, &settings);

    // 初始应为空
    {
        const QList<Repository> repos = service.recentRepositories();
        if (!repos.isEmpty()) {
            return fail(errorMessage,
                        QStringLiteral("recentRepositories should be empty initially"));
        }
    }

    // 添加一个仓库
    Repository repo(QStringLiteral("/home/user/my-project"), QStringLiteral("my-project"));
    repo.setCurrentBranch(QStringLiteral("main"));
    service.addRecentRepository(repo);

    // 验证已添加
    {
        const QList<Repository> repos = service.recentRepositories();
        if (repos.size() != 1) {
            return fail(errorMessage,
                        QStringLiteral("recentRepositories should contain 1 entry after add, got %1")
                            .arg(repos.size()));
        }

        if (repos.first().name() != QStringLiteral("my-project")) {
            return fail(errorMessage,
                        QStringLiteral("repository name mismatch: %1").arg(repos.first().name()));
        }
    }

    // 移除仓库
    service.removeRecentRepository(QStringLiteral("/home/user/my-project"));

    {
        const QList<Repository> repos = service.recentRepositories();
        if (!repos.isEmpty()) {
            return fail(errorMessage,
                        QStringLiteral("recentRepositories should be empty after remove, got %1 entries")
                            .arg(repos.size()));
        }
    }

    // 清理测试配置
    settings.clear();

    return true;
}

bool RepositoryServiceTest::recentRepositoryPathsDelegation(QString* errorMessage)
{
    SettingsService settings(QStringLiteral("RepoMindTest_RepositoryPathsDelegation"),
                             QStringLiteral("RepoMindTest"));

    GitService gitService;
    RepositoryService service(&gitService, &settings);

    // 添加两个仓库
    Repository repo1(QStringLiteral("/home/user/project-a"), QStringLiteral("project-a"));
    Repository repo2(QStringLiteral("/home/user/project-b"), QStringLiteral("project-b"));
    service.addRecentRepository(repo1);
    service.addRecentRepository(repo2);

    const QStringList paths = service.recentRepositoryPaths();

    if (paths.size() != 2) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("recentRepositoryPaths should return 2 paths, got %1").arg(paths.size()));
    }

    // 最新添加的排在前面
    if (!paths.contains(QStringLiteral("/home/user/project-a"))
        || !paths.contains(QStringLiteral("/home/user/project-b"))) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("recentRepositoryPaths missing expected paths"));
    }

    settings.clear();
    return true;
}

// ============================================================================
// fail 工具方法
// ============================================================================

bool RepositoryServiceTest::fail(QString* errorMessage, const QString& message) const
{
    if (errorMessage) {
        *errorMessage = message;
    }
    return false;
}
