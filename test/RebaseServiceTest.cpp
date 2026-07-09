#include "test/RebaseServiceTest.h"

#include "domain/GitOperationResult.h"
#include "infrastructure/gitcommandexecutor.h"
#include "services/gitservice.h"
#include "services/RebaseService.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTextStream>

namespace {

// 创建临时仓库并做一次初始提交
bool initTempRepo(const QString& path, QString* errorMessage)
{
    GitCommandExecutor executor;
    executor.setTimeoutMs(10000);

    const auto initResult = executor.run(QStringList() << QStringLiteral("init"), path);
    if (initResult.isFailure() || !initResult.value().isSuccess()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("git init failed in temp repo");
        }
        return false;
    }

    // 创建初始文件（使 main 有内容，后续 rebase 测试可在此基础上分叉）
    {
        QFile file(path + QStringLiteral("/initial.txt"));
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream(&file) << QStringLiteral("initial content\n");
            file.close();
        }
        const auto addResult = executor.run(
            QStringList() << QStringLiteral("add") << QStringLiteral("initial.txt"), path);
        if (addResult.isFailure() || !addResult.value().isSuccess()) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("git add failed in temp repo init");
            }
            return false;
        }
    }

    const auto commitResult = executor.run(
        QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                      << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                      << QStringLiteral("commit")
                      << QStringLiteral("-m") << QStringLiteral("initial commit"),
        path);
    if (commitResult.isFailure() || !commitResult.value().isSuccess()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("git commit failed in temp repo");
        }
        return false;
    }

    return true;
}

// 创建并切换到新分支，在新分支上做一次提交
bool createBranchWithCommit(const QString& repoPath,
                             const QString& branchName,
                             QString* errorMessage)
{
    GitCommandExecutor executor;
    executor.setTimeoutMs(10000);

    // checkout -b new_branch
    {
        const auto result = executor.run(
            QStringList() << QStringLiteral("checkout") << QStringLiteral("-b") << branchName,
            repoPath);
        if (result.isFailure() || !result.value().isSuccess()) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("checkout -b %1 failed: %2")
                    .arg(branchName, result.isFailure() ? result.errorMessage() : result.value().message());
            }
            return false;
        }
    }

    // 在新分支上创建文件并提交
    const QString fileName = branchName + QStringLiteral("_file.txt");
    {
        QFile file(repoPath + QStringLiteral("/") + fileName);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("failed to create file on branch %1").arg(branchName);
            }
            return false;
        }
        QTextStream(&file) << QStringLiteral("content on %1\n").arg(branchName);
        file.close();
    }

    {
        const auto addResult = executor.run(
            QStringList() << QStringLiteral("add") << fileName, repoPath);
        if (addResult.isFailure() || !addResult.value().isSuccess()) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("git add failed on branch %1").arg(branchName);
            }
            return false;
        }
    }

    {
        const auto commitResult = executor.run(
            QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                          << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                          << QStringLiteral("commit")
                          << QStringLiteral("-m") << QStringLiteral("commit on %1").arg(branchName),
            repoPath);
        if (commitResult.isFailure() || !commitResult.value().isSuccess()) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("git commit failed on branch %1").arg(branchName);
            }
            return false;
        }
    }

    return true;
}

// 切回指定分支
bool checkoutBranch(const QString& repoPath, const QString& branchName, QString* errorMessage)
{
    GitCommandExecutor executor;
    executor.setTimeoutMs(10000);

    const auto result = executor.run(
        QStringList() << QStringLiteral("checkout") << branchName, repoPath);
    if (result.isFailure() || !result.value().isSuccess()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("checkout %1 failed: %2")
                .arg(branchName, result.isFailure() ? result.errorMessage() : result.value().message());
        }
        return false;
    }
    return true;
}

// 在主分支(main)上创建提交（使两个分支产生分叉，用于 rebase 测试）
bool commitOnMain(const QString& repoPath, const QString& fileName, QString* errorMessage)
{
    GitCommandExecutor executor;
    executor.setTimeoutMs(10000);

    QFile file(repoPath + QStringLiteral("/") + fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("failed to create file on main: %1").arg(fileName);
        }
        return false;
    }
    QTextStream(&file) << QStringLiteral("main content for %1\n").arg(fileName);
    file.close();

    const auto addResult = executor.run(
        QStringList() << QStringLiteral("add") << fileName, repoPath);
    if (addResult.isFailure() || !addResult.value().isSuccess()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("git add failed on main");
        }
        return false;
    }

    const auto commitResult = executor.run(
        QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                      << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                      << QStringLiteral("commit")
                      << QStringLiteral("-m") << QStringLiteral("main commit: %1").arg(fileName),
        repoPath);
    if (commitResult.isFailure() || !commitResult.value().isSuccess()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("git commit failed on main");
        }
        return false;
    }

    return true;
}

} // anonymous namespace

// ============================================================================
// 构造 / runAll
// ============================================================================

RebaseServiceTest::RebaseServiceTest() = default;

bool RebaseServiceTest::runAll(QString* errorMessage)
{
    // 空指针保护
    if (!rebaseNullGitService(errorMessage)) return false;
    if (!continueRebaseNullGitService(errorMessage)) return false;
    if (!abortRebaseNullGitService(errorMessage)) return false;
    if (!isWorkingTreeCleanNullGitService(errorMessage)) return false;
    if (!isRebasingNullGitService(errorMessage)) return false;

    // 参数校验
    if (!rebaseEmptyBranchName(errorMessage)) return false;

    // 集成测试
    if (!noConflictRebase(errorMessage)) return false;
    if (!rebaseWithConflict(errorMessage)) return false;
    if (!abortRebase(errorMessage)) return false;
    if (!workingTreeCleanCheck(errorMessage)) return false;

    return true;
}

// ============================================================================
// 空指针保护测试
// ============================================================================

bool RebaseServiceTest::rebaseNullGitService(QString* errorMessage)
{
    RebaseService service(nullptr);

    const Result<GitOperationResult> result =
        service.rebase(QStringLiteral("/some/repo"), QStringLiteral("main"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("rebase with null GitService should fail"));
    }
    return true;
}

bool RebaseServiceTest::continueRebaseNullGitService(QString* errorMessage)
{
    RebaseService service(nullptr);

    const Result<void> result = service.continueRebase(QStringLiteral("/some/repo"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("continueRebase with null GitService should fail"));
    }
    return true;
}

bool RebaseServiceTest::abortRebaseNullGitService(QString* errorMessage)
{
    RebaseService service(nullptr);

    const Result<void> result = service.abortRebase(QStringLiteral("/some/repo"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("abortRebase with null GitService should fail"));
    }
    return true;
}

bool RebaseServiceTest::isWorkingTreeCleanNullGitService(QString* errorMessage)
{
    RebaseService service(nullptr);

    const Result<bool> result = service.isWorkingTreeClean(QStringLiteral("/some/repo"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("isWorkingTreeClean with null GitService should fail"));
    }
    return true;
}

bool RebaseServiceTest::isRebasingNullGitService(QString* errorMessage)
{
    RebaseService service(nullptr);

    const Result<bool> result = service.isRebasing(QStringLiteral("/some/repo"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("isRebasing with null GitService should fail"));
    }
    return true;
}

// ============================================================================
// 参数校验
// ============================================================================

bool RebaseServiceTest::rebaseEmptyBranchName(QString* errorMessage)
{
    GitService gitService;
    RebaseService service(&gitService);

    const Result<GitOperationResult> result =
        service.rebase(QStringLiteral("/some/repo"), QString());

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("rebase with empty branch name should fail"));
    }
    return true;
}

// ============================================================================
// 集成测试
// ============================================================================

bool RebaseServiceTest::noConflictRebase(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    const QString repoPath = tempDir.path();
    const QString featureBranch = QStringLiteral("feature-rebase");

    // 初始化仓库
    if (!initTempRepo(repoPath, errorMessage)) return false;

    // 在 main 上创建更多提交（使 main 前进）
    if (!commitOnMain(repoPath, QStringLiteral("main_advance.txt"), errorMessage)) return false;

    // 从 main 之前的状态创建 feature 分支
    // 先在 feature 上创建 (checkout -b 从当前 HEAD)
    // 注意：feature 从 main 分叉，但 main 已经有新提交
    // 使用 git checkout -b feature HEAD~1 从 main 的前一个提交创建
    {
        GitCommandExecutor executor;
        executor.setTimeoutMs(10000);

        const auto result = executor.run(
            QStringList() << QStringLiteral("checkout") << QStringLiteral("-b")
                          << featureBranch << QStringLiteral("HEAD~1"),
            repoPath);
        if (result.isFailure() || !result.value().isSuccess()) {
            return fail(errorMessage,
                        QStringLiteral("checkout -b feature from HEAD~1 failed"));
        }
    }

    // 在 feature 分支上创建提交
    if (!createBranchWithCommit(repoPath, featureBranch, errorMessage)) return false;
    // createBranchWithCommit 会尝试 checkout -b，但分支已存在会失败
    // 需要改用直接在当前分支上创建文件并提交的模式

    // 调整：直接在 feature 分支上创建文件并提交
    {
        GitCommandExecutor executor;
        executor.setTimeoutMs(10000);

        QFile file(repoPath + QStringLiteral("/feature_file.txt"));
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            return fail(errorMessage, QStringLiteral("failed to create feature file"));
        }
        QTextStream(&file) << QStringLiteral("feature content\n");
        file.close();

        const auto addResult = executor.run(
            QStringList() << QStringLiteral("add") << QStringLiteral("feature_file.txt"), repoPath);
        if (addResult.isFailure() || !addResult.value().isSuccess()) {
            return fail(errorMessage, QStringLiteral("git add on feature failed"));
        }

        const auto commitResult = executor.run(
            QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                          << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                          << QStringLiteral("commit")
                          << QStringLiteral("-m") << QStringLiteral("feature commit"),
            repoPath);
        if (commitResult.isFailure() || !commitResult.value().isSuccess()) {
            return fail(errorMessage, QStringLiteral("git commit on feature failed"));
        }
    }

    // feature 在 main (HEAD~1) 上分叉，各自有独立提交，不应有冲突
    // Rebase feature onto main
    GitService gitService;
    RebaseService service(&gitService);

    const Result<GitOperationResult> result = service.rebase(repoPath, QStringLiteral("main"));

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("no-conflict rebase failed: %1").arg(result.errorMessage()));
    }

    const GitOperationResult& opResult = result.value();

    if (!opResult.success) {
        return fail(errorMessage,
                    QStringLiteral("no-conflict rebase should succeed, got: %1")
                        .arg(opResult.message));
    }

    if (opResult.hasConflicts) {
        return fail(errorMessage,
                    QStringLiteral("no-conflict rebase should not have conflicts"));
    }

    if (opResult.operationType != QStringLiteral("rebase")) {
        return fail(errorMessage,
                    QStringLiteral("operationType should be 'rebase', got: %1")
                        .arg(opResult.operationType));
    }

    return true;
}

bool RebaseServiceTest::rebaseWithConflict(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    const QString repoPath = tempDir.path();
    const QString conflictFile = QStringLiteral("conflict_file.txt");
    const QString featureBranch = QStringLiteral("feature-conflict");

    // 初始化仓库
    if (!initTempRepo(repoPath, errorMessage)) return false;

    // 在 main 上创建冲突文件
    {
        GitCommandExecutor executor;
        executor.setTimeoutMs(10000);

        QFile file(repoPath + QStringLiteral("/") + conflictFile);
        file.open(QIODevice::WriteOnly | QIODevice::Text);
        QTextStream(&file) << QStringLiteral("original line\nline 2\nline 3\n");
        file.close();

        const auto addResult = executor.run(
            QStringList() << QStringLiteral("add") << conflictFile, repoPath);
        if (addResult.isFailure() || !addResult.value().isSuccess()) {
            return fail(errorMessage, QStringLiteral("git add conflict file failed"));
        }

        const auto commitResult = executor.run(
            QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                          << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                          << QStringLiteral("commit")
                          << QStringLiteral("-m") << QStringLiteral("add conflict file"),
            repoPath);
        if (commitResult.isFailure() || !commitResult.value().isSuccess()) {
            return fail(errorMessage, QStringLiteral("git commit conflict file failed"));
        }
    }

    // 从 main 创建 feature 分支
    {
        GitCommandExecutor executor;
        executor.setTimeoutMs(10000);
        const auto result = executor.run(
            QStringList() << QStringLiteral("checkout") << QStringLiteral("-b") << featureBranch,
            repoPath);
        if (result.isFailure() || !result.value().isSuccess()) {
            return fail(errorMessage, QStringLiteral("checkout -b feature failed"));
        }
    }

    // 在 feature 上修改冲突文件的第1行
    {
        QFile file(repoPath + QStringLiteral("/") + conflictFile);
        file.open(QIODevice::WriteOnly | QIODevice::Text);
        QTextStream(&file) << QStringLiteral("feature version\nline 2\nline 3\n");
        file.close();

        GitCommandExecutor executor;
        executor.setTimeoutMs(10000);
        executor.run(QStringList() << QStringLiteral("add") << conflictFile, repoPath);
        const auto commitResult = executor.run(
            QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                          << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                          << QStringLiteral("commit")
                          << QStringLiteral("-m") << QStringLiteral("feature modifies line 1"),
            repoPath);
        if (commitResult.isFailure() || !commitResult.value().isSuccess()) {
            return fail(errorMessage, QStringLiteral("git commit on feature failed"));
        }
    }

    // 切回 main，修改同一文件的同一行
    if (!checkoutBranch(repoPath, QStringLiteral("main"), errorMessage)) return false;

    {
        QFile file(repoPath + QStringLiteral("/") + conflictFile);
        file.open(QIODevice::WriteOnly | QIODevice::Text);
        QTextStream(&file) << QStringLiteral("main version\nline 2\nline 3\n");
        file.close();

        GitCommandExecutor executor;
        executor.setTimeoutMs(10000);
        executor.run(QStringList() << QStringLiteral("add") << conflictFile, repoPath);
        const auto commitResult = executor.run(
            QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                          << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                          << QStringLiteral("commit")
                          << QStringLiteral("-m") << QStringLiteral("main modifies line 1"),
            repoPath);
        if (commitResult.isFailure() || !commitResult.value().isSuccess()) {
            return fail(errorMessage, QStringLiteral("git commit on main failed"));
        }
    }

    // 切回 feature 执行 rebase
    if (!checkoutBranch(repoPath, featureBranch, errorMessage)) return false;

    GitService gitService;
    RebaseService service(&gitService);

    const Result<GitOperationResult> result = service.rebase(repoPath, QStringLiteral("main"));

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("rebase with conflict failed unexpectedly: %1")
                        .arg(result.errorMessage()));
    }

    const GitOperationResult& opResult = result.value();

    if (opResult.success) {
        return fail(errorMessage,
                    QStringLiteral("conflict rebase should report success=false"));
    }

    if (!opResult.hasConflicts) {
        return fail(errorMessage,
                    QStringLiteral("conflict rebase should report hasConflicts=true"));
    }

    if (opResult.conflictFiles.isEmpty()) {
        return fail(errorMessage,
                    QStringLiteral("conflict rebase should list conflict files"));
    }

    return true;
}

bool RebaseServiceTest::abortRebase(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    const QString repoPath = tempDir.path();
    const QString conflictFile = QStringLiteral("abort_conflict.txt");
    const QString featureBranch = QStringLiteral("feature-abort-test");

    // 初始化仓库
    if (!initTempRepo(repoPath, errorMessage)) return false;

    // 创建文件
    {
        GitCommandExecutor executor;
        executor.setTimeoutMs(10000);
        QFile file(repoPath + QStringLiteral("/") + conflictFile);
        file.open(QIODevice::WriteOnly | QIODevice::Text);
        QTextStream(&file) << QStringLiteral("original\n");
        file.close();
        executor.run(QStringList() << QStringLiteral("add") << conflictFile, repoPath);
        executor.run(
            QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                          << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                          << QStringLiteral("commit") << QStringLiteral("-m") << QStringLiteral("add file"),
            repoPath);
    }

    // 创建 feature 分支并修改
    {
        GitCommandExecutor executor;
        executor.setTimeoutMs(10000);
        executor.run(
            QStringList() << QStringLiteral("checkout") << QStringLiteral("-b") << featureBranch, repoPath);

        QFile file(repoPath + QStringLiteral("/") + conflictFile);
        file.open(QIODevice::WriteOnly | QIODevice::Text);
        QTextStream(&file) << QStringLiteral("feature change\n");
        file.close();
        executor.run(QStringList() << QStringLiteral("add") << conflictFile, repoPath);
        executor.run(
            QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                          << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                          << QStringLiteral("commit") << QStringLiteral("-m") << QStringLiteral("feature change"),
            repoPath);
    }

    // 切回 main 做冲突修改
    if (!checkoutBranch(repoPath, QStringLiteral("main"), errorMessage)) return false;
    {
        QFile file(repoPath + QStringLiteral("/") + conflictFile);
        file.open(QIODevice::WriteOnly | QIODevice::Text);
        QTextStream(&file) << QStringLiteral("main change\n");
        file.close();
        GitCommandExecutor executor;
        executor.setTimeoutMs(10000);
        executor.run(QStringList() << QStringLiteral("add") << conflictFile, repoPath);
        executor.run(
            QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                          << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                          << QStringLiteral("commit") << QStringLiteral("-m") << QStringLiteral("main change"),
            repoPath);
    }

    // 切回 feature 执行 rebase（有冲突）
    if (!checkoutBranch(repoPath, featureBranch, errorMessage)) return false;

    GitService gitService;
    RebaseService service(&gitService);

    const Result<GitOperationResult> conflictResult = service.rebase(repoPath, QStringLiteral("main"));
    if (conflictResult.isFailure()
        || !conflictResult.value().hasConflicts) {
        return fail(errorMessage,
                    QStringLiteral("expected conflict rebase before abort test"));
    }

    // 执行 abort
    const Result<void> abortResult = service.abortRebase(repoPath);
    if (abortResult.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("abort rebase failed: %1").arg(abortResult.errorMessage()));
    }

    // 验证当前分支仍是 feature（abort 后回到 rebase 前的状态）
    {
        const Result<QString> branchResult = gitService.currentBranch(repoPath);
        if (branchResult.isFailure()) {
            return fail(errorMessage,
                        QStringLiteral("currentBranch after abort failed"));
        }
        if (branchResult.value() != featureBranch) {
            return fail(errorMessage,
                        QStringLiteral("after abort should still be on '%1', got '%2'")
                            .arg(featureBranch, branchResult.value()));
        }
    }

    return true;
}

bool RebaseServiceTest::workingTreeCleanCheck(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    const QString repoPath = tempDir.path();

    if (!initTempRepo(repoPath, errorMessage)) return false;

    GitService gitService;
    RebaseService service(&gitService);

    const Result<bool> cleanResult = service.isWorkingTreeClean(repoPath);

    if (cleanResult.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("isWorkingTreeClean failed: %1")
                        .arg(cleanResult.errorMessage()));
    }

    if (!cleanResult.value()) {
        return fail(errorMessage,
                    QStringLiteral("isWorkingTreeClean should return true for fresh repo"));
    }

    return true;
}

// ============================================================================
// fail 工具方法
// ============================================================================

bool RebaseServiceTest::fail(QString* errorMessage, const QString& message) const
{
    if (errorMessage) {
        *errorMessage = message;
    }
    return false;
}
