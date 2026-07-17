#ifndef CLI_GENERATECOMMITCOMMANDTEST_H
#define CLI_GENERATECOMMITCOMMANDTEST_H

#include <QString>

// GenerateCommitCommand 测试套件（二五计划阶段 7）
class GenerateCommitCommandTest
{
public:
    GenerateCommitCommandTest();

    bool runAll(QString* errorMessage);

private:
    bool commandNameIsCorrect(QString* errorMessage) const;
    bool nullSettingsService(QString* errorMessage) const;
    bool aiNotConfigured(QString* errorMessage) const;
    bool repoPathNotFound(QString* errorMessage) const;
    bool defaultRepoPathIsDot(QString* errorMessage) const;
    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // CLI_GENERATECOMMITCOMMANDTEST_H
