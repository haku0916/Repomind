#ifndef BRANCHCONTROLLER_H
#define BRANCHCONTROLLER_H

#include "infrastructure/result.h"

#include <QObject>
#include <QString>

class BranchListModel;
class BranchService;

class BranchController : public QObject
{
    Q_OBJECT

public:
    // 使用分支服务和分支列表模型构造控制器
    explicit BranchController(BranchService* branchService,
                              BranchListModel* branchListModel,
                              QObject* parent = nullptr);

    // 加载分支列表
    void loadBranches(const QString& repoPath);

    // 创建新分支
    Result<void> createBranch(const QString& repoPath, const QString& branchName);

    // 切换到指定分支
    Result<void> checkoutBranch(const QString& repoPath, const QString& branchName);

    // 删除指定分支
    Result<void> deleteBranch(const QString& repoPath, const QString& branchName, bool force = false);

    // 合并指定分支到当前分支
    Result<void> mergeBranch(const QString& repoPath, const QString& branchName);

    // 重命名分支
    Result<void> renameBranch(const QString& repoPath, const QString& oldName, const QString& newName);

    // 获取当前分支名称
    Result<QString> currentBranchName(const QString& repoPath) const;

    // 返回分支列表模型
    BranchListModel* branchListModel() const;

    // 清空模型数据
    void clear();

signals:
    // 分支列表加载完成
    void branchesLoaded(bool success, const QString& errorMessage);

    // 分支操作完成
    void operationFinished(const QString& operation, bool success, const QString& errorMessage);

    // 操作发生错误
    void errorOccurred(const QString& operation, const QString& errorMessage);

private:
    // 分支业务服务
    BranchService* m_branchService;

    // 分支列表模型
    BranchListModel* m_branchListModel;
};

#endif // BRANCHCONTROLLER_H
