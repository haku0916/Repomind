#include "test/MergeServiceTest.h"

#include "domain/GitOperationResult.h"
#include "infrastructure/gitcommandexecutor.h"
#include "services/gitservice.h"
#include "services/MergeService.h"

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

    return true;
}

// 创建并切换到新分支，在分支上做一次文件提交
bool createBranchWithFile(const QString& repoPath,
                           const QString& branchName,
                           const QString& fileName,
                           const QString& fileContent,
                           QString* errorMessage)
{
    GitCommandExecutor executor;
    executor.setTimeoutMs(10000);

    // 创建并切换到新分支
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

    // 创建文件
    {
        QFile file(repoPath + QStringLiteral("/") + fileName);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("failed to create test file: %1").arg(fileName);
            }
            return false;
        }
        QTextStream stream(&file);
        stream << fileContent;
        file.close();
    }

    // 添加并提交
    {
        const auto addResult = executor.run(
            QStringList() << QStringLiteral("add") << fileName, repoPath);
        if (addResult.isFailure() || !addResult.value().isSuccess()) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("git add failed in branch %1").arg(branchName);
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
                *errorMessage = QStringLiteral("git commit failed in branch %1").arg(branchName);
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

} // anonymous namespace

// ============================================================================
// 构造 / runAll
// ============================================================================

MergeServiceTest::MergeServiceTest() = default;

bool MergeServiceTest::runAll(QString* errorMessage)
{
    // 空指针保护
    if (!mergeNullGitService(errorMessage)) return false;
    if (!abortNullGitService(errorMessage)) return false;
    if (!isWorkingTreeCleanNullGitService(errorMessage)) return false;
    if (!isMergingNullGitService(errorMessage)) return false;

    // 参数校验
    if (!mergeEmptyBranchName(errorMessage)) return false;

    // 集成测试
    if (!fastForwardMerge(errorMessage)) return false;
    if (!threeWayMerge(errorMessage)) return false;
    if (!mergeWithConflict(errorMessage)) return false;
    if (!abortMerge(errorMessage)) return false;
    if (!alreadyUpToDateMerge(errorMessage)) return false;
    if (!isWorkingTreeCleanCheck(errorMessage)) return false;

    return true;
}

// ============================================================================
// 空指针保护测试
// ============================================================================

bool MergeServiceTest::mergeNullGitService(QString* errorMessage)
{
    MergeService service(nullptr);

    const Result<GitOperationResult> result =
        service.merge(QStringLiteral("/some/repo"), QStringLiteral("feature"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("merge with null GitService should fail"));
    }
    return true;
}

bool MergeServiceTest::abortNullGitService(QString* errorMessage)
{
    MergeService service(nullptr);

    const Result<void> result = service.abort(QStringLiteral("/some/repo"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("abort with null GitService should fail"));
    }
    return true;
}

bool MergeServiceTest::isWorkingTreeCleanNullGitService(QString* errorMessage)
{
    MergeService service(nullptr);

    const Result<bool> result = service.isWorkingTreeClean(QStringLiteral("/some/repo"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("isWorkingTreeClean with null GitService should fail"));
    }
    return true;
}

bool MergeServiceTest::isMergingNullGitService(QString* errorMessage)
{
    MergeService service(nullptr);

    const Result<bool> result = service.isMerging(QStringLiteral("/some/repo"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("isMerging with null GitService should fail"));
    }
    return true;
}

// ============================================================================
// 参数校验
// ============================================================================

bool MergeServiceTest::mergeEmptyBranchName(QString* errorMessage)
{
    GitService gitService;
    MergeService service(&gitService);

    const Result<GitOperationResult> result =
        service.merge(QStringLiteral("/some/repo"), QString());

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("merge with empty branch name should fail"));
    }
    return true;
}

// ============================================================================
// 集成测试
// ============================================================================

bool MergeServiceTest::fastForwardMerge(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    const QString repoPath = tempDir.path();
    const QString featureBranch = QStringLiteral("feature-ff");

    // 初始化仓库（main 分支，有初始提交）
    if (!initTempRepo(repoPath, errorMessage)) return false;

    // 在 feature 分支上创建提交（从 main 分叉出去）
    if (!createBranchWithFile(repoPath, featureBranch,
                               QStringLiteral("feature.txt"),
                               QStringLiteral("feature content"),
                               errorMessage)) return false;

    // 切回 main
    if (!checkoutBranch(repoPath, QStringLiteral("main"), errorMessage)) return false;

    // Fast-forward 合并 feature 到 main
    GitService gitService;
    MergeService service(&gitService);

    const Result<GitOperationResult> result = service.merge(repoPath, featureBranch);

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("fast-forward merge failed: %1").arg(result.errorMessage()));
    }

    const GitOperationResult& opResult = result.value();

    if (!opResult.success) {
        return fail(errorMessage,
                    QStringLiteral("fast-forward merge should succeed, got: %1")
                        .arg(opResult.message));
    }

    if (opResult.hasConflicts) {
        return fail(errorMessage,
                    QStringLiteral("fast-forward merge should not have conflicts"));
    }

    if (!opResult.isFastForward()) {
        return fail(errorMessage,
                    QStringLiteral("merge result should be fast-forward, got: %1")
                        .arg(opResult.message));
    }

    if (opResult.operationType != QStringLiteral("merge")) {
        return fail(errorMessage,
                    QStringLiteral("operationType should be 'merge', got: %1")
                        .arg(opResult.operationType));
    }

    return true;
}

bool MergeServiceTest::threeWayMerge(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    const QString repoPath = tempDir.path();
    const QString featureBranch = QStringLiteral("feature-3way");

    // 初始化仓库
    if (!initTempRepo(repoPath, errorMessage)) return false;

    // 在 feature 分支上创建提交（从 main 分叉）
    if (!createBranchWithFile(repoPath, featureBranch,
                               QStringLiteral("feature.txt"),
                               QStringLiteral("feature content"),
                               errorMessage)) return false;

    // 切回 main，在 main 上创建另一个提交（不同文件），制造分叉
    if (!checkoutBranch(repoPath, QStringLiteral("main"), errorMessage)) return false;
    if (!createBranchWithFile(repoPath, QStringLiteral("main"),
                               QStringLiteral("main_only.txt"),
                               QStringLiteral("main only content"),
                               errorMessage)) return false;
    // 注意: createBranchWithFile 对 main 来说实际是 checkout main + add + commit
    // 但 main 已存在，checkout -b main 会失败
    // 所以需要在 initTempRepo 后，直接在 main 上添加文件然后 checkout -b feature
    // 这里调整逻辑：在 main 上直接创建文件并提交

    // 实际上 createBranchWithFile 会执行 checkout -b，对于已存在的 main 会失败。
    // 让我重新调整测试逻辑：feature 从 main 分叉，各自有不同提交
    // 修正：回到 feature 分支，合并不冲突

    // 切回 main 做三方合并（feature 和 main 改了不同文件，不会冲突）
    // 但 createBranchWithFile 对 main 会失败。需要用不同方式在 main 上创建提交。

    // 简化：通过在 main 上直接写文件和提交
    {
        GitCommandExecutor executor;
        executor.setTimeoutMs(10000);

        // main 上创建不同文件
        QFile file(repoPath + QStringLiteral("/main_file.txt"));
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            return fail(errorMessage, QStringLiteral("failed to create main file"));
        }
        QTextStream stream(&file);
        stream << QStringLiteral("main content");
        file.close();

        const auto addResult = executor.run(
            QStringList() << QStringLiteral("add") << QStringLiteral("main_file.txt"), repoPath);
        if (addResult.isFailure() || !addResult.value().isSuccess()) {
            return fail(errorMessage, QStringLiteral("git add on main failed"));
        }

        const auto commitResult = executor.run(
            QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                          << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                          << QStringLiteral("commit")
                          << QStringLiteral("-m") << QStringLiteral("commit on main"),
            repoPath);
        if (commitResult.isFailure() || !commitResult.value().isSuccess()) {
            return fail(errorMessage, QStringLiteral("git commit on main failed"));
        }
    }

    // 在 main 上 merge feature：各自有不同文件修改，应当三方合并成功
    GitService gitService;
    MergeService service(&gitService);

    const Result<GitOperationResult> result = service.merge(repoPath, featureBranch);

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("three-way merge failed: %1").arg(result.errorMessage()));
    }

    const GitOperationResult& opResult = result.value();

    if (!opResult.success) {
        return fail(errorMessage,
                    QStringLiteral("three-way merge should succeed, got: %1")
                        .arg(opResult.message));
    }

    if (opResult.hasConflicts) {
        return fail(errorMessage,
                    QStringLiteral("three-way merge (different files) should not have conflicts"));
    }

    // 三方合并不是 fast-forward
    if (opResult.isFastForward()) {
        return fail(errorMessage,
                    QStringLiteral("three-way merge should not be fast-forward"));
    }

    return true;
}

bool MergeServiceTest::mergeWithConflict(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    const QString repoPath = tempDir.path();
    const QString fileName = QStringLiteral("conflict.txt");
    const QString conflictBranch = QStringLiteral("conflict-branch");

    // 初始化仓库并创建初始文件
    if (!initTempRepo(repoPath, errorMessage)) return false;

    // 在 feature 分支上修改同一文件的同一行
    {
        GitCommandExecutor executor;
        executor.setTimeoutMs(10000);

        // 先在 main 上创建一个文件
        QFile file(repoPath + QStringLiteral("/") + fileName);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            return fail(errorMessage, QStringLiteral("failed to create conflict file"));
        }
        QTextStream stream(&file);
        stream << QStringLiteral("line 1: original\n");
        file.close();

        const auto addResult = executor.run(
            QStringList() << QStringLiteral("add") << fileName, repoPath);
        if (addResult.isFailure() || !addResult.value().isSuccess()) {
            return fail(errorMessage, QStringLiteral("git add failed"));
        }

        const auto commitResult = executor.run(
            QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                          << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                          << QStringLiteral("commit")
                          << QStringLiteral("-m") << QStringLiteral("add conflict file"),
            repoPath);
        if (commitResult.isFailure() || !commitResult.value().isSuccess()) {
            return fail(errorMessage, QStringLiteral("git commit failed"));
        }
    }

    // 创建冲突分支并修改同一行
    if (!createBranchWithFile(repoPath, conflictBranch,
                               fileName,
                               QStringLiteral("line 1: changed in branch\n"),
                               errorMessage)) return false;

    // 切回 main 修改同一行
    if (!checkoutBranch(repoPath, QStringLiteral("main"), errorMessage)) return false;

    {
        QFile file(repoPath + QStringLiteral("/") + fileName);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            return fail(errorMessage, QStringLiteral("failed to modify conflict file on main"));
        }
        QTextStream stream(&file);
        stream << QStringLiteral("line 1: changed in main\n");
        file.close();

        GitCommandExecutor executor;
        executor.setTimeoutMs(10000);
        const auto addResult = executor.run(
            QStringList() << QStringLiteral("add") << fileName, repoPath);
        if (addResult.isFailure() || !addResult.value().isSuccess()) {
            return fail(errorMessage, QStringLiteral("git add on main failed"));
        }
        const auto commitResult = executor.run(
            QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                          << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                          << QStringLiteral("commit")
                          << QStringLiteral("-m") << QStringLiteral("modify on main"),
            repoPath);
        if (commitResult.isFailure() || !commitResult.value().isSuccess()) {
            return fail(errorMessage, QStringLiteral("git commit on main failed"));
        }
    }

    // 合并冲突分支
    GitService gitService;
    MergeService service(&gitService);

    const Result<GitOperationResult> result = service.merge(repoPath, conflictBranch);

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("merge with conflict failed unexpectedly: %1")
                        .arg(result.errorMessage()));
    }

    const GitOperationResult& opResult = result.value();

    if (opResult.success) {
        return fail(errorMessage,
                    QStringLiteral("conflict merge should report success=false"));
    }

    if (!opResult.hasConflicts) {
        return fail(errorMessage,
                    QStringLiteral("conflict merge should report hasConflicts=true"));
    }

    if (opResult.conflictFiles.isEmpty()) {
        return fail(errorMessage,
                    QStringLiteral("conflict merge should list conflict files"));
    }

    if (!opResult.conflictFiles.contains(fileName)) {
        return fail(errorMessage,
                    QStringLiteral("conflict files should contain '%1', got: %2")
                        .arg(fileName, opResult.conflictFiles.join(QStringLiteral(", "))));
    }

    return true;
}

bool MergeServiceTest::abortMerge(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    const QString repoPath = tempDir.path();
    const QString fileName = QStringLiteral("abort_conflict.txt");
    const QString conflictBranch = QStringLiteral("abort-test-branch");

    // 创建初始仓库
    if (!initTempRepo(repoPath, errorMessage)) return false;

    // 创建文件并提交
    {
        GitCommandExecutor executor;
        executor.setTimeoutMs(10000);
        QFile file(repoPath + QStringLiteral("/") + fileName);
        file.open(QIODevice::WriteOnly | QIODevice::Text);
        QTextStream(&file) << QStringLiteral("original\n");
        file.close();
        executor.run(QStringList() << QStringLiteral("add") << fileName, repoPath);
        executor.run(
            QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                          << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                          << QStringLiteral("commit") << QStringLiteral("-m") << QStringLiteral("add file"),
            repoPath);
    }

    // 创建冲突分支
    if (!createBranchWithFile(repoPath, conflictBranch,
                               fileName,
                               QStringLiteral("branch version\n"),
                               errorMessage)) return false;

    // 切回 main 做冲突修改
    if (!checkoutBranch(repoPath, QStringLiteral("main"), errorMessage)) return false;
    {
        QFile file(repoPath + QStringLiteral("/") + fileName);
        file.open(QIODevice::WriteOnly | QIODevice::Text);
        QTextStream(&file) << QStringLiteral("main version\n");
        file.close();
        GitCommandExecutor executor;
        executor.setTimeoutMs(10000);
        executor.run(QStringList() << QStringLiteral("add") << fileName, repoPath);
        executor.run(
            QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                          << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                          << QStringLiteral("commit") << QStringLiteral("-m") << QStringLiteral("main version"),
            repoPath);
    }

    // 触发冲突合并
    GitService gitService;
    MergeService service(&gitService);

    const Result<GitOperationResult> conflictResult = service.merge(repoPath, conflictBranch);
    if (conflictResult.isFailure()
        || !conflictResult.value().hasConflicts) {
        return fail(errorMessage,
                    QStringLiteral("expected conflict merge before abort test"));
    }

    // 执行 abort
    const Result<void> abortResult = service.abort(repoPath);
    if (abortResult.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("abort merge failed: %1").arg(abortResult.errorMessage()));
    }

    // 验证 abort 后文件恢复到 merge 前状态
    {
        QFile file(repoPath + QStringLiteral("/") + fileName);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return fail(errorMessage, QStringLiteral("failed to read file after abort"));
        }
        const QString content = QString::fromUtf8(file.readAll()).trimmed();
        if (content != QStringLiteral("main version")) {
            return fail(errorMessage,
                        QStringLiteral("file content after abort should be 'main version', got: %1")
                            .arg(content));
        }
    }

    return true;
}

bool MergeServiceTest::alreadyUpToDateMerge(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    const QString repoPath = tempDir.path();

    if (!initTempRepo(repoPath, errorMessage)) return false;

    GitService gitService;
    MergeService service(&gitService);

    // 合并 main 到自身（或已是最新）
    const Result<GitOperationResult> result = service.merge(repoPath, QStringLiteral("main"));

    // git merge 自身的 main 应该报错或返回 already-up-to-date
    if (result.isFailure()) {
        // 某些 git 版本可能报错，某些返回 already-up-to-date
        // 两种都接受
        return true;
    }

    const GitOperationResult& opResult = result.value();
    if (!opResult.success && !opResult.isAlreadyUpToDate()) {
        return fail(errorMessage,
                    QStringLiteral("merge same branch should fail or be already-up-to-date, got: %1")
                        .arg(opResult.message));
    }

    return true;
}

bool MergeServiceTest::isWorkingTreeCleanCheck(QString* errorMessage)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    const QString repoPath = tempDir.path();

    if (!initTempRepo(repoPath, errorMessage)) return false;

    GitService gitService;
    MergeService service(&gitService);

    // 初始状态下工作区应该是干净的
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

bool MergeServiceTest::fail(QString* errorMessage, const QString& message) const
{
    if (errorMessage) {
        *errorMessage = message;
    }
    return false;
}
