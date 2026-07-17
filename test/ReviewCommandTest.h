#ifndef CLI_REVIEWCOMMANDTEST_H
#define CLI_REVIEWCOMMANDTEST_H

#include <QString>

// ReviewCommand 测试套件（二五计划阶段 7）
class ReviewCommandTest
{
public:
    ReviewCommandTest();

    bool runAll(QString* errorMessage);

private:
    bool commandNameIsCorrect(QString* errorMessage) const;
    bool nullSettingsService(QString* errorMessage) const;
    bool aiNotConfigured(QString* errorMessage) const;
    bool repoPathNotFound(QString* errorMessage) const;
    bool stagedFlagParsing(QString* errorMessage) const;
    bool defaultRepoPathIsDot(QString* errorMessage) const;
    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // CLI_REVIEWCOMMANDTEST_H
