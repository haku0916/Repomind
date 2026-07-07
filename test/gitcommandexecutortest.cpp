#include "gitcommandexecutortest.h"

#include <QDir>
#include <QTemporaryDir>

namespace {
QString commandOutput(const GitCommandExecutor::CommandResult& result)
{
    const QString message = result.message();

    if (!message.isEmpty()) {
        return message;
    }

    return QStringLiteral("exitCode=%1").arg(result.exitCode);
}
}

GitCommandExecutorTest::GitCommandExecutorTest()
{
    m_executor.setTimeoutMs(10000);
}

bool GitCommandExecutorTest::runAll(QString* errorMessage)
{
    if (!gitVersionCanExecute(errorMessage)) {
        return false;
    }

    if (!invalidGitCommandReturnsError(errorMessage)) {
        return false;
    }

    if (!gitStatusFailsInNormalDirectory(errorMessage)) {
        return false;
    }

    if (!gitStatusWorksInTestRepository(errorMessage)) {
        return false;
    }

    return true;
}

bool GitCommandExecutorTest::gitVersionCanExecute(QString* errorMessage) const
{
    const Result<GitCommandExecutor::CommandResult> result =
        m_executor.run(QStringList() << QStringLiteral("--version"));

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("git --version failed to start: %1")
                        .arg(result.errorMessage()));
    }

    const GitCommandExecutor::CommandResult commandResult = result.value();

    if (!commandResult.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("git --version returned a non-zero exit code: %1")
                        .arg(commandOutput(commandResult)));
    }

    if (!commandResult.standardOutput.trimmed().startsWith(QStringLiteral("git version"))) {
        return fail(errorMessage,
                    QStringLiteral("git --version returned unexpected output: %1")
                        .arg(commandResult.standardOutput.trimmed()));
    }

    return true;
}

bool GitCommandExecutorTest::invalidGitCommandReturnsError(QString* errorMessage) const
{
    const Result<GitCommandExecutor::CommandResult> result =
        m_executor.run(QStringList() << QStringLiteral("repomind-invalid-command"));

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("invalid git command should start git and return command failure, "
                                   "but process execution failed: %1")
                        .arg(result.errorMessage()));
    }

    const GitCommandExecutor::CommandResult commandResult = result.value();

    if (commandResult.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("invalid git command unexpectedly succeeded."));
    }

    if (commandResult.message().isEmpty()) {
        return fail(errorMessage,
                    QStringLiteral("invalid git command returned no error output."));
    }

    return true;
}

bool GitCommandExecutorTest::gitStatusFailsInNormalDirectory(QString* errorMessage) const
{
    QTemporaryDir normalDirectory;

    if (!normalDirectory.isValid()) {
        return fail(errorMessage,
                    QStringLiteral("failed to create temporary normal directory."));
    }

    const Result<GitCommandExecutor::CommandResult> result =
        m_executor.run(QStringList() << QStringLiteral("status")
                                    << QStringLiteral("--porcelain"),
                       normalDirectory.path());

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("git status in normal directory failed to execute process: %1")
                        .arg(result.errorMessage()));
    }

    const GitCommandExecutor::CommandResult commandResult = result.value();

    if (commandResult.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("git status unexpectedly succeeded in a normal directory."));
    }

    if (commandResult.message().isEmpty()) {
        return fail(errorMessage,
                    QStringLiteral("git status in normal directory returned no error output."));
    }

    return true;
}

bool GitCommandExecutorTest::gitStatusWorksInTestRepository(QString* errorMessage) const
{
    QTemporaryDir repositoryDirectory;

    if (!repositoryDirectory.isValid()) {
        return fail(errorMessage,
                    QStringLiteral("failed to create temporary repository directory."));
    }

    if (!initializeRepository(repositoryDirectory.path(), errorMessage)) {
        return false;
    }

    const Result<GitCommandExecutor::CommandResult> result =
        m_executor.run(QStringList() << QStringLiteral("status")
                                    << QStringLiteral("--porcelain"),
                       repositoryDirectory.path());

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("git status in test repository failed to execute process: %1")
                        .arg(result.errorMessage()));
    }

    const GitCommandExecutor::CommandResult commandResult = result.value();

    if (!commandResult.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("git status in test repository returned a non-zero exit code: %1")
                        .arg(commandOutput(commandResult)));
    }

    if (!commandResult.standardError.trimmed().isEmpty()) {
        return fail(errorMessage,
                    QStringLiteral("git status in test repository returned unexpected stderr: %1")
                        .arg(commandResult.standardError.trimmed()));
    }

    return true;
}

bool GitCommandExecutorTest::initializeRepository(const QString& repositoryPath,
                                                  QString* errorMessage) const
{
    QDir directory(repositoryPath);

    if (!directory.exists()) {
        return fail(errorMessage,
                    QStringLiteral("repository directory does not exist: %1")
                        .arg(repositoryPath));
    }

    const Result<GitCommandExecutor::CommandResult> result =
        m_executor.run(QStringList() << QStringLiteral("init"), directory.absolutePath());

    if (result.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("git init failed to execute process: %1")
                        .arg(result.errorMessage()));
    }

    const GitCommandExecutor::CommandResult commandResult = result.value();

    if (!commandResult.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("git init returned a non-zero exit code: %1")
                        .arg(commandOutput(commandResult)));
    }

    return true;
}

bool GitCommandExecutorTest::fail(QString* errorMessage, const QString& message) const
{
    if (errorMessage) {
        *errorMessage = message;
    }

    return false;
}
