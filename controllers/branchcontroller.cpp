#include "branchcontroller.h"

#include "domain/branch.h"
#include "models/branchlistmodel.h"
#include "services/branchservice.h"

#include <QList>
#include <vector>

BranchController::BranchController(BranchService* branchService,
                                   BranchListModel* branchListModel,
                                   QObject* parent)
    : QObject(parent),
    m_branchService(branchService),
    m_branchListModel(branchListModel)
{
}

void BranchController::loadBranches(const QString& repoPath)
{
    if (!m_branchService) {
        emit branchesLoaded(false, QStringLiteral("Branch service is not available."));
        return;
    }

    const Result<QList<Branch>> result = m_branchService->listBranches(repoPath);

    if (result.isFailure()) {
        emit branchesLoaded(false, result.errorMessage());
        emit errorOccurred(QStringLiteral("loadBranches"), result.errorMessage());
        return;
    }

    if (m_branchListModel) {
        const QList<Branch>& branches = result.value();
        const std::vector<Branch> branchVector(branches.begin(), branches.end());
        m_branchListModel->setBranches(branchVector);
    }

    emit branchesLoaded(true, QString());
}

Result<void> BranchController::createBranch(const QString& repoPath, const QString& branchName)
{
    if (!m_branchService) {
        const QString errorMessage = QStringLiteral("Branch service is not available.");
        emit operationFinished(QStringLiteral("createBranch"), false, errorMessage);
        return Result<void>::failure(errorMessage);
    }

    const Result<void> result = m_branchService->createBranch(repoPath, branchName);

    if (result.isFailure()) {
        emit operationFinished(QStringLiteral("createBranch"), false, result.errorMessage());
        emit errorOccurred(QStringLiteral("createBranch"), result.errorMessage());
        return result;
    }

    // 创建成功后自动刷新分支列表
    loadBranches(repoPath);

    emit operationFinished(QStringLiteral("createBranch"), true, QString());
    return Result<void>::success();
}

Result<void> BranchController::checkoutBranch(const QString& repoPath, const QString& branchName)
{
    if (!m_branchService) {
        const QString errorMessage = QStringLiteral("Branch service is not available.");
        emit operationFinished(QStringLiteral("checkoutBranch"), false, errorMessage);
        return Result<void>::failure(errorMessage);
    }

    const Result<void> result = m_branchService->checkoutBranch(repoPath, branchName);

    if (result.isFailure()) {
        emit operationFinished(QStringLiteral("checkoutBranch"), false, result.errorMessage());
        emit errorOccurred(QStringLiteral("checkoutBranch"), result.errorMessage());
        return result;
    }

    // 切换成功后自动刷新分支列表
    loadBranches(repoPath);

    emit operationFinished(QStringLiteral("checkoutBranch"), true, QString());
    return Result<void>::success();
}

Result<void> BranchController::deleteBranch(const QString& repoPath, const QString& branchName, bool force)
{
    if (!m_branchService) {
        const QString errorMessage = QStringLiteral("Branch service is not available.");
        emit operationFinished(QStringLiteral("deleteBranch"), false, errorMessage);
        return Result<void>::failure(errorMessage);
    }

    const Result<void> result = m_branchService->deleteBranch(repoPath, branchName, force);

    if (result.isFailure()) {
        emit operationFinished(QStringLiteral("deleteBranch"), false, result.errorMessage());
        emit errorOccurred(QStringLiteral("deleteBranch"), result.errorMessage());
        return result;
    }

    // 删除成功后自动刷新分支列表
    loadBranches(repoPath);

    emit operationFinished(QStringLiteral("deleteBranch"), true, QString());
    return Result<void>::success();
}

Result<void> BranchController::mergeBranch(const QString& repoPath, const QString& branchName)
{
    if (!m_branchService) {
        const QString errorMessage = QStringLiteral("Branch service is not available.");
        emit operationFinished(QStringLiteral("mergeBranch"), false, errorMessage);
        return Result<void>::failure(errorMessage);
    }

    const Result<void> result = m_branchService->mergeBranch(repoPath, branchName);

    if (result.isFailure()) {
        emit operationFinished(QStringLiteral("mergeBranch"), false, result.errorMessage());
        emit errorOccurred(QStringLiteral("mergeBranch"), result.errorMessage());
        return result;
    }

    emit operationFinished(QStringLiteral("mergeBranch"), true, QString());
    return Result<void>::success();
}

Result<void> BranchController::renameBranch(const QString& repoPath, const QString& oldName, const QString& newName)
{
    if (!m_branchService) {
        const QString errorMessage = QStringLiteral("Branch service is not available.");
        emit operationFinished(QStringLiteral("renameBranch"), false, errorMessage);
        return Result<void>::failure(errorMessage);
    }

    const Result<void> result = m_branchService->renameBranch(repoPath, oldName, newName);

    if (result.isFailure()) {
        emit operationFinished(QStringLiteral("renameBranch"), false, result.errorMessage());
        emit errorOccurred(QStringLiteral("renameBranch"), result.errorMessage());
        return result;
    }

    // 重命名成功后自动刷新分支列表
    loadBranches(repoPath);

    emit operationFinished(QStringLiteral("renameBranch"), true, QString());
    return Result<void>::success();
}

Result<QString> BranchController::currentBranchName(const QString& repoPath) const
{
    if (!m_branchService) {
        return Result<QString>::failure(QStringLiteral("Branch service is not available."));
    }

    return m_branchService->currentBranch(repoPath);
}

BranchListModel* BranchController::branchListModel() const
{
    return m_branchListModel;
}

void BranchController::clear()
{
    if (m_branchListModel) {
        m_branchListModel->clear();
    }
}
