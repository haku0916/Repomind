#include "test/StashServiceTest.h"

#include "domain/Stash.h"
#include "domain/diff.h"
#include "infrastructure/gitcommandexecutor.h"
#include "services/gitservice.h"
#include "services/StashService.h"

#include <QDir>
#include <QTemporaryDir>
#include <QFile>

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

    // 创建初始提交，使 stash 操作可用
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

// 在工作区创建一个文件并提交，然后修改以产生可供 stash 的变更
bool createStashableChange(const QString& repoPath, const QString& fileName, QString* errorMessage)
{
    GitCommandExecutor executor;

    // 创建文件并提交
    {
        QFile file(repoPath + QDir::separator() + fileName);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("failed to create test file: %1").arg(fileName);
            }
            return false;
        }
        file.write("original content\n");
        file.close();

        const auto addResult = executor.run(
            QStringList() << QStringLiteral("add") << fileName, repoPath);

        if (addResult.isFailure() || !addResult.value().isSuccess()) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("git add failed");
            }
            return false;
        }

        const auto commitResult = executor.run(
            QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                          << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                          << QStringLiteral("commit")
                          << QStringLiteral("-m") << QStringLiteral("add test file"),
            repoPath);

        if (commitResult.isFailure() || !commitResult.value().isSuccess()) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("git commit test file failed");
            }
            return false;
        }
    }

    // 修改文件以产生工作区变更
    {
        QFile file(repoPath + QDir::separator() + fileName);
        if (!file.open(QIODevice::Append | QIODevice::Text)) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("failed to modify test file: %1").arg(fileName);
            }
            return false;
        }
        file.write("modified content\n");
        file.close();
    }

    return true;
}

} // anonymous namespace

// ============================================================================
// 构造 / runAll
// ============================================================================

StashServiceTest::StashServiceTest() = default;

bool StashServiceTest::runAll(QString* errorMessage)
{
    // 空指针保护
    if (!listStashesNullGitService(errorMessage)) return false;
    if (!saveStashNullGitService(errorMessage)) return false;
    if (!applyStashNullGitService(errorMessage)) return false;
    if (!dropStashNullGitService(errorMessage)) return false;
    if (!diffNullGitService(errorMessage)) return false;

    // 集成测试
    if (!listStashesWithTempRepo(errorMessage)) return false;
    if (!saveAndListStash(errorMessage)) return false;
    if (!saveApplyAndDropStash(errorMessage)) return false;
    if (!stashDiffWithTempRepo(errorMessage)) return false;

    return true;
}

// ============================================================================
// 空指针保护测试
// ============================================================================

bool StashServiceTest::listStashesNullGitService(QString* errorMessage)
{
    StashService service(nullptr);

    const Result<std::vector<Stash>> result = service.list(QStringLiteral("/some/repo"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("list with null GitService should fail"));
    }

    return true;
}

bool StashServiceTest::saveStashNullGitService(QString* errorMessage)
{
    StashService service(nullptr);

    const Result<void> result =
        service.save(QStringLiteral("/some/repo"), QStringLiteral("test stash"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("save with null GitService should fail"));
    }

    return true;
}

bool StashServiceTest::applyStashNullGitService(QString* errorMessage)
{
    StashService service(nullptr);

    const Result<void> result = service.apply(QStringLiteral("/some/repo"), 0);

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("apply with null GitService should fail"));
    }

    return true;
}

bool StashServiceTest::dropStashNullGitService(QString* errorMessage)
{
    StashService service(nullptr);

    const Result<void> result = service.drop(QStringLiteral("/some/repo"), 0);

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("drop with null GitService should fail"));
    }

    return true;
}

bool StashServiceTest::diffNullGitService(QString* errorMessage)
{
    StashService service(nullptr);

    const Result<Diff> result = service.diff(QStringLiteral("/some/repo"), 0);

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("diff with null GitService should fail"));
    }

    return true;
}

// ============================================================================
// 集成测试（需要真实 git 仓库）
// ============================================================================

bool StashServiceTest::listStashesWithTempRepo(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    GitService gitService;
    StashService service(&gitService);

    const Result<std::vector<Stash>> result = service.list(tempDir.path());

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("list on valid repo failed: %1")
                        .arg(result.errorMessage()));
    }

    // 初始仓库可能没有 stash，但不应该失败
    return true;
}

bool StashServiceTest::saveAndListStash(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    const QString repoPath = tempDir.path();

    // 创建测试文件以产生工作区变更
    if (!createStashableChange(repoPath, QStringLiteral("test.txt"), errorMessage)) {
        return false;
    }

    GitService gitService;
    StashService service(&gitService);

    // 保存 stash
    {
        const Result<void> result = service.save(repoPath, QStringLiteral("test stash message"));

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("save stash failed: %1").arg(result.errorMessage()));
        }
    }

    // 验证 stash 出现在列表中
    {
        const Result<std::vector<Stash>> result = service.list(repoPath);

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("list after save failed: %1")
                            .arg(result.errorMessage()));
        }

        const std::vector<Stash> stashes = result.value();

        if (stashes.empty()) {
            return fail(errorMessage,
                        QStringLiteral("stash list should not be empty after saving a stash"));
        }

        if (stashes[0].index() != 0) {
            return fail(errorMessage,
                        QStringLiteral("first stash index should be 0, got %1")
                            .arg(stashes[0].index()));
        }
    }

    return true;
}

bool StashServiceTest::saveApplyAndDropStash(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    const QString repoPath = tempDir.path();

    // 创建测试文件
    if (!createStashableChange(repoPath, QStringLiteral("apply-test.txt"), errorMessage)) {
        return false;
    }

    GitService gitService;
    StashService service(&gitService);

    // 保存 stash
    {
        const Result<void> result = service.save(repoPath, QStringLiteral("stash for apply test"));

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("save stash failed: %1").arg(result.errorMessage()));
        }
    }

    // 应用 stash
    {
        const Result<void> result = service.apply(repoPath, 0);

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("apply stash failed: %1").arg(result.errorMessage()));
        }
    }

    // 重新保存 stash 以便测试 drop
    {
        if (!createStashableChange(repoPath, QStringLiteral("drop-test.txt"), errorMessage)) {
            return false;
        }

        const Result<void> result = service.save(repoPath, QStringLiteral("stash for drop test"));

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("save stash for drop failed: %1").arg(result.errorMessage()));
        }
    }

    // 删除 stash
    {
        const Result<void> result = service.drop(repoPath, 0);

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("drop stash failed: %1").arg(result.errorMessage()));
        }
    }

    return true;
}

bool StashServiceTest::stashDiffWithTempRepo(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    const QString repoPath = tempDir.path();

    // 创建测试文件
    if (!createStashableChange(repoPath, QStringLiteral("diff-test.txt"), errorMessage)) {
        return false;
    }

    GitService gitService;
    StashService service(&gitService);

    // 保存 stash
    {
        const Result<void> result = service.save(repoPath, QStringLiteral("stash for diff test"));

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("save stash failed: %1").arg(result.errorMessage()));
        }
    }

    // 查看 stash diff
    {
        const Result<Diff> result = service.diff(repoPath, 0);

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("stash diff failed: %1").arg(result.errorMessage()));
        }

        const Diff& diff = result.value();

        if (diff.isEmpty()) {
            return fail(errorMessage,
                        QStringLiteral("stash diff should not be empty for a stash with changes"));
        }
    }

    return true;
}

// ============================================================================
// fail 工具方法
// ============================================================================

bool StashServiceTest::fail(QString* errorMessage, const QString& message) const
{
    if (errorMessage) {
        *errorMessage = message;
    }
    return false;
}
