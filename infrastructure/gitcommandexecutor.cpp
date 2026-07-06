#include "gitcommandexecutor.h"

#include <QDir>
#include <QProcess>

GitCommandExecutor::GitCommandExecutor()
    : m_gitExecutablePath(QStringLiteral("git")),
    m_timeoutMs(30000)
{
}

QString GitCommandExecutor::gitExecutablePath() const
{
    return m_gitExecutablePath;
}

void GitCommandExecutor::setGitExecutablePath(const QString& gitExecutablePath)
{
    const QString cleanPath = gitExecutablePath.trimmed();

    if (!cleanPath.isEmpty()) {
        m_gitExecutablePath = cleanPath;
    }
}

int GitCommandExecutor::timeoutMs() const
{
    return m_timeoutMs;
}

void GitCommandExecutor::setTimeoutMs(int timeoutMs)
{
    if (timeoutMs > 0) {
        m_timeoutMs = timeoutMs;
    }
}

Result<void> GitCommandExecutor::checkGitAvailable() const
{
    const Result<CommandResult> result = run(QStringList() << QStringLiteral("--version"));

    if (result.isFailure()) {
        return Result<void>::failure(result.errorMessage());
    }

    if (!result.value().isSuccess()) {
        return Result<void>::failure(result.value().message());
    }

    return Result<void>::success();
}

Result<GitCommandExecutor::CommandResult> GitCommandExecutor::run(
    const QStringList& arguments,
    const QString& workingDirectory) const
{
    QProcess process;

    if (!workingDirectory.trimmed().isEmpty()) {
        process.setWorkingDirectory(QDir::cleanPath(workingDirectory));
    }

    process.start(m_gitExecutablePath, arguments);

    if (!process.waitForStarted(m_timeoutMs)) {
        return Result<CommandResult>::failure(QStringLiteral("Failed to start git process."));
    }

    if (!process.waitForFinished(m_timeoutMs)) {
        process.kill();
        process.waitForFinished();

        return Result<CommandResult>::failure(QStringLiteral("Git command timed out."));
    }

    CommandResult commandResult;
    commandResult.exitCode = process.exitCode();
    commandResult.standardOutput = QString::fromLocal8Bit(process.readAllStandardOutput());
    commandResult.standardError = QString::fromLocal8Bit(process.readAllStandardError());

    return Result<CommandResult>::success(commandResult);
}

Result<bool> GitCommandExecutor::isRepository(const QString& repositoryPath) const
{
    const Result<CommandResult> result = run(
        QStringList() << QStringLiteral("rev-parse") << QStringLiteral("--is-inside-work-tree"),
        repositoryPath);

    if (result.isFailure()) {
        return Result<bool>::failure(result.errorMessage());
    }

    if (!result.value().isSuccess()) {
        return Result<bool>::success(false);
    }

    return Result<bool>::success(result.value().standardOutput.trimmed() == QStringLiteral("true"));
}

Result<QString> GitCommandExecutor::currentBranch(const QString& repositoryPath) const
{
    const Result<CommandResult> result = run(
        QStringList() << QStringLiteral("branch") << QStringLiteral("--show-current"),
        repositoryPath);

    if (result.isFailure()) {
        return Result<QString>::failure(result.errorMessage());
    }

    if (!result.value().isSuccess()) {
        return Result<QString>::failure(result.value().message());
    }

    return Result<QString>::success(result.value().standardOutput.trimmed());
}

Result<QString> GitCommandExecutor::repositoryRoot(const QString& repositoryPath) const
{
    const Result<CommandResult> result = run(
        QStringList() << QStringLiteral("rev-parse") << QStringLiteral("--show-toplevel"),
        repositoryPath);

    if (result.isFailure()) {
        return Result<QString>::failure(result.errorMessage());
    }

    if (!result.value().isSuccess()) {
        return Result<QString>::failure(result.value().message());
    }

    return Result<QString>::success(QDir::cleanPath(result.value().standardOutput.trimmed()));
}

Result<QString> GitCommandExecutor::remoteUrl(const QString& repositoryPath,
                                              const QString& remoteName) const
{
    const Result<CommandResult> result = run(
        QStringList() << QStringLiteral("remote")
                      << QStringLiteral("get-url")
                      << remoteName,
        repositoryPath);

    if (result.isFailure()) {
        return Result<QString>::failure(result.errorMessage());
    }

    if (!result.value().isSuccess()) {
        return Result<QString>::failure(result.value().message());
    }

    return Result<QString>::success(result.value().standardOutput.trimmed());
}

Result<QString> GitCommandExecutor::statusPorcelain(const QString& repositoryPath) const
{
    const Result<CommandResult> result = run(
        QStringList() << QStringLiteral("status") << QStringLiteral("--porcelain"),
        repositoryPath);

    if (result.isFailure()) {
        return Result<QString>::failure(result.errorMessage());
    }

    if (!result.value().isSuccess()) {
        return Result<QString>::failure(result.value().message());
    }

    return Result<QString>::success(result.value().standardOutput);
}

Result<QString> GitCommandExecutor::diff(const QString& repositoryPath,
                                         const QString& filePath) const
{
    QStringList arguments;
    arguments << QStringLiteral("diff");

    if (!filePath.trimmed().isEmpty()) {
        arguments << QStringLiteral("--") << filePath;
    }

    const Result<CommandResult> result = run(arguments, repositoryPath);

    if (result.isFailure()) {
        return Result<QString>::failure(result.errorMessage());
    }

    if (!result.value().isSuccess()) {
        return Result<QString>::failure(result.value().message());
    }

    return Result<QString>::success(result.value().standardOutput);
}

Result<QString> GitCommandExecutor::log(const QString& repositoryPath, int maxCount) const
{
    if (maxCount <= 0) {
        maxCount = 100;
    }

    const QString prettyFormat = QStringLiteral(
        "--pretty=format:%H%x1f%P%x1f%an%x1f%ae%x1f%ad%x1f%s%x1e");

    const Result<CommandResult> result = run(
        QStringList() << QStringLiteral("log")
                      << QStringLiteral("--date=iso-strict")
                      << prettyFormat
                      << QStringLiteral("--name-only")
                      << QStringLiteral("-n")
                      << QString::number(maxCount),
        repositoryPath);

    if (result.isFailure()) {
        return Result<QString>::failure(result.errorMessage());
    }

    if (!result.value().isSuccess()) {
        return Result<QString>::failure(result.value().message());
    }

    return Result<QString>::success(result.value().standardOutput);
}

Result<void> GitCommandExecutor::stageFile(const QString& repositoryPath,
                                           const QString& filePath) const
{
    const Result<CommandResult> result = run(
        QStringList() << QStringLiteral("add") << QStringLiteral("--") << filePath,
        repositoryPath);

    if (result.isFailure()) {
        return Result<void>::failure(result.errorMessage());
    }

    if (!result.value().isSuccess()) {
        return Result<void>::failure(result.value().message());
    }

    return Result<void>::success();
}

Result<void> GitCommandExecutor::unstageFile(const QString& repositoryPath,
                                             const QString& filePath) const
{
    const Result<CommandResult> result = run(
        QStringList() << QStringLiteral("restore")
                      << QStringLiteral("--staged")
                      << QStringLiteral("--")
                      << filePath,
        repositoryPath);

    if (result.isFailure()) {
        return Result<void>::failure(result.errorMessage());
    }

    if (!result.value().isSuccess()) {
        return Result<void>::failure(result.value().message());
    }

    return Result<void>::success();
}

Result<void> GitCommandExecutor::commit(const QString& repositoryPath,
                                        const QString& message) const
{
    const QString cleanMessage = message.trimmed();

    if (cleanMessage.isEmpty()) {
        return Result<void>::failure(QStringLiteral("Commit message cannot be empty."));
    }

    const Result<CommandResult> result = run(
        QStringList() << QStringLiteral("commit")
                      << QStringLiteral("-m")
                      << cleanMessage,
        repositoryPath);

    if (result.isFailure()) {
        return Result<void>::failure(result.errorMessage());
    }

    if (!result.value().isSuccess()) {
        return Result<void>::failure(result.value().message());
    }

    return Result<void>::success();
}
