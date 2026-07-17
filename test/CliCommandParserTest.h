#ifndef CLI_CLICOMMANDPARSERTEST_H
#define CLI_CLICOMMANDPARSERTEST_H

#include <QString>

// CliCommandParser 测试套件（二五计划阶段 7）
class CliCommandParserTest
{
public:
    CliCommandParserTest();

    bool runAll(QString* errorMessage);

private:
    bool parseEmptyArgs(QString* errorMessage) const;
    bool parseUnknownCommand(QString* errorMessage) const;
    bool parseKnownCommand(QString* errorMessage) const;
    bool parseGlobalHelp(QString* errorMessage) const;
    bool parseCommandHelp(QString* errorMessage) const;
    bool parseWithRepoOption(QString* errorMessage) const;
    bool parseGlobalHelpShortFlag(QString* errorMessage) const;
    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // CLI_CLICOMMANDPARSERTEST_H
