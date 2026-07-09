#ifndef COMMITHISTORYMODELTEST_H
#define COMMITHISTORYMODELTEST_H

#include <QString>

class CommitHistoryModelTest
{
public:
    CommitHistoryModelTest();

    // 依次执行本测试类中的全部检查，全部通过返回 true
    bool runAll(QString* errorMessage = nullptr);

    // 检查 setCommits 后 rowCount / columnCount 是否正确
    bool commitHistoryModelRowAndColumnCount(QString* errorMessage = nullptr) const;

    // 检查 data() 在各列 DisplayRole 下的返回值
    bool commitHistoryModelDisplayRoleData(QString* errorMessage = nullptr) const;

    // 检查 data() 在自定义角色下的返回值
    bool commitHistoryModelCustomRoleData(QString* errorMessage = nullptr) const;

    // 检查 headerData 返回值
    bool commitHistoryModelHeaderData(QString* errorMessage = nullptr) const;

    // 检查 roleNames 包含所有预期角色
    bool commitHistoryModelRoleNames(QString* errorMessage = nullptr) const;

    // 检查 setData 能否正确修改各字段
    bool commitHistoryModelSetData(QString* errorMessage = nullptr) const;

    // 检查 flags 返回值
    bool commitHistoryModelFlags(QString* errorMessage = nullptr) const;

    // 检查 clear / isEmpty / count
    bool commitHistoryModelClearAndCount(QString* errorMessage = nullptr) const;

    // 检查 commitAt
    bool commitHistoryModelCommitAt(QString* errorMessage = nullptr) const;

    // 检查 appendCommits 方法
    bool commitHistoryModelAppendCommits(QString* errorMessage = nullptr) const;

    // 检查 addCommit / updateCommit / upsertCommit
    bool commitHistoryModelAddUpdateUpsert(QString* errorMessage = nullptr) const;

    // 检查 removeCommitAt / removeCommit
    bool commitHistoryModelRemove(QString* errorMessage = nullptr) const;

    // 检查 indexOfHash / containsHash / indexForHash / commitForHash
    bool commitHistoryModelHashLookup(QString* errorMessage = nullptr) const;

    // 检查 mergeCommits / mergeCommitCount
    bool commitHistoryModelMergeCommits(QString* errorMessage = nullptr) const;

    // 检查 commitsTouchingFile
    bool commitHistoryModelCommitsTouchingFile(QString* errorMessage = nullptr) const;

    // 检查 latestCommit
    bool commitHistoryModelLatestCommit(QString* errorMessage = nullptr) const;

    // 检查 setCommits 过滤无效 Commit 和去重
    bool commitHistoryModelSetCommitsFiltersInvalid(QString* errorMessage = nullptr) const;

    // 检查 commits() 返回所有提交
    bool commitHistoryModelCommitsGetter(QString* errorMessage = nullptr) const;

};

#endif // COMMITHISTORYMODELTEST_H
