#include "test/BranchServiceTest.h"

#include "domain/branch.h"
#include "infrastructure/gitcommandexecutor.h"
#include "services/gitservice.h"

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

    // 创建初始提交，使分支操作（merge、delete 等）可用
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

BranchServiceTest::BranchServiceTest() = default;

bool BranchServiceTest::runAll(QString* errorMessage)
{
    // 空指针保护
    if (!listBranchesNullGitService(errorMessage)) return false;
    if (!currentBranchNullGitService(errorMessage)) return false;
    if (!createBranchNullGitService(errorMessage)) return false;
    if (!checkoutBranchNullGitService(errorMessage)) return false;
    if (!deleteBranchNullGitService(errorMessage)) return false;
    if (!mergeBranchNullGitService(errorMessage)) return false;
    if (!renameBranchNullGitService(errorMessage)) return false;

    // 集成测试
    if (!listBranchesWithTempRepo(errorMessage)) return false;
    if (!currentBranchWithTempRepo(errorMessage)) return false;
    if (!createAndDeleteBranch(errorMessage)) return false;
    if (!checkoutBranch(errorMessage)) return false;
    if (!renameBranch(errorMessage)) return false;

    return true;
}

// ============================================================================
// 空指针保护测试
// ============================================================================

bool BranchServiceTest::listBranchesNullGitService(QString* errorMessage)
{
    BranchService service(nullptr);

    const Result<QList<Branch>> result = service.listBranches(QStringLiteral("/some/repo"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("listBranches with null GitService should fail"));
    }

    return true;
}

bool BranchServiceTest::currentBranchNullGitService(QString* errorMessage)
{
    BranchService service(nullptr);

    const Result<QString> result = service.currentBranch(QStringLiteral("/some/repo"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("currentBranch with null GitService should fail"));
    }

    return true;
}

bool BranchServiceTest::createBranchNullGitService(QString* errorMessage)
{
    BranchService service(nullptr);

    const Result<void> result =
        service.createBranch(QStringLiteral("/some/repo"), QStringLiteral("feature-x"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("createBranch with null GitService should fail"));
    }

    return true;
}

bool BranchServiceTest::checkoutBranchNullGitService(QString* errorMessage)
{
    BranchService service(nullptr);

    const Result<void> result =
        service.checkoutBranch(QStringLiteral("/some/repo"), QStringLiteral("main"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("checkoutBranch with null GitService should fail"));
    }

    return true;
}

bool BranchServiceTest::deleteBranchNullGitService(QString* errorMessage)
{
    BranchService service(nullptr);

    const Result<void> result =
        service.deleteBranch(QStringLiteral("/some/repo"), QStringLiteral("old-branch"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("deleteBranch with null GitService should fail"));
    }

    return true;
}

bool BranchServiceTest::mergeBranchNullGitService(QString* errorMessage)
{
    BranchService service(nullptr);

    const Result<void> result =
        service.mergeBranch(QStringLiteral("/some/repo"), QStringLiteral("feature"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("mergeBranch with null GitService should fail"));
    }

    return true;
}

bool BranchServiceTest::renameBranchNullGitService(QString* errorMessage)
{
    BranchService service(nullptr);

    const Result<void> result =
        service.renameBranch(QStringLiteral("/some/repo"),
                             QStringLiteral("old-name"),
                             QStringLiteral("new-name"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("renameBranch with null GitService should fail"));
    }

    return true;
}

// ============================================================================
// 集成测试（需要真实 git 仓库）
// ============================================================================

bool BranchServiceTest::listBranchesWithTempRepo(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    GitService gitService;
    BranchService service(&gitService);

    const Result<QList<Branch>> result = service.listBranches(tempDir.path());

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("listBranches on valid repo failed: %1")
                        .arg(result.errorMessage()));
    }

    const QList<Branch> branches = result.value();

    if (branches.isEmpty()) {
        return fail(errorMessage,
                    QStringLiteral("listBranches should return at least one branch in a repo with a commit"));
    }

    // 初始提交后应至少存在一个分支
    bool hasLocalBranch = false;
    for (const Branch& branch : branches) {
        if (branch.isLocal()) {
            hasLocalBranch = true;
            break;
        }
    }

    if (!hasLocalBranch) {
        return fail(errorMessage,
                    QStringLiteral("listBranches should include at least one local branch"));
    }

    return true;
}

bool BranchServiceTest::currentBranchWithTempRepo(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    GitService gitService;
    BranchService service(&gitService);

    const Result<QString> result = service.currentBranch(tempDir.path());

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("currentBranch on valid repo failed: %1")
                        .arg(result.errorMessage()));
    }

    const QString branch = result.value();

    if (branch.isEmpty()) {
        return fail(errorMessage,
                    QStringLiteral("currentBranch should not be empty for a valid repo"));
    }

    return true;
}

bool BranchServiceTest::createAndDeleteBranch(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    GitService gitService;
    BranchService service(&gitService);

    const QString newBranchName = QStringLiteral("test-feature-branch");
    const QString repoPath = tempDir.path();

    // 创建分支
    {
        const Result<void> result = service.createBranch(repoPath, newBranchName);

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("createBranch failed: %1").arg(result.errorMessage()));
        }
    }

    // 验证分支已出现在列表中
    {
        const Result<QList<Branch>> listResult = service.listBranches(repoPath);

        if (listResult.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("listBranches after create failed: %1")
                            .arg(listResult.errorMessage()));
        }

        bool found = false;
        const QList<Branch> branches = listResult.value();
        for (const Branch& branch : branches) {
            if (branch.name() == newBranchName) {
                found = true;
                break;
            }
        }

        if (!found) {
            return fail(errorMessage,
                        QStringLiteral("newly created branch '%1' not found in branch list")
                            .arg(newBranchName));
        }
    }

    // 删除分支（需要 force，因为该分支未合并）
    {
        const Result<void> result = service.deleteBranch(repoPath, newBranchName, true);

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("deleteBranch failed: %1").arg(result.errorMessage()));
        }
    }

    // 验证分支已从列表中移除
    {
        const Result<QList<Branch>> listResult = service.listBranches(repoPath);

        if (listResult.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("listBranches after delete failed: %1")
                            .arg(listResult.errorMessage()));
        }

        const QList<Branch> branches = listResult.value();
        for (const Branch& branch : branches) {
            if (branch.name() == newBranchName) {
                return fail(errorMessage,
                            QStringLiteral("deleted branch '%1' still in branch list")
                                .arg(newBranchName));
            }
        }
    }

    return true;
}

bool BranchServiceTest::checkoutBranch(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    GitService gitService;
    BranchService service(&gitService);

    const QString repoPath = tempDir.path();
    const QString newBranchName = QStringLiteral("checkout-test-branch");

    // 创建分支
    {
        const Result<void> result = service.createBranch(repoPath, newBranchName);
        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("createBranch before checkout failed: %1")
                            .arg(result.errorMessage()));
        }
    }

    // 切换到新分支
    {
        const Result<void> result = service.checkoutBranch(repoPath, newBranchName);

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("checkoutBranch failed: %1").arg(result.errorMessage()));
        }
    }

    // 验证当前分支已切换
    {
        const Result<QString> curResult = service.currentBranch(repoPath);

        if (curResult.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("currentBranch after checkout failed: %1")
                            .arg(curResult.errorMessage()));
        }

        if (curResult.value() != newBranchName) {
            return fail(errorMessage,
                        QStringLiteral("currentBranch should be '%1' after checkout, got '%2'")
                            .arg(newBranchName, curResult.value()));
        }
    }

    return true;
}

bool BranchServiceTest::renameBranch(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    GitService gitService;
    BranchService service(&gitService);

    const QString repoPath = tempDir.path();
    const QString originalName = QStringLiteral("rename-source");
    const QString newName = QStringLiteral("rename-target");

    // 创建分支
    {
        const Result<void> result = service.createBranch(repoPath, originalName);
        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("createBranch before rename failed: %1")
                            .arg(result.errorMessage()));
        }
    }

    // 重命名分支
    {
        const Result<void> result = service.renameBranch(repoPath, originalName, newName);

        if (result.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("renameBranch failed: %1").arg(result.errorMessage()));
        }
    }

    // 验证旧名称不在列表中，新名称在列表中
    {
        const Result<QList<Branch>> listResult = service.listBranches(repoPath);

        if (listResult.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("listBranches after rename failed: %1")
                            .arg(listResult.errorMessage()));
        }

        const QList<Branch> branches = listResult.value();

        for (const Branch& branch : branches) {
            if (branch.name() == originalName) {
                return fail(errorMessage,
                            QStringLiteral("old branch name '%1' should not appear after rename")
                                .arg(originalName));
            }
        }

        bool foundNew = false;
        for (const Branch& branch : branches) {
            if (branch.name() == newName) {
                foundNew = true;
                break;
            }
        }

        if (!foundNew) {
            return fail(errorMessage,
                        QStringLiteral("new branch name '%1' not found after rename").arg(newName));
        }
    }

    return true;
}

// ============================================================================
// fail 工具方法
// ============================================================================

bool BranchServiceTest::fail(QString* errorMessage, const QString& message) const
{
    if (errorMessage) {
        *errorMessage = message;
    }
    return false;
}
