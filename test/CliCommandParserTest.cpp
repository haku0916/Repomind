#include "CliCommandParserTest.h"

#include "cli/CliCommandParser.h"
#include "cli/CliCommand.h"

#include <QStringList>
#include <memory>

namespace {

class MockCommand : public CliCommand
{
public:
    explicit MockCommand(const QString& name) : m_name(name) {}
    QString name() const override { return m_name; }
    QString description() const override { return QStringLiteral("Mock command for testing"); }
    QString usage() const override { return m_name + QStringLiteral(" [options]"); }
    CliResult run(const QStringList& /*args*/) override
    {
        return CliResult::success(QStringLiteral("mock executed"));
    }
private:
    QString m_name;
};

} // anonymous namespace

CliCommandParserTest::CliCommandParserTest() = default;

bool CliCommandParserTest::runAll(QString* errorMessage)
{
    if (!parseEmptyArgs(errorMessage))         return false;
    if (!parseUnknownCommand(errorMessage))    return false;
    if (!parseKnownCommand(errorMessage))      return false;
    if (!parseGlobalHelp(errorMessage))        return false;
    if (!parseCommandHelp(errorMessage))       return false;
    if (!parseWithRepoOption(errorMessage))    return false;
    if (!parseGlobalHelpShortFlag(errorMessage)) return false;
    return true;
}

bool CliCommandParserTest::parseEmptyArgs(QString* errorMessage) const
{
    CliCommandParser parser;
    parser.registerCommand(std::make_unique<MockCommand>(QStringLiteral("test-cmd")));
    const QStringList args = { QStringLiteral("repomind") };
    const auto result = parser.parse(args);
    if (result.ok)
        return fail(errorMessage, QStringLiteral("Empty args should not be ok"));
    if (!result.showHelp)
        return fail(errorMessage, QStringLiteral("Empty args should request help"));
    return true;
}

bool CliCommandParserTest::parseUnknownCommand(QString* errorMessage) const
{
    CliCommandParser parser;
    parser.registerCommand(std::make_unique<MockCommand>(QStringLiteral("test-cmd")));
    const QStringList args = { QStringLiteral("repomind"), QStringLiteral("nonexistent") };
    const auto result = parser.parse(args);
    if (result.ok)
        return fail(errorMessage, QStringLiteral("Unknown command should not be ok"));
    if (!result.showHelp)
        return fail(errorMessage, QStringLiteral("Unknown command should request help"));
    return true;
}

bool CliCommandParserTest::parseKnownCommand(QString* errorMessage) const
{
    CliCommandParser parser;
    parser.registerCommand(std::make_unique<MockCommand>(QStringLiteral("test-cmd")));
    const QStringList args = {
        QStringLiteral("repomind"), QStringLiteral("test-cmd"),
        QStringLiteral("--repo"), QStringLiteral("/tmp/repo")
    };
    const auto result = parser.parse(args);
    if (!result.ok)
        return fail(errorMessage, QStringLiteral("Known command should parse ok: %1").arg(result.errorMessage));
    if (!result.command)
        return fail(errorMessage, QStringLiteral("Command pointer should not be null"));
    if (result.command->name() != QStringLiteral("test-cmd"))
        return fail(errorMessage, QStringLiteral("Wrong command name: %1").arg(result.command->name()));
    if (result.commandArgs.size() < 2)
        return fail(errorMessage, QStringLiteral("Expected at least 2 command args, got %1").arg(result.commandArgs.size()));
    return true;
}

bool CliCommandParserTest::parseGlobalHelp(QString* errorMessage) const
{
    CliCommandParser parser;
    parser.registerCommand(std::make_unique<MockCommand>(QStringLiteral("test-cmd")));
    const QStringList args = { QStringLiteral("repomind"), QStringLiteral("--help") };
    const auto result = parser.parse(args);
    if (!result.ok)
        return fail(errorMessage, QStringLiteral("--help should parse ok"));
    if (!result.showHelp)
        return fail(errorMessage, QStringLiteral("--help should set showHelp"));
    if (!result.helpCommandName.isEmpty())
        return fail(errorMessage, QStringLiteral("Global --help should not set helpCommandName"));
    return true;
}

bool CliCommandParserTest::parseCommandHelp(QString* errorMessage) const
{
    CliCommandParser parser;
    parser.registerCommand(std::make_unique<MockCommand>(QStringLiteral("test-cmd")));
    const QStringList args = {
        QStringLiteral("repomind"), QStringLiteral("test-cmd"), QStringLiteral("--help")
    };
    const auto result = parser.parse(args);
    if (!result.ok)
        return fail(errorMessage, QStringLiteral("Command --help should parse ok"));
    if (!result.showHelp)
        return fail(errorMessage, QStringLiteral("Command --help should set showHelp"));
    if (result.helpCommandName != QStringLiteral("test-cmd"))
        return fail(errorMessage, QStringLiteral("helpCommandName mismatch: %1").arg(result.helpCommandName));
    return true;
}

bool CliCommandParserTest::parseWithRepoOption(QString* errorMessage) const
{
    CliCommandParser parser;
    parser.registerCommand(std::make_unique<MockCommand>(QStringLiteral("test-cmd")));
    const QStringList args = {
        QStringLiteral("repomind"), QStringLiteral("test-cmd"),
        QStringLiteral("--repo"), QStringLiteral("/my/repo"), QStringLiteral("extra-arg")
    };
    const auto result = parser.parse(args);
    if (!result.ok)
        return fail(errorMessage, QStringLiteral("Parse with --repo should be ok"));
    if (result.commandArgs.size() != 3)
        return fail(errorMessage, QStringLiteral("Expected 3 command args, got %1").arg(result.commandArgs.size()));
    return true;
}

bool CliCommandParserTest::parseGlobalHelpShortFlag(QString* errorMessage) const
{
    CliCommandParser parser;
    parser.registerCommand(std::make_unique<MockCommand>(QStringLiteral("test-cmd")));
    const QStringList args = { QStringLiteral("repomind"), QStringLiteral("-h") };
    const auto result = parser.parse(args);
    if (!result.ok)
        return fail(errorMessage, QStringLiteral("-h should parse ok"));
    if (!result.showHelp)
        return fail(errorMessage, QStringLiteral("-h should set showHelp"));
    return true;
}

bool CliCommandParserTest::fail(QString* errorMessage, const QString& message) const
{
    if (errorMessage) *errorMessage = message;
    return false;
}
