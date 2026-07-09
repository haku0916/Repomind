#include "RebaseController.h"

#include "services/RebaseService.h"
#include "services/GitTaskRunner.h"

RebaseController::RebaseController(RebaseService* rebaseService,
                                     GitTaskRunner* taskRunner,
                                     QObject* parent)
    : QObject(parent),
      rebaseService_(rebaseService),
      taskRunner_(taskRunner)
{
}

void RebaseController::checkPreconditions(const QString& repoPath)
{
    if (!rebaseService_) {
        emit preconditionsChecked(false,
            QStringLiteral("Rebase service is not available."));
        return;
    }

    // 检查工作区是否干净
    const Result<bool> cleanResult = rebaseService_->isWorkingTreeClean(repoPath);
    if (cleanResult.isFailure()) {
        emit preconditionsChecked(false,
            QStringLiteral("无法检查工作区状态: ") + cleanResult.errorMessage());
        return;
    }

    if (!cleanResult.value()) {
        emit preconditionsChecked(true,
            QStringLiteral("工作区有未提交的修改，变基前建议先提交或暂存。"));
        return;
    }

    // 检查是否已在变基状态
    const Result<bool> rebasingResult = rebaseService_->isRebasing(repoPath);
    if (rebasingResult.isSuccess() && rebasingResult.value()) {
        emit preconditionsChecked(false,
            QStringLiteral("仓库当前处于变基冲突状态，请先解决冲突、继续或中止变基。"));
        return;
    }

    emit preconditionsChecked(true, QString());
}

void RebaseController::performRebase(const QString& repoPath,
                                       const QString& branchName)
{
    if (!rebaseService_) {
        emit rebaseFailed(QStringLiteral("Rebase service is not available."));
        emit errorOccurred(QStringLiteral("rebase"), QStringLiteral("Rebase service is not available."));
        return;
    }

    const Result<GitOperationResult> result = rebaseService_->rebase(repoPath, branchName);
    if (result.isFailure()) {
        emit rebaseFailed(result.errorMessage());
        emit errorOccurred(QStringLiteral("rebase"), result.errorMessage());
        return;
    }

    const GitOperationResult& opResult = result.value();
    if (opResult.hasConflicts) {
        emit rebaseConflict(opResult);
    } else if (opResult.success) {
        emit rebaseCompleted(opResult);
    } else {
        emit rebaseFailed(opResult.message);
    }
}

void RebaseController::continueRebase(const QString& repoPath)
{
    if (!rebaseService_) {
        emit rebaseFailed(QStringLiteral("Rebase service is not available."));
        emit errorOccurred(QStringLiteral("continueRebase"), QStringLiteral("Rebase service is not available."));
        return;
    }

    const Result<void> result = rebaseService_->continueRebase(repoPath);
    if (result.isFailure()) {
        emit rebaseFailed(result.errorMessage());
        emit errorOccurred(QStringLiteral("continueRebase"), result.errorMessage());
        return;
    }

    GitOperationResult opResult;
    opResult.operationType = QStringLiteral("rebase");
    opResult.success = true;
    opResult.message = QStringLiteral("变基已继续");
    emit rebaseCompleted(opResult);
}

void RebaseController::abortRebase(const QString& repoPath)
{
    if (!rebaseService_) {
        emit rebaseFailed(QStringLiteral("Rebase service is not available."));
        emit errorOccurred(QStringLiteral("abortRebase"), QStringLiteral("Rebase service is not available."));
        return;
    }

    const Result<void> result = rebaseService_->abortRebase(repoPath);
    if (result.isFailure()) {
        emit rebaseFailed(result.errorMessage());
        emit errorOccurred(QStringLiteral("abortRebase"), result.errorMessage());
        return;
    }

    GitOperationResult opResult;
    opResult.operationType = QStringLiteral("rebase");
    opResult.success = true;
    opResult.message = QStringLiteral("变基已中止");
    emit rebaseCompleted(opResult);
}
