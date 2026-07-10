#ifndef STASHSERVICETEST_H
#define STASHSERVICETEST_H

#include <QString>

class StashServiceTest
{
public:
    StashServiceTest();

    bool runAll(QString* errorMessage = nullptr);

    // --- 空指针保护测试 ---
    bool listStashesNullGitService(QString* errorMessage = nullptr);
    bool saveStashNullGitService(QString* errorMessage = nullptr);
    bool applyStashNullGitService(QString* errorMessage = nullptr);
    bool dropStashNullGitService(QString* errorMessage = nullptr);
    bool diffNullGitService(QString* errorMessage = nullptr);

    // --- 集成测试（需要真实 git 仓库） ---
    bool listStashesWithTempRepo(QString* errorMessage = nullptr);
    bool saveAndListStash(QString* errorMessage = nullptr);
    bool saveApplyAndDropStash(QString* errorMessage = nullptr);
    bool stashDiffWithTempRepo(QString* errorMessage = nullptr);

private:
    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // STASHSERVICETEST_H
