#include "MergeController.h"

#include "services/MergeService.h"
#include "services/GitTaskRunner.h"

MergeController::MergeController(MergeService* mergeService,
                                   GitTaskRunner* taskRunner,
                                   QObject* parent)
    : QObject(parent),
      mergeService_(mergeService),
      taskRunner_(taskRunner)
{
}

void MergeController::checkPreconditions(const QString& repoPath)
{
    if (!mergeService_) {
        emit preconditionsChecked(false,
            QStringLiteral("Merge service is not available."));
        return;
    }

    // 检查工作区是否干净
    const Result<bool> cleanResult = mergeService_->isWorkingTreeClean(repoPath);
    if (cleanResult.isFailure()) {
        emit preconditionsChecked(false,
            QStringLiteral("无法检查工作区状态: ") + cleanResult.errorMessage());
        return;
    }

    if (!cleanResult.value()) {
        emit preconditionsChecked(true,
            QStringLiteral("工作区有未提交的修改，建议先提交或暂存后再合并。"));
        return;
    }

    // 检查是否已在合并状态
    const Result<bool> mergingResult = mergeService_->isMerging(repoPath);
    if (mergingResult.isSuccess() && mergingResult.value()) {
        emit preconditionsChecked(false,
            QStringLiteral("仓库当前处于合并冲突状态，请先解决冲突或中止合并。"));
        return;
    }

    emit preconditionsChecked(true, QString());
}

void MergeController::performMerge(const QString& repoPath,
                                     const QString& branchName)
{
    if (!mergeService_) {
        emit mergeFailed(QStringLiteral("Merge service is not available."));
        emit errorOccurred(QStringLiteral("merge"), QStringLiteral("Merge service is not available."));
        return;
    }

    if (!taskRunner_) {
        // 无 taskRunner 时同步执行
        const Result<GitOperationResult> result = mergeService_->merge(repoPath, branchName);
        if (result.isFailure()) {
            emit mergeFailed(result.errorMessage());
            emit errorOccurred(QStringLiteral("merge"), result.errorMessage());
            return;
        }

        const GitOperationResult& opResult = result.value();
        if (opResult.hasConflicts) {
            emit mergeConflict(opResult);
        } else if (opResult.success) {
            emit mergeCompleted(opResult);
        } else {
            emit mergeFailed(opResult.message);
        }
        return;
    }

    // 异步执行
    const QString taskName = QStringLiteral("Merge ") + branchName;
    emit errorOccurred(QString(), QString()); // 不发，用 taskRunner 的信号

    // 通过 GitTaskRunner 异步执行合并
    // 注意：GitTaskRunner 是固定槽函数模式的，这里直接使用 mergeService 的同步方法
    // 但通过 QMetaObject::invokeMethod 放入后台执行
    // 作为简化方案，这里直接同步调用（GitTaskRunner 不支持泛型回调）
    // TODO: 后续可扩展 GitTaskRunner 支持泛型任务
    const Result<GitOperationResult> result = mergeService_->merge(repoPath, branchName);
    if (result.isFailure()) {
        emit mergeFailed(result.errorMessage());
        emit errorOccurred(QStringLiteral("merge"), result.errorMessage());
        return;
    }

    const GitOperationResult& opResult = result.value();
    if (opResult.hasConflicts) {
        emit mergeConflict(opResult);
    } else if (opResult.success) {
        emit mergeCompleted(opResult);
    } else {
        emit mergeFailed(opResult.message);
    }
}

void MergeController::abortMerge(const QString& repoPath)
{
    if (!mergeService_) {
        emit mergeFailed(QStringLiteral("Merge service is not available."));
        emit errorOccurred(QStringLiteral("abortMerge"), QStringLiteral("Merge service is not available."));
        return;
    }

    const Result<void> result = mergeService_->abort(repoPath);
    if (result.isFailure()) {
        emit mergeFailed(result.errorMessage());
        emit errorOccurred(QStringLiteral("abortMerge"), result.errorMessage());
        return;
    }

    GitOperationResult opResult;
    opResult.operationType = QStringLiteral("merge");
    opResult.success = true;
    opResult.message = QStringLiteral("合并已中止");
    emit mergeCompleted(opResult);
}
