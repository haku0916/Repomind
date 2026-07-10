#include "gitcommandexecutor.h"

#include <QDir>
#include <QProcess>
#include <QProcessEnvironment>

namespace {
QString commandLineText(const QStringList& arguments)
{
    return arguments.join(QStringLiteral(" "));
}

QStringList withStableGitEncoding(const QStringList& arguments)
{
    QStringList effectiveArguments;
    effectiveArguments << QStringLiteral("-c")
                       << QStringLiteral("core.quotepath=false")
                       << QStringLiteral("-c")
                       << QStringLiteral("i18n.logOutputEncoding=utf-8")
                       << QStringLiteral("-c")
                       << QStringLiteral("i18n.commitEncoding=utf-8");
    effectiveArguments << arguments;
    return effectiveArguments;
}

QProcessEnvironment utf8ProcessEnvironment()
{
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("LANG"), QStringLiteral("C.UTF-8"));
    environment.insert(QStringLiteral("LC_ALL"), QStringLiteral("C.UTF-8"));
    return environment;
}

QString cleanWorkingDirectory(const QString& workingDirectory)
{
    const QString trimmedDirectory = workingDirectory.trimmed();

    if (trimmedDirectory.isEmpty()) {
        return QString();
    }

    return QDir::cleanPath(trimmedDirectory);
}

Error processError(Error::Code code,
                   const QString& message,
                   const QString& detail,
                   const QString& executablePath,
                   const QStringList& arguments,
                   const QString& workingDirectory)
{
    return Error(code, message, detail)
        .withContextValue(QStringLiteral("executable"), executablePath)
        .withContextValue(QStringLiteral("arguments"), commandLineText(arguments))
        .withContextValue(QStringLiteral("workingDirectory"), cleanWorkingDirectory(workingDirectory));
}

Error gitCommandError(const GitCommandExecutor::CommandResult& result,
                      const QString& operation,
                      const QString& repositoryPath,
                      const QStringList& arguments)
{
    return Error::gitError(result.message())
        .withContextValue(QStringLiteral("operation"), operation)
        .withContextValue(QStringLiteral("repositoryPath"), cleanWorkingDirectory(repositoryPath))
        .withContextValue(QStringLiteral("arguments"), commandLineText(arguments))
        .withContextValue(QStringLiteral("exitCode"), QString::number(result.exitCode));
}
}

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
        return Result<void>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<void>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("checkGitAvailable"),
                            QString(),
                            QStringList() << QStringLiteral("--version")));
    }

    return Result<void>::success();
}

Result<GitCommandExecutor::CommandResult> GitCommandExecutor::run(
    const QStringList& arguments,
    const QString& workingDirectory) const
{
    QProcess process;
    const QStringList effectiveArguments = withStableGitEncoding(arguments);
    process.setProcessEnvironment(utf8ProcessEnvironment());

    if (!workingDirectory.trimmed().isEmpty()) {
        process.setWorkingDirectory(cleanWorkingDirectory(workingDirectory));
    }

    process.start(m_gitExecutablePath, effectiveArguments);

    if (!process.waitForStarted(m_timeoutMs)) {
        return Result<CommandResult>::failure(
            processError(Error::Code::ProcessFailed,
                         QStringLiteral("Failed to start git process."),
                         process.errorString(),
                         m_gitExecutablePath,
                         effectiveArguments,
                         workingDirectory));
    }

    if (!process.waitForFinished(m_timeoutMs)) {
        process.kill();
        process.waitForFinished();

        return Result<CommandResult>::failure(
            processError(Error::Code::Timeout,
                         QStringLiteral("Git command timed out."),
                         QStringLiteral("The git process exceeded the configured timeout."),
                         m_gitExecutablePath,
                         effectiveArguments,
                         workingDirectory)
                .withContextValue(QStringLiteral("timeoutMs"), QString::number(m_timeoutMs)));
    }

    CommandResult commandResult;
    commandResult.exitCode = process.exitCode();
    commandResult.standardOutput = QString::fromUtf8(process.readAllStandardOutput());
    commandResult.standardError = QString::fromUtf8(process.readAllStandardError());

    return Result<CommandResult>::success(commandResult);
}

Result<bool> GitCommandExecutor::isRepository(const QString& repositoryPath) const
{
    const QStringList arguments =
        QStringList() << QStringLiteral("rev-parse") << QStringLiteral("--is-inside-work-tree");
    const Result<CommandResult> result = run(
        arguments,
        repositoryPath);

    if (result.isFailure()) {
        return Result<bool>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<bool>::success(false);
    }

    return Result<bool>::success(result.value().standardOutput.trimmed() == QStringLiteral("true"));
}

Result<QString> GitCommandExecutor::currentBranch(const QString& repositoryPath) const
{
    const QStringList arguments =
        QStringList() << QStringLiteral("branch") << QStringLiteral("--show-current");
    const Result<CommandResult> result = run(
        arguments,
        repositoryPath);

    if (result.isFailure()) {
        return Result<QString>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<QString>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("currentBranch"),
                            repositoryPath,
                            arguments));
    }

    return Result<QString>::success(result.value().standardOutput.trimmed());
}

Result<QString> GitCommandExecutor::repositoryRoot(const QString& repositoryPath) const
{
    const QStringList arguments =
        QStringList() << QStringLiteral("rev-parse") << QStringLiteral("--show-toplevel");
    const Result<CommandResult> result = run(
        arguments,
        repositoryPath);

    if (result.isFailure()) {
        return Result<QString>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<QString>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("repositoryRoot"),
                            repositoryPath,
                            arguments));
    }

    return Result<QString>::success(QDir::cleanPath(result.value().standardOutput.trimmed()));
}

Result<QString> GitCommandExecutor::remoteUrl(const QString& repositoryPath,
                                              const QString& remoteName) const
{
    const QStringList arguments =
        QStringList() << QStringLiteral("remote")
                      << QStringLiteral("get-url")
                      << remoteName;
    const Result<CommandResult> result = run(
        arguments,
        repositoryPath);

    if (result.isFailure()) {
        return Result<QString>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<QString>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("remoteUrl"),
                            repositoryPath,
                            arguments)
                .withContextValue(QStringLiteral("remoteName"), remoteName));
    }

    return Result<QString>::success(result.value().standardOutput.trimmed());
}

Result<QString> GitCommandExecutor::statusPorcelain(const QString& repositoryPath) const
{
    const QStringList arguments =
        QStringList() << QStringLiteral("status") << QStringLiteral("--porcelain");
    const Result<CommandResult> result = run(
        arguments,
        repositoryPath);

    if (result.isFailure()) {
        return Result<QString>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<QString>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("statusPorcelain"),
                            repositoryPath,
                            arguments));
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
        return Result<QString>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<QString>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("diff"),
                            repositoryPath,
                            arguments)
                .withContextValue(QStringLiteral("filePath"), filePath));
    }

    return Result<QString>::success(result.value().standardOutput);
}

Result<QString> GitCommandExecutor::commitDiff(const QString& repositoryPath,
                                               const QString& commitHash) const
{
    const QString cleanHash = commitHash.trimmed();
    if (cleanHash.isEmpty()) {
        return Result<QString>::failure(
            Error::invalidArgument(QStringLiteral("Commit hash cannot be empty."))
                .withContextValue(QStringLiteral("repositoryPath"),
                                  cleanWorkingDirectory(repositoryPath)));
    }

    const QStringList arguments =
        QStringList() << QStringLiteral("show")
                      << QStringLiteral("--format=")
                      << cleanHash;
    const Result<CommandResult> result = run(arguments, repositoryPath);

    if (result.isFailure()) {
        return Result<QString>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<QString>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("commitDiff"),
                            repositoryPath,
                            arguments)
                .withContextValue(QStringLiteral("commitHash"), cleanHash));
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

    const QStringList arguments =
        QStringList() << QStringLiteral("log")
                      << QStringLiteral("--date=iso-strict")
                      << prettyFormat
                      << QStringLiteral("--name-only")
                      << QStringLiteral("-n")
                      << QString::number(maxCount);
    const Result<CommandResult> result = run(arguments, repositoryPath);

    if (result.isFailure()) {
        return Result<QString>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<QString>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("log"),
                            repositoryPath,
                            arguments)
                .withContextValue(QStringLiteral("maxCount"), QString::number(maxCount)));
    }

    return Result<QString>::success(result.value().standardOutput);
}

Result<void> GitCommandExecutor::stageFile(const QString& repositoryPath,
                                           const QString& filePath) const
{
    const QStringList arguments =
        QStringList() << QStringLiteral("add") << QStringLiteral("--") << filePath;
    const Result<CommandResult> result = run(
        arguments,
        repositoryPath);

    if (result.isFailure()) {
        return Result<void>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<void>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("stageFile"),
                            repositoryPath,
                            arguments)
                .withContextValue(QStringLiteral("filePath"), filePath));
    }

    return Result<void>::success();
}

Result<void> GitCommandExecutor::unstageFile(const QString& repositoryPath,
                                             const QString& filePath) const
{
    const QStringList arguments =
        QStringList() << QStringLiteral("restore")
                      << QStringLiteral("--staged")
                      << QStringLiteral("--")
                      << filePath;
    const Result<CommandResult> result = run(
        arguments,
        repositoryPath);

    if (result.isFailure()) {
        return Result<void>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<void>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("unstageFile"),
                            repositoryPath,
                            arguments)
                .withContextValue(QStringLiteral("filePath"), filePath));
    }

    return Result<void>::success();
}

Result<void> GitCommandExecutor::commit(const QString& repositoryPath,
                                        const QString& message) const
{
    const QString cleanMessage = message.trimmed();

    if (cleanMessage.isEmpty()) {
        return Result<void>::failure(
            Error::invalidArgument(QStringLiteral("Commit message cannot be empty."))
                .withContextValue(QStringLiteral("repositoryPath"),
                                  cleanWorkingDirectory(repositoryPath)));
    }

    const QStringList arguments =
        QStringList() << QStringLiteral("commit")
                      << QStringLiteral("-m")
                      << cleanMessage;
    const Result<CommandResult> result = run(
        arguments,
        repositoryPath);

    if (result.isFailure()) {
        return Result<void>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<void>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("commit"),
                            repositoryPath,
                            arguments));
    }

    return Result<void>::success();
}

Result<QString> GitCommandExecutor::stashList(const QString& repositoryPath) const
{
    const QStringList arguments =
        QStringList() << QStringLiteral("stash") << QStringLiteral("list");
    const Result<CommandResult> result = run(arguments, repositoryPath);

    if (result.isFailure()) {
        return Result<QString>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<QString>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("stashList"),
                            repositoryPath,
                            arguments));
    }

    return Result<QString>::success(result.value().standardOutput);
}

Result<void> GitCommandExecutor::stashPush(const QString& repositoryPath,
                                           const QString& message) const
{
    const QString cleanMessage = message.trimmed();
    QStringList arguments;
    arguments << QStringLiteral("stash") << QStringLiteral("push");

    if (!cleanMessage.isEmpty()) {
        arguments << QStringLiteral("-m") << cleanMessage;
    }

    const Result<CommandResult> result = run(arguments, repositoryPath);

    if (result.isFailure()) {
        return Result<void>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<void>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("stashPush"),
                            repositoryPath,
                            arguments));
    }

    return Result<void>::success();
}

Result<void> GitCommandExecutor::stashApply(const QString& repositoryPath, int index) const
{
    const QString stashRef = QStringLiteral("stash@{%1}").arg(index);
    const QStringList arguments =
        QStringList() << QStringLiteral("stash") << QStringLiteral("apply") << stashRef;
    const Result<CommandResult> result = run(arguments, repositoryPath);

    if (result.isFailure()) {
        return Result<void>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<void>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("stashApply"),
                            repositoryPath,
                            arguments)
                .withContextValue(QStringLiteral("stashIndex"), QString::number(index)));
    }

    return Result<void>::success();
}

Result<void> GitCommandExecutor::stashDrop(const QString& repositoryPath, int index) const
{
    const QString stashRef = QStringLiteral("stash@{%1}").arg(index);
    const QStringList arguments =
        QStringList() << QStringLiteral("stash") << QStringLiteral("drop") << stashRef;
    const Result<CommandResult> result = run(arguments, repositoryPath);

    if (result.isFailure()) {
        return Result<void>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<void>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("stashDrop"),
                            repositoryPath,
                            arguments)
                .withContextValue(QStringLiteral("stashIndex"), QString::number(index)));
    }

    return Result<void>::success();
}

Result<QString> GitCommandExecutor::stashDiff(const QString& repositoryPath, int index) const
{
    const QString stashRef = QStringLiteral("stash@{%1}").arg(index);
    const QStringList arguments =
        QStringList() << QStringLiteral("stash") << QStringLiteral("show")
                      << QStringLiteral("-p") << stashRef;
    const Result<CommandResult> result = run(arguments, repositoryPath);

    if (result.isFailure()) {
        return Result<QString>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<QString>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("stashDiff"),
                            repositoryPath,
                            arguments)
                .withContextValue(QStringLiteral("stashIndex"), QString::number(index)));
    }

    return Result<QString>::success(result.value().standardOutput);
}

Result<QString> GitCommandExecutor::remoteVerbose(const QString& repositoryPath) const
{
    const QStringList arguments =
        QStringList() << QStringLiteral("remote") << QStringLiteral("-v");
    const Result<CommandResult> result = run(arguments, repositoryPath);

    if (result.isFailure()) {
        return Result<QString>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<QString>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("remoteVerbose"),
                            repositoryPath,
                            arguments));
    }

    return Result<QString>::success(result.value().standardOutput);
}

Result<void> GitCommandExecutor::remoteRename(const QString& repositoryPath,
                                              const QString& oldName,
                                              const QString& newName) const
{
    const QStringList arguments =
        QStringList() << QStringLiteral("remote") << QStringLiteral("rename")
                      << oldName.trimmed() << newName.trimmed();
    const Result<CommandResult> result = run(arguments, repositoryPath);

    if (result.isFailure()) {
        return Result<void>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<void>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("remoteRename"),
                            repositoryPath,
                            arguments)
                .withContextValue(QStringLiteral("oldName"), oldName.trimmed())
                .withContextValue(QStringLiteral("newName"), newName.trimmed()));
    }

    return Result<void>::success();
}

Result<void> GitCommandExecutor::remoteSetUrl(const QString& repositoryPath,
                                              const QString& name,
                                              const QString& url) const
{
    const QStringList arguments =
        QStringList() << QStringLiteral("remote") << QStringLiteral("set-url")
                      << name.trimmed() << url.trimmed();
    const Result<CommandResult> result = run(arguments, repositoryPath);

    if (result.isFailure()) {
        return Result<void>::failure(result.error());
    }

    if (!result.value().isSuccess()) {
        return Result<void>::failure(
            gitCommandError(result.value(),
                            QStringLiteral("remoteSetUrl"),
                            repositoryPath,
                            arguments)
                .withContextValue(QStringLiteral("remoteName"), name.trimmed()));
    }

    return Result<void>::success();
}
