#include "test/RemoteServiceTest.h"

#include "domain/Remote.h"
#include "infrastructure/gitcommandexecutor.h"
#include "services/gitservice.h"
#include "services/RemoteService.h"

#include <QDir>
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

    // 创建初始提交以满足 remote 操作要求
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

RemoteServiceTest::RemoteServiceTest() = default;

bool RemoteServiceTest::runAll(QString* errorMessage)
{
    if (!addRemoteTest(errorMessage)) return false;
    if (!removeRemoteTest(errorMessage)) return false;
    if (!setRemoteUrlTest(errorMessage)) return false;
    if (!renameRemoteTest(errorMessage)) return false;
    if (!duplicateRemoteNameTest(errorMessage)) return false;

    return true;
}

// ============================================================================
// 1. 添加 remote
// ============================================================================

bool RemoteServiceTest::addRemoteTest(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    const QString repoPath = tempDir.path();
    GitService gitService;
    RemoteService service(&gitService);

    // 添加 remote
    {
        const Result<void> result = service.addRemote(
            repoPath,
            QStringLiteral("origin"),
            QStringLiteral("https://github.com/test/repo.git"));

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("addRemote failed: %1").arg(result.errorMessage()));
        }
    }

    // 验证 remote 出现在列表中
    {
        const Result<std::vector<Remote>> result = service.listRemotes(repoPath);

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("listRemotes after add failed: %1")
                            .arg(result.errorMessage()));
        }

        const std::vector<Remote> remotes = result.value();

        if (remotes.empty()) {
            return fail(errorMessage,
                        QStringLiteral("remote list should not be empty after adding a remote"));
        }

        bool found = false;
        for (const Remote& r : remotes) {
            if (r.name() == QStringLiteral("origin")) {
                found = true;
                if (r.url() != QStringLiteral("https://github.com/test/repo.git")) {
                    return fail(errorMessage,
                                QStringLiteral("remote URL mismatch: %1").arg(r.url()));
                }
                break;
            }
        }

        if (!found) {
            return fail(errorMessage,
                        QStringLiteral("added remote 'origin' not found in list"));
        }
    }

    return true;
}

// ============================================================================
// 2. 删除 remote
// ============================================================================

bool RemoteServiceTest::removeRemoteTest(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    const QString repoPath = tempDir.path();
    GitService gitService;
    RemoteService service(&gitService);

    // 先添加 remote
    {
        const Result<void> result = service.addRemote(
            repoPath,
            QStringLiteral("todelete"),
            QStringLiteral("https://github.com/test/todelete.git"));

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("addRemote for delete test failed: %1")
                            .arg(result.errorMessage()));
        }
    }

    // 删除 remote
    {
        const Result<void> result = service.removeRemote(repoPath, QStringLiteral("todelete"));

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("removeRemote failed: %1").arg(result.errorMessage()));
        }
    }

    // 验证 remote 已不在列表中
    {
        const Result<std::vector<Remote>> result = service.listRemotes(repoPath);

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("listRemotes after remove failed: %1")
                            .arg(result.errorMessage()));
        }

        const std::vector<Remote> remotes = result.value();

        for (const Remote& r : remotes) {
            if (r.name() == QStringLiteral("todelete")) {
                return fail(errorMessage,
                            QStringLiteral("remote 'todelete' should not exist after removal"));
            }
        }
    }

    return true;
}

// ============================================================================
// 3. 修改 remote URL
// ============================================================================

bool RemoteServiceTest::setRemoteUrlTest(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    const QString repoPath = tempDir.path();
    GitService gitService;
    RemoteService service(&gitService);

    // 先添加 remote
    {
        const Result<void> result = service.addRemote(
            repoPath,
            QStringLiteral("origin"),
            QStringLiteral("https://github.com/test/old-url.git"));

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("addRemote for set-url test failed: %1")
                            .arg(result.errorMessage()));
        }
    }

    // 修改 URL
    const QString newUrl = QStringLiteral("https://github.com/test/new-url.git");
    {
        const Result<void> result = service.setRemoteUrl(repoPath, QStringLiteral("origin"), newUrl);

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("setRemoteUrl failed: %1").arg(result.errorMessage()));
        }
    }

    // 验证 URL 已更新
    {
        const Result<std::vector<Remote>> result = service.listRemotes(repoPath);

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("listRemotes after set-url failed: %1")
                            .arg(result.errorMessage()));
        }

        const std::vector<Remote> remotes = result.value();

        bool found = false;
        for (const Remote& r : remotes) {
            if (r.name() == QStringLiteral("origin")) {
                found = true;
                if (r.url() != newUrl) {
                    return fail(errorMessage,
                                QStringLiteral("remote URL should be '%1', got '%2'")
                                    .arg(newUrl, r.url()));
                }
                break;
            }
        }

        if (!found) {
            return fail(errorMessage,
                        QStringLiteral("remote 'origin' not found after set-url"));
        }
    }

    return true;
}

// ============================================================================
// 4. 重命名 remote
// ============================================================================

bool RemoteServiceTest::renameRemoteTest(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    const QString repoPath = tempDir.path();
    GitService gitService;
    RemoteService service(&gitService);

    // 先添加 remote
    {
        const Result<void> result = service.addRemote(
            repoPath,
            QStringLiteral("oldname"),
            QStringLiteral("https://github.com/test/repo.git"));

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("addRemote for rename test failed: %1")
                            .arg(result.errorMessage()));
        }
    }

    // 重命名
    {
        const Result<void> result = service.renameRemote(
            repoPath,
            QStringLiteral("oldname"),
            QStringLiteral("newname"));

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("renameRemote failed: %1").arg(result.errorMessage()));
        }
    }

    // 验证：旧名称不存在，新名称存在
    {
        const Result<std::vector<Remote>> result = service.listRemotes(repoPath);

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("listRemotes after rename failed: %1")
                            .arg(result.errorMessage()));
        }

        const std::vector<Remote> remotes = result.value();

        bool foundOld = false;
        bool foundNew = false;

        for (const Remote& r : remotes) {
            if (r.name() == QStringLiteral("oldname")) {
                foundOld = true;
            }
            if (r.name() == QStringLiteral("newname")) {
                foundNew = true;
            }
        }

        if (foundOld) {
            return fail(errorMessage,
                        QStringLiteral("old remote name 'oldname' should not exist after rename"));
        }

        if (!foundNew) {
            return fail(errorMessage,
                        QStringLiteral("new remote name 'newname' not found after rename"));
        }
    }

    return true;
}

// ============================================================================
// 5. remote 名称重复错误处理
// ============================================================================

bool RemoteServiceTest::duplicateRemoteNameTest(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    const QString repoPath = tempDir.path();
    GitService gitService;
    RemoteService service(&gitService);

    // 添加第一个 remote
    {
        const Result<void> result = service.addRemote(
            repoPath,
            QStringLiteral("origin"),
            QStringLiteral("https://github.com/test/repo1.git"));

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("first addRemote failed: %1").arg(result.errorMessage()));
        }
    }

    // 尝试以相同名称再次添加 → 应失败
    {
        const Result<void> result = service.addRemote(
            repoPath,
            QStringLiteral("origin"),
            QStringLiteral("https://github.com/test/repo2.git"));

        if (result.isSuccess()) {
            return fail(errorMessage,
                        QStringLiteral("addRemote with duplicate name should fail"));
        }
    }

    return true;
}

// ============================================================================
// fail 工具方法
// ============================================================================

bool RemoteServiceTest::fail(QString* errorMessage, const QString& message) const
{
    if (errorMessage) {
        *errorMessage = message;
    }
    return false;
}
