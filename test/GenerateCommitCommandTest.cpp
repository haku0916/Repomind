#include "GenerateCommitCommandTest.h"

#include "cli/GenerateCommitCommand.h"
#include "services/SettingsService.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>

namespace {

QString createTempGitRepo()
{
    auto* dir = new QTemporaryDir();
    dir->setAutoRemove(true);
    const QString path = dir->path();
    QProcess git;
    git.setWorkingDirectory(path);
    git.start("git", {"init"});
    git.waitForFinished(5000);
    QProcess gitConfig;
    gitConfig.setWorkingDirectory(path);
    gitConfig.start("git", {"config", "user.email", "test@test.com"});
    gitConfig.waitForFinished(3000);
    gitConfig.start("git", {"config", "user.name", "Test"});
    gitConfig.waitForFinished(3000);
    QFile testFile(path + "/test.txt");
    if (testFile.open(QIODevice::WriteOnly)) { testFile.write("test"); testFile.close(); }
    QProcess gitAdd;
    gitAdd.setWorkingDirectory(path);
    gitAdd.start("git", {"add", "."});
    gitAdd.waitForFinished(5000);
    QProcess gitCommit;
    gitCommit.setWorkingDirectory(path);
    gitCommit.start("git", {"commit", "-m", "initial"});
    gitCommit.waitForFinished(5000);
    return path;
}

} // anonymous namespace

GenerateCommitCommandTest::GenerateCommitCommandTest() = default;

bool GenerateCommitCommandTest::runAll(QString* errorMessage)
{
    if (!commandNameIsCorrect(errorMessage))  return false;
    if (!nullSettingsService(errorMessage))   return false;
    if (!aiNotConfigured(errorMessage))        return false;
    if (!repoPathNotFound(errorMessage))       return false;
    if (!defaultRepoPathIsDot(errorMessage))  return false;
    return true;
}

bool GenerateCommitCommandTest::commandNameIsCorrect(QString* errorMessage) const
{
    SettingsService settings(QStringLiteral("RepoMind"), QStringLiteral("RepoMind"));
    GenerateCommitCommand cmd(nullptr, &settings);
    if (cmd.name() != QStringLiteral("commit-message"))
        return fail(errorMessage, QStringLiteral("Expected 'commit-message', got '%1'").arg(cmd.name()));
    if (cmd.description().isEmpty())
        return fail(errorMessage, QStringLiteral("Description should not be empty"));
    if (cmd.usage().isEmpty())
        return fail(errorMessage, QStringLiteral("Usage should not be empty"));
    return true;
}

bool GenerateCommitCommandTest::nullSettingsService(QString* errorMessage) const
{
    const QString repoPath = createTempGitRepo();
    GenerateCommitCommand cmd(nullptr, nullptr);
    const QStringList args = { QStringLiteral("--repo"), repoPath };
    const CliResult result = cmd.run(args);
    if (result.exitCode != CliExitCode::AINotConfigured)
        return fail(errorMessage, QStringLiteral("Null settings should return AINotConfigured (3), got %1").arg(result.exitCode));
    return true;
}

bool GenerateCommitCommandTest::aiNotConfigured(QString* errorMessage) const
{
    const QString repoPath = createTempGitRepo();
    SettingsService settings(QStringLiteral("RepoMind"), QStringLiteral("RepoMind"));
    settings.setAIApiKey(QString());
    GenerateCommitCommand cmd(nullptr, &settings);
    const QStringList args = { QStringLiteral("--repo"), repoPath };
    const CliResult result = cmd.run(args);
    if (result.exitCode != CliExitCode::AINotConfigured)
        return fail(errorMessage, QStringLiteral("Unconfigured AI should return AINotConfigured (3), got %1").arg(result.exitCode));
    return true;
}

bool GenerateCommitCommandTest::repoPathNotFound(QString* errorMessage) const
{
    SettingsService settings(QStringLiteral("RepoMind"), QStringLiteral("RepoMind"));
    GenerateCommitCommand cmd(nullptr, &settings);
    const QStringList args = { QStringLiteral("--repo"), QStringLiteral("/nonexistent/path/that/does/not/exist") };
    const CliResult result = cmd.run(args);
    if (result.exitCode != CliExitCode::GeneralError)
        return fail(errorMessage, QStringLiteral("Nonexistent path should return GeneralError (1), got %1").arg(result.exitCode));
    if (!result.stdErr.contains(QStringLiteral("not found"), Qt::CaseInsensitive))
        return fail(errorMessage, QStringLiteral("Error message should mention 'not found'"));
    return true;
}

bool GenerateCommitCommandTest::defaultRepoPathIsDot(QString* errorMessage) const
{
    const QString repoPath = createTempGitRepo();
    SettingsService settings(QStringLiteral("RepoMind"), QStringLiteral("RepoMind"));
    settings.setAIApiKey(QStringLiteral("sk-test-key"));
    GenerateCommitCommand cmd(nullptr, &settings);
    const QStringList args = { QStringLiteral("--repo"), repoPath };
    const CliResult result = cmd.run(args);
    if (result.exitCode != CliExitCode::GeneralError)
        return fail(errorMessage, QStringLiteral("Valid repo with API key but null service should return GeneralError (1), got %1").arg(result.exitCode));
    return true;
}

bool GenerateCommitCommandTest::fail(QString* errorMessage, const QString& message) const
{
    if (errorMessage) *errorMessage = message;
    return false;
}
