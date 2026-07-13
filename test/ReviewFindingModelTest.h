#ifndef REVIEWFINDINGMODELTEST_H
#define REVIEWFINDINGMODELTEST_H

#include <QString>

// ReviewFindingModel 测试套件。
// 测试 Model 的行数、数据角色、清空、统计等核心功能。
class ReviewFindingModelTest
{
public:
    ReviewFindingModelTest();

    // 运行全部测试；失败时 errorMessage 包含详细原因
    bool runAll(QString* errorMessage = nullptr);

private:
    bool modelRowCountAfterSetFindings(QString* errorMessage = nullptr) const;
    bool modelDataRoles(QString* errorMessage = nullptr) const;
    bool modelRoleNames(QString* errorMessage = nullptr) const;
    bool modelFindingAt(QString* errorMessage = nullptr) const;
    bool modelClear(QString* errorMessage = nullptr) const;
    bool modelSetFindingsReplaces(QString* errorMessage = nullptr) const;
    bool modelSeverityCounts(QString* errorMessage = nullptr) const;
    bool modelIsEmpty(QString* errorMessage = nullptr) const;
};

#endif // REVIEWFINDINGMODELTEST_H
