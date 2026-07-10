#ifndef MERGECONTROLLER_H
#define MERGECONTROLLER_H

#include "domain/GitOperationResult.h"
#include "infrastructure/result.h"

#include <QObject>
#include <QString>

class GitTaskRunner;
class MergeService;

class MergeController : public QObject
{
    Q_OBJECT

public:
    explicit MergeController(MergeService* mergeService,
                              GitTaskRunner* taskRunner,
                              QObject* parent = nullptr);

    // 检查是否为干净的合并环境
    void checkPreconditions(const QString& repoPath);

signals:
    // 合并操作完成
    void mergeCompleted(const GitOperationResult& result);

    // 合并发生冲突
    void mergeConflict(const GitOperationResult& result);

    // 合并失败
    void mergeFailed(const QString& errorMessage);

    // 前置条件检查完成（干净 → 可以继续）
    void preconditionsChecked(bool canProceed, const QString& warning);

    // 操作出错
    void errorOccurred(const QString& operation, const QString& errorMessage);

    // 操作状态（用于上层设置 busy / loading 状态）
    void operationStarted(const QString& operation);
    void operationFinished(const QString& operation);

public slots:
    // 执行合并（异步）
    void performMerge(const QString& repoPath, const QString& branchName);

    // 中止合并（异步）
    void abortMerge(const QString& repoPath);

private:
    MergeService* mergeService_;
    GitTaskRunner* taskRunner_;
};

#endif // MERGECONTROLLER_H
