#ifndef COMMITMESSAGESERVICETEST_H
#define COMMITMESSAGESERVICETEST_H

#include <QString>

// CommitMessageService 测试套件。
// 测试空指针保护、无 staged diff、AI 失败等核心路径。
class CommitMessageServiceTest
{
public:
    CommitMessageServiceTest();

    // 运行全部测试；失败时 errorMessage 包含详细原因
    bool runAll(QString* errorMessage);

private:
    // 空指针保护
    bool generateWithNullGitService(QString* errorMessage) const;
    bool generateWithNullAIService(QString* errorMessage) const;

    // 无 staged diff 时返回错误
    bool generateWithNoStagedChanges(QString* errorMessage) const;

    // 空 diff 文本时返回错误
    bool generateFromEmptyDiff(QString* errorMessage) const;

    // 帮助函数
    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // COMMITMESSAGESERVICETEST_H
