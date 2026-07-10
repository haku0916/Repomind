#ifndef STASHLISTMODELTEST_H
#define STASHLISTMODELTEST_H

#include <QString>

class StashListModelTest
{
public:
    StashListModelTest();

    bool runAll(QString* errorMessage = nullptr);

    // --- StashListModel 测试 ---
    bool stashListModelRowCount(QString* errorMessage = nullptr) const;
    bool stashListModelData(QString* errorMessage = nullptr) const;
    bool stashListModelRoleNames(QString* errorMessage = nullptr) const;
    bool stashListModelStashAt(QString* errorMessage = nullptr) const;
    bool stashListModelClear(QString* errorMessage = nullptr) const;
    bool stashListModelSetStashesReplaces(QString* errorMessage = nullptr) const;
};

#endif // STASHLISTMODELTEST_H
