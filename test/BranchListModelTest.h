#ifndef BRANCHLISTMODELTEST_H
#define BRANCHLISTMODELTEST_H

#include <QString>

class BranchListModelTest
{
public:
    BranchListModelTest();

    // 依次执行本测试类中的全部检查，全部通过返回 true
    bool runAll(QString* errorMessage = nullptr);

    // --- BranchListModel 测试 ---

    // 检查 setBranches 后 rowCount 是否正确
    bool branchListModelRowCount(QString* errorMessage = nullptr) const;

    // 检查 data() 在各角色下的返回值（DisplayRole, NameRole, IsCurrentRole, IsRemoteRole）
    bool branchListModelData(QString* errorMessage = nullptr) const;

    // 检查 roleNames 包含所有预期角色
    bool branchListModelRoleNames(QString* errorMessage = nullptr) const;

    // 检查 branchAt / branchNameAt
    bool branchListModelBranchAt(QString* errorMessage = nullptr) const;

    // 检查 clear 方法
    bool branchListModelClear(QString* errorMessage = nullptr) const;

    // 检查 setBranches 替换整个列表
    bool branchListModelSetBranchesReplaces(QString* errorMessage = nullptr) const;

    // --- RepositoryListModel 测试 ---

    // 检查 setRepositories 后 rowCount 是否正确
    bool repositoryListModelRowCount(QString* errorMessage = nullptr) const;

    // 检查 data() 在各角色下的返回值（DisplayRole / 自定义角色）
    bool repositoryListModelData(QString* errorMessage = nullptr) const;

    // 检查 data() 在扩展角色下的返回值
    bool repositoryListModelCustomRoleData(QString* errorMessage = nullptr) const;

    // 检查 roleNames 包含所有预期角色
    bool repositoryListModelRoleNames(QString* errorMessage = nullptr) const;

    // 检查 setData 能否正确修改各字段
    bool repositoryListModelSetData(QString* errorMessage = nullptr) const;

    // 检查 flags 返回值
    bool repositoryListModelFlags(QString* errorMessage = nullptr) const;

    // 检查 clear / isEmpty / count
    bool repositoryListModelClearAndCount(QString* errorMessage = nullptr) const;

    // 检查 addRepository -- 新增与路径重复更新
    bool repositoryListModelAddRepository(QString* errorMessage = nullptr) const;

    // 检查 updateRepository / upsertRepository
    bool repositoryListModelUpdateAndUpsert(QString* errorMessage = nullptr) const;

    // 检查 removeRepository / removeRepositoryAt
    bool repositoryListModelRemove(QString* errorMessage = nullptr) const;

    // 检查 repositoryAt
    bool repositoryListModelRepositoryAt(QString* errorMessage = nullptr) const;

    // 检查 indexOfPath / containsPath / indexForPath / repositoryForPath
    bool repositoryListModelPathLookup(QString* errorMessage = nullptr) const;

    // 检查 setFavorite
    bool repositoryListModelSetFavorite(QString* errorMessage = nullptr) const;

    // 检查 repositories() getter
    bool repositoryListModelRepositoriesGetter(QString* errorMessage = nullptr) const;

    // 检查 setRepositories 过滤空路径和去重
    bool repositoryListModelSetRepositoriesFiltersInvalid(QString* errorMessage = nullptr) const;

};

#endif // BRANCHLISTMODELTEST_H
