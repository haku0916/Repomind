#ifndef FILECHANGEMODELTEST_H
#define FILECHANGEMODELTEST_H

#include <QString>

class FileChangeModelTest
{
public:
    FileChangeModelTest();

    // 依次执行本测试类中的全部检查，全部通过返回 true
    bool runAll(QString* errorMessage = nullptr);

    // --- FileChangeModel 测试 ---

    // 检查 setChanges 后 rowCount / columnCount 是否正确
    bool fileChangeModelRowAndColumnCount(QString* errorMessage = nullptr) const;

    // 检查 data() 在各列 DisplayRole 下的返回值
    bool fileChangeModelDisplayRoleData(QString* errorMessage = nullptr) const;

    // 检查 data() 在自定义角色下的返回值
    bool fileChangeModelCustomRoleData(QString* errorMessage = nullptr) const;

    // 检查 headerData 返回值
    bool fileChangeModelHeaderData(QString* errorMessage = nullptr) const;

    // 检查 roleNames 包含所有预期角色
    bool fileChangeModelRoleNames(QString* errorMessage = nullptr) const;

    // 检查 setData 能否正确修改各字段
    bool fileChangeModelSetData(QString* errorMessage = nullptr) const;

    // 检查 flags 返回值
    bool fileChangeModelFlags(QString* errorMessage = nullptr) const;

    // 检查 clear / isEmpty / count
    bool fileChangeModelClearAndCount(QString* errorMessage = nullptr) const;

    // 检查 fileChangeAt / changeAt / filePathAt
    bool fileChangeModelRowAccess(QString* errorMessage = nullptr) const;

    // 检查 indexOfPath / containsPath / indexForPath / fileChangeForPath
    bool fileChangeModelPathLookup(QString* errorMessage = nullptr) const;

    // 检查 addFileChange -- 新增与路径重复更新
    bool fileChangeModelAddFileChange(QString* errorMessage = nullptr) const;

    // 检查 updateFileChange / upsertFileChange
    bool fileChangeModelUpdateAndUpsert(QString* errorMessage = nullptr) const;

    // 检查 removeFileChangeAt / removeFileChange
    bool fileChangeModelRemove(QString* errorMessage = nullptr) const;

    // 检查 stagedChanges / unstagedChanges / conflictedChanges 分类
    bool fileChangeModelStagedUnstagedConflicted(QString* errorMessage = nullptr) const;

    // 检查 setFileChanges 对重复路径的去重行为
    bool fileChangeModelSetFileChangesDedup(QString* errorMessage = nullptr) const;

    // 检查 setChanges 忽略无效 FileChange
    bool fileChangeModelSetChangesFiltersInvalid(QString* errorMessage = nullptr) const;

    // --- DiffLineModel 测试 ---

    // 检查 setLines 后 rowCount / columnCount 是否正确
    bool diffLineModelRowAndColumnCount(QString* errorMessage = nullptr) const;

    // 检查 data() 在各列 DisplayRole 下的返回值
    bool diffLineModelDisplayRoleData(QString* errorMessage = nullptr) const;

    // 检查 data() 在自定义角色下的返回值
    bool diffLineModelCustomRoleData(QString* errorMessage = nullptr) const;

    // 检查 ForegroundRole / BackgroundRole 颜色
    bool diffLineModelColorRoles(QString* errorMessage = nullptr) const;

    // 检查 headerData 返回值
    bool diffLineModelHeaderData(QString* errorMessage = nullptr) const;

    // 检查 roleNames
    bool diffLineModelRoleNames(QString* errorMessage = nullptr) const;

    // 检查 setDiff 从 Diff 对象提取所有行
    bool diffLineModelSetDiff(QString* errorMessage = nullptr) const;

    // 检查 lineAt 方法
    bool diffLineModelLineAt(QString* errorMessage = nullptr) const;

    // 检查 clear 方法
    bool diffLineModelClear(QString* errorMessage = nullptr) const;

};

#endif // FILECHANGEMODELTEST_H
