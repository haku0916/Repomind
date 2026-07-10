#include "gitservice.h"

#include "domain/Stash.h"

#include <QDateTime>
#include <QDir>
#include <QRegularExpression>
#include <QStringList>
#include <utility>
namespace {
const QChar FieldSeparator(0x1f);
const QChar RecordSeparator(0x1e);

// for-each-ref --format 不支持 %xNN hex 编码，用 tab 作为字段分隔符
// （refname、objectname、subject 等 git 输出字段不会包含 tab）
const QChar RefFieldSeparator = QLatin1Char('\t');

Result<void> toVoidResult(const Result<GitCommandExecutor::CommandResult>& result)
{
    if (result.isFailure()) {
        return Result<void>::failure(result.errorMessage());
    }

    if (!result.value().isSuccess()) {
        return Result<void>::failure(result.value().message());
    }

    return Result<void>::success();
}

QDateTime parseDateTime(const QString& value)
{
    return QDateTime::fromString(value.trimmed(), Qt::ISODate);
}

QList<FileChange> parseStatusOutput(const QString& output)
{
    QList<FileChange> changes;
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);

    for (const QString& line : lines) {
        if (line.length() < 3) {
            continue;
        }

        const QString code = line.left(2);
        QString pathText = line.mid(3).trimmed();

        FileChange change;
        change.setIndexStatus(code.left(1));
        change.setWorktreeStatus(code.mid(1, 1));
        change.setStatus(GitTypes::fileStatusFromPorcelain(code));
        change.setStageState(GitTypes::stageStateFromPorcelain(code));

        const int renameIndex = pathText.indexOf(QStringLiteral(" -> "));
        if (renameIndex >= 0) {
            change.setOldPath(pathText.left(renameIndex));
            change.setPath(pathText.mid(renameIndex + 4));
        } else {
            change.setPath(pathText);
        }

        if (change.isValid()) {
            changes.append(change);
        }
    }

    return changes;
}

QList<Commit> parseLogOutput(const QString& output)
{
    QList<Commit> commits;
    const QStringList records = output.split(RecordSeparator, Qt::SkipEmptyParts);

    for (const QString& record : records) {
        QString cleanRecord = record.trimmed();

        if (cleanRecord.isEmpty()) {
            continue;
        }

        QStringList lines = cleanRecord.split(QLatin1Char('\n'));
        const QString header = lines.takeFirst().trimmed();
        const QStringList fields = header.split(FieldSeparator, Qt::KeepEmptyParts);

        if (fields.size() < 10) {
            continue;
        }

        Commit commit;
        commit.setHash(fields.at(0));
        commit.setParentHashes(fields.at(1).split(QLatin1Char(' '), Qt::SkipEmptyParts));
        commit.setAuthorName(fields.at(2));
        commit.setAuthorEmail(fields.at(3));
        commit.setAuthorDate(parseDateTime(fields.at(4)));
        commit.setCommitterName(fields.at(5));
        commit.setCommitterEmail(fields.at(6));
        commit.setCommitterDate(parseDateTime(fields.at(7)));
        commit.setSummary(fields.at(8));
        commit.setBody(fields.at(9));

        for (const QString& filePath : std::as_const(lines)) {
            const QString cleanPath = filePath.trimmed();

            if (!cleanPath.isEmpty()) {
                commit.addChangedFile(cleanPath);
            }
        }

        if (commit.isValid()) {
            commits.append(commit);
        }
    }

    return commits;
}

QString readDefaultBranch(const GitCommandExecutor& executor, const QString& repositoryPath)
{
    const Result<GitCommandExecutor::CommandResult> result = executor.run(
        QStringList() << QStringLiteral("symbolic-ref")
                      << QStringLiteral("refs/remotes/origin/HEAD")
                      << QStringLiteral("--short"),
        repositoryPath);

    if (result.isFailure() || !result.value().isSuccess()) {
        return QString();
    }

    return GitTypes::localNameFromRemoteBranchName(result.value().standardOutput.trimmed());
}

void fillAheadBehind(const GitCommandExecutor& executor, const QString& repositoryPath, Branch& branch)
{
    if (!branch.hasUpstream()) {
        return;
    }

    const QString range = branch.name() + QStringLiteral("...") + branch.upstreamName();

    const Result<GitCommandExecutor::CommandResult> result = executor.run(
        QStringList() << QStringLiteral("rev-list")
                      << QStringLiteral("--left-right")
                      << QStringLiteral("--count")
                      << range,
        repositoryPath);

    if (result.isFailure() || !result.value().isSuccess()) {
        return;
    }

    const QStringList parts = result.value().standardOutput
                                  .simplified()
                                  .split(QLatin1Char(' '), Qt::SkipEmptyParts);

    if (parts.size() >= 2) {
        branch.setAheadCount(parts.at(0).toInt());
        branch.setBehindCount(parts.at(1).toInt());
    }
}

QList<Branch> parseBranchOutput(const QString& output,
                                const QString& currentBranchName,
                                const GitCommandExecutor& executor,
                                const QString& repositoryPath)
{
    QList<Branch> branches;
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);

    for (const QString& line : lines) {
        const QStringList fields = line.split(RefFieldSeparator, Qt::KeepEmptyParts);

        if (fields.size() < 6) {
            continue;
        }

        const QString fullName = fields.at(0).trimmed();
        const QString shortName = fields.at(1).trimmed();

        if (shortName.endsWith(QStringLiteral("/HEAD"))) {
            continue;
        }

        const GitTypes::BranchType type = fullName.startsWith(QStringLiteral("refs/remotes/"))
                                      ? GitTypes::BranchType::Remote
                                      : GitTypes::BranchType::Local;

        Branch branch(shortName, type);
        branch.setFullName(fullName);
        branch.setHeadCommitHash(fields.at(2));
        branch.setLastCommitSummary(fields.at(3));
        branch.setLastCommitDate(parseDateTime(fields.at(4)));
        branch.setUpstreamName(fields.at(5));

        if (branch.isRemote()) {
            branch.setRemoteName(GitTypes::remoteNameFromBranchName(branch.name()));
        } else if (branch.hasUpstream()) {
            branch.setRemoteName(GitTypes::remoteNameFromBranchName(branch.upstreamName()));
            fillAheadBehind(executor, repositoryPath, branch);
        }

        branch.setCurrent(branch.isLocal() && branch.name() == currentBranchName);

        if (branch.isValid()) {
            branches.append(branch);
        }
    }

    return branches;
}

std::vector<Stash> parseStashListOutput(const QString& output)
{
    std::vector<Stash> stashes;
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);

    for (const QString& line : lines) {
        const QString trimmed = line.trimmed();

        if (trimmed.isEmpty()) {
            continue;
        }

        // 格式: "stash@{N}: <message>"
        const QRegularExpression indexRegex(QStringLiteral("^stash@\\{(\\d+)\\}:\\s*(.*)$"));
        const QRegularExpressionMatch match = indexRegex.match(trimmed);

        if (!match.hasMatch()) {
            continue;
        }

        Stash stash;
        stash.setIndex(match.captured(1).toInt());

        const QString fullMessage = match.captured(2).trimmed();
        stash.setMessage(fullMessage);

        // 尝试从消息中提取分支名和提交哈希
        // 格式: "WIP on <branch>: <hash> <summary>" 或 "On <branch>: <hash> <summary>"
        const QRegularExpression branchRegex(
            QStringLiteral("^(?:WIP\\s+)?[Oo]n\\s+([^:]+):\\s*([0-9a-fA-F]+)(?:\\s+(.*))?$"));
        const QRegularExpressionMatch branchMatch = branchRegex.match(fullMessage);

        if (branchMatch.hasMatch()) {
            stash.setBranchName(branchMatch.captured(1).trimmed());
            stash.setCommitHash(branchMatch.captured(2));
        }

        stashes.push_back(stash);
    }

    return stashes;
}

}

GitService::GitService()
{
}

QString GitService::gitExecutablePath() const
{
    return m_executor.gitExecutablePath();
}

void GitService::setGitExecutablePath(const QString& gitExecutablePath)
{
    m_executor.setGitExecutablePath(gitExecutablePath);
}

int GitService::timeoutMs() const
{
    return m_executor.timeoutMs();
}

void GitService::setTimeoutMs(int timeoutMs)
{
    m_executor.setTimeoutMs(timeoutMs);
}

Result<void> GitService::checkGitAvailable() const
{
    return m_executor.checkGitAvailable();
}

Result<Repository> GitService::openRepository(const QString& repositoryPath) const
{
    const QString cleanPath = Repository::normalizePath(repositoryPath);

    if (cleanPath.isEmpty()) {
        return Result<Repository>::failure(QStringLiteral("Repository path cannot be empty."));
    }

    const Result<bool> repositoryCheck = m_executor.isRepository(cleanPath);

    if (repositoryCheck.isFailure()) {
        return Result<Repository>::failure(repositoryCheck.errorMessage());
    }

    if (!repositoryCheck.value()) {
        return Result<Repository>::failure(QStringLiteral("Path is not a Git repository."));
    }

    const Result<QString> rootResult = m_executor.repositoryRoot(cleanPath);

    if (rootResult.isFailure()) {
        return Result<Repository>::failure(rootResult.errorMessage());
    }

    Repository repository(rootResult.value());
    repository.setState(GitTypes::RepositoryState::Ready);
    repository.setLastOpenedAt(QDateTime::currentDateTime());

    const Result<QString> branchResult = m_executor.currentBranch(rootResult.value());
    if (branchResult.isSuccess()) {
        repository.setCurrentBranch(branchResult.value());
    }

    const QString defaultBranch = readDefaultBranch(m_executor, rootResult.value());
    if (!defaultBranch.isEmpty()) {
        repository.setDefaultBranch(defaultBranch);
    } else {
        repository.setDefaultBranch(repository.currentBranch());
    }

    const Result<QString> remoteResult = m_executor.remoteUrl(rootResult.value());
    if (remoteResult.isSuccess()) {
        repository.setRemoteName(QStringLiteral("origin"));
        repository.setRemoteUrl(remoteResult.value());
    }

    return Result<Repository>::success(repository);
}

Result<QList<FileChange>> GitService::status(const QString& repositoryPath) const
{
    const Result<QString> result = m_executor.statusPorcelain(repositoryPath);

    if (result.isFailure()) {
        return Result<QList<FileChange>>::failure(result.errorMessage());
    }

    return Result<QList<FileChange>>::success(parseStatusOutput(result.value()));
}

Result<QString> GitService::rawDiff(const QString& repositoryPath, const QString& filePath) const
{
    return m_executor.diff(repositoryPath, filePath);
}

Result<QString> GitService::rawCommitDiff(const QString& repositoryPath, const QString& commitHash) const
{
    return m_executor.commitDiff(repositoryPath, commitHash);
}

Result<Diff> GitService::diff(const QString& repositoryPath, const QString& filePath) const
{
    const Result<QString> result = rawDiff(repositoryPath, filePath);

    if (result.isFailure()) {
        return Result<Diff>::failure(result.errorMessage());
    }

    return Result<Diff>::success(Diff::fromUnifiedDiff(result.value()));
}

Result<QList<Commit>> GitService::commitHistory(const QString& repositoryPath, int maxCount) const
{
    if (maxCount <= 0) {
        maxCount = 100;
    }

    const QString prettyFormat = QStringLiteral(
        "--pretty=format:%x1e%H%x1f%P%x1f%an%x1f%ae%x1f%ad%x1f%cn%x1f%ce%x1f%cd%x1f%s%x1f%b");

    const Result<GitCommandExecutor::CommandResult> result = m_executor.run(
        QStringList() << QStringLiteral("log")
                      << QStringLiteral("--date=iso-strict")
                      << prettyFormat
                      << QStringLiteral("--name-only")
                      << QStringLiteral("-n")
                      << QString::number(maxCount),
        repositoryPath);

    if (result.isFailure()) {
        return Result<QList<Commit>>::failure(result.errorMessage());
    }

    if (!result.value().isSuccess()) {
        return Result<QList<Commit>>::failure(result.value().message());
    }

    return Result<QList<Commit>>::success(parseLogOutput(result.value().standardOutput));
}

Result<QList<Branch>> GitService::branches(const QString& repositoryPath) const
{
    QString currentName;

    const Result<QString> currentResult = m_executor.currentBranch(repositoryPath);
    if (currentResult.isSuccess()) {
        currentName = currentResult.value();
    }

    // for-each-ref --format 不支持 %xNN，使用字面量 tab（\t）作为字段分隔符
    const QString format = QStringLiteral(
        "--format=%(refname)\t%(refname:short)\t%(objectname)\t%(subject)\t%(committerdate:iso-strict)\t%(upstream:short)");

    const Result<GitCommandExecutor::CommandResult> result = m_executor.run(
        QStringList() << QStringLiteral("for-each-ref")
                      << QStringLiteral("--sort=-committerdate")
                      << format
                      << QStringLiteral("refs/heads")
                      << QStringLiteral("refs/remotes"),
        repositoryPath);

    if (result.isFailure()) {
        return Result<QList<Branch>>::failure(result.errorMessage());
    }

    if (!result.value().isSuccess()) {
        return Result<QList<Branch>>::failure(result.value().message());
    }

    return Result<QList<Branch>>::success(
        parseBranchOutput(result.value().standardOutput, currentName, m_executor, repositoryPath));
}

Result<QString> GitService::currentBranch(const QString& repositoryPath) const
{
    return m_executor.currentBranch(repositoryPath);
}

Result<void> GitService::stageFile(const QString& repositoryPath, const QString& filePath) const
{
    return m_executor.stageFile(repositoryPath, filePath);
}

Result<void> GitService::unstageFile(const QString& repositoryPath, const QString& filePath) const
{
    return m_executor.unstageFile(repositoryPath, filePath);
}

Result<void> GitService::commit(const QString& repositoryPath, const QString& message) const
{
    return m_executor.commit(repositoryPath, message);
}

Result<void> GitService::fetch(const QString& repositoryPath, const QString& remoteName) const
{
    QStringList arguments;
    arguments << QStringLiteral("fetch");

    if (!remoteName.trimmed().isEmpty()) {
        arguments << remoteName.trimmed();
    }

    return toVoidResult(m_executor.run(arguments, repositoryPath));
}

Result<void> GitService::pull(const QString& repositoryPath) const
{
    return toVoidResult(m_executor.run(QStringList() << QStringLiteral("pull"), repositoryPath));
}

Result<void> GitService::push(const QString& repositoryPath,
                              const QString& remoteName,
                              const QString& branchName) const
{
    QStringList arguments;
    arguments << QStringLiteral("push");

    if (!remoteName.trimmed().isEmpty()) {
        arguments << remoteName.trimmed();
    }

    if (!branchName.trimmed().isEmpty()) {
        arguments << branchName.trimmed();
    }

    return toVoidResult(m_executor.run(arguments, repositoryPath));
}

// ============================================================================
// 仓库初始化与克隆
// ============================================================================

Result<void> GitService::init(const QString& path) const
{
    const QString cleanPath = Repository::normalizePath(path);

    if (cleanPath.isEmpty()) {
        return Result<void>::failure(QStringLiteral("Repository path cannot be empty."));
    }

    // git init <path> 会创建目录（如果不存在）并在其中初始化仓库
    return toVoidResult(m_executor.run(
        QStringList() << QStringLiteral("init") << cleanPath));
}

Result<void> GitService::clone(const QString& url, const QString& targetPath) const
{
    const QString cleanUrl = url.trimmed();

    if (cleanUrl.isEmpty()) {
        return Result<void>::failure(QStringLiteral("Clone URL cannot be empty."));
    }

    const QString cleanTarget = targetPath.trimmed();

    if (cleanTarget.isEmpty()) {
        return Result<void>::failure(QStringLiteral("Target path cannot be empty."));
    }

    return toVoidResult(m_executor.run(
        QStringList() << QStringLiteral("clone") << cleanUrl << cleanTarget));
}

Result<bool> GitService::isGitRepository(const QString& path) const
{
    return m_executor.isRepository(path);
}

// ============================================================================
// 分支管理
// ============================================================================

Result<void> GitService::createBranch(const QString& repoPath,
                                      const QString& branchName) const
{
    const QString cleanName = branchName.trimmed();

    if (cleanName.isEmpty()) {
        return Result<void>::failure(QStringLiteral("Branch name cannot be empty."));
    }

    return toVoidResult(m_executor.run(
        QStringList() << QStringLiteral("branch") << cleanName, repoPath));
}

Result<void> GitService::checkoutBranch(const QString& repoPath,
                                        const QString& branchName) const
{
    const QString cleanName = branchName.trimmed();

    if (cleanName.isEmpty()) {
        return Result<void>::failure(QStringLiteral("Branch name cannot be empty."));
    }

    return toVoidResult(m_executor.run(
        QStringList() << QStringLiteral("checkout") << cleanName, repoPath));
}

Result<void> GitService::deleteBranch(const QString& repoPath,
                                      const QString& branchName,
                                      bool force) const
{
    const QString cleanName = branchName.trimmed();

    if (cleanName.isEmpty()) {
        return Result<void>::failure(QStringLiteral("Branch name cannot be empty."));
    }

    QStringList arguments;
    arguments << QStringLiteral("branch");

    if (force) {
        arguments << QStringLiteral("-D");
    } else {
        arguments << QStringLiteral("-d");
    }

    arguments << cleanName;

    return toVoidResult(m_executor.run(arguments, repoPath));
}

Result<void> GitService::merge(const QString& repoPath,
                               const QString& branchName) const
{
    const QString cleanName = branchName.trimmed();

    if (cleanName.isEmpty()) {
        return Result<void>::failure(QStringLiteral("Branch name cannot be empty."));
    }

    return toVoidResult(m_executor.run(
        QStringList() << QStringLiteral("merge") << cleanName, repoPath));
}

Result<void> GitService::renameBranch(const QString& repoPath,
                                      const QString& oldName,
                                      const QString& newName) const
{
    const QString cleanOldName = oldName.trimmed();
    const QString cleanNewName = newName.trimmed();

    if (cleanOldName.isEmpty()) {
        return Result<void>::failure(QStringLiteral("Old branch name cannot be empty."));
    }

    if (cleanNewName.isEmpty()) {
        return Result<void>::failure(QStringLiteral("New branch name cannot be empty."));
    }

    return toVoidResult(m_executor.run(
        QStringList() << QStringLiteral("branch")
                      << QStringLiteral("-m")
                      << cleanOldName
                      << cleanNewName,
        repoPath));
}

// ============================================================================
// Remote 管理
// ============================================================================

Result<QStringList> GitService::listRemotes(const QString& repoPath) const
{
    const Result<GitCommandExecutor::CommandResult> result = m_executor.run(
        QStringList() << QStringLiteral("remote"), repoPath);

    if (result.isFailure()) {
        return Result<QStringList>::failure(result.errorMessage());
    }

    if (!result.value().isSuccess()) {
        return Result<QStringList>::failure(result.value().message());
    }

    const QStringList remotes = result.value().standardOutput
                                    .split(QLatin1Char('\n'), Qt::SkipEmptyParts);

    QStringList trimmedRemotes;
    trimmedRemotes.reserve(remotes.size());

    for (const QString& remote : remotes) {
        const QString trimmed = remote.trimmed();

        if (!trimmed.isEmpty()) {
            trimmedRemotes.append(trimmed);
        }
    }

    return Result<QStringList>::success(trimmedRemotes);
}

Result<void> GitService::addRemote(const QString& repoPath,
                                   const QString& name,
                                   const QString& url) const
{
    const QString cleanName = name.trimmed();
    const QString cleanUrl = url.trimmed();

    if (cleanName.isEmpty()) {
        return Result<void>::failure(QStringLiteral("Remote name cannot be empty."));
    }

    if (cleanUrl.isEmpty()) {
        return Result<void>::failure(QStringLiteral("Remote URL cannot be empty."));
    }

    return toVoidResult(m_executor.run(
        QStringList() << QStringLiteral("remote")
                      << QStringLiteral("add")
                      << cleanName
                      << cleanUrl,
        repoPath));
}

Result<void> GitService::removeRemote(const QString& repoPath,
                                      const QString& name) const
{
    const QString cleanName = name.trimmed();

    if (cleanName.isEmpty()) {
        return Result<void>::failure(QStringLiteral("Remote name cannot be empty."));
    }

    return toVoidResult(m_executor.run(
        QStringList() << QStringLiteral("remote")
                      << QStringLiteral("remove")
                      << cleanName,
        repoPath));
}

Result<std::vector<Remote>> GitService::remoteDetails(const QString& repoPath) const
{
    const Result<QString> result = m_executor.remoteVerbose(repoPath);

    if (result.isFailure()) {
        return Result<std::vector<Remote>>::failure(result.error());
    }

    std::vector<Remote> remotes;
    const QStringList lines = result.value().split(QLatin1Char('\n'), Qt::SkipEmptyParts);

    for (const QString& line : lines) {
        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty()) {
            continue;
        }

        // 格式: "<name>\t<url> (fetch)" 或 "<name>\t<url> (push)"
        const int tabIndex = trimmed.indexOf(QLatin1Char('\t'));
        if (tabIndex < 0) {
            continue;
        }

        const QString name = trimmed.left(tabIndex).trimmed();
        QString remainder = trimmed.mid(tabIndex + 1).trimmed();

        const bool isPush = remainder.endsWith(QStringLiteral(" (push)"));
        if (remainder.endsWith(QStringLiteral(" (fetch)"))) {
            remainder.chop(8);
        } else if (isPush) {
            remainder.chop(7);
        }
        const QString url = remainder.trimmed();

        if (name.isEmpty()) {
            continue;
        }

        // 若已存在同名 remote 则更新 pushUrl，否则新增
        auto it = std::find_if(remotes.begin(), remotes.end(),
                               [&name](const Remote& r) { return r.name() == name; });
        if (it != remotes.end()) {
            if (isPush) {
                it->setPushUrl(url);
            } else if (it->url().isEmpty()) {
                it->setUrl(url);
            }
        } else {
            Remote remote(name);
            if (isPush) {
                remote.setPushUrl(url);
            } else {
                remote.setUrl(url);
            }
            remotes.push_back(remote);
        }
    }

    return Result<std::vector<Remote>>::success(remotes);
}

Result<void> GitService::renameRemote(const QString& repoPath,
                                     const QString& oldName,
                                     const QString& newName) const
{
    const QString cleanOld = oldName.trimmed();
    if (cleanOld.isEmpty()) {
        return Result<void>::failure(
            Error::invalidArgument(QStringLiteral("Old remote name cannot be empty.")));
    }

    const QString cleanNew = newName.trimmed();
    if (cleanNew.isEmpty()) {
        return Result<void>::failure(
            Error::invalidArgument(QStringLiteral("New remote name cannot be empty.")));
    }

    return m_executor.remoteRename(repoPath, cleanOld, cleanNew);
}

Result<void> GitService::setRemoteUrl(const QString& repoPath,
                                     const QString& name,
                                     const QString& url) const
{
    const QString cleanName = name.trimmed();
    if (cleanName.isEmpty()) {
        return Result<void>::failure(
            Error::invalidArgument(QStringLiteral("Remote name cannot be empty.")));
    }

    const QString cleanUrl = url.trimmed();
    if (cleanUrl.isEmpty()) {
        return Result<void>::failure(
            Error::invalidArgument(QStringLiteral("Remote URL cannot be empty.")));
    }

    return m_executor.remoteSetUrl(repoPath, cleanName, cleanUrl);
}

// ============================================================================
// Stash 管理
// ============================================================================

Result<std::vector<Stash>> GitService::listStashes(const QString& repoPath) const
{
    const Result<QString> result = m_executor.stashList(repoPath);

    if (result.isFailure()) {
        return Result<std::vector<Stash>>::failure(result.error());
    }

    return Result<std::vector<Stash>>::success(parseStashListOutput(result.value()));
}

Result<void> GitService::createStash(const QString& repoPath, const QString& message) const
{
    const QString cleanMessage = message.trimmed();

    return m_executor.stashPush(repoPath, cleanMessage);
}

Result<void> GitService::applyStash(const QString& repoPath, int index) const
{
    if (index < 0) {
        return Result<void>::failure(QStringLiteral("Stash index cannot be negative."));
    }

    return m_executor.stashApply(repoPath, index);
}

Result<void> GitService::dropStash(const QString& repoPath, int index) const
{
    if (index < 0) {
        return Result<void>::failure(QStringLiteral("Stash index cannot be negative."));
    }

    return m_executor.stashDrop(repoPath, index);
}

Result<Diff> GitService::showStashDiff(const QString& repoPath, int index) const
{
    if (index < 0) {
        return Result<Diff>::failure(QStringLiteral("Stash index cannot be negative."));
    }

    const Result<QString> result = m_executor.stashDiff(repoPath, index);

    if (result.isFailure()) {
        return Result<Diff>::failure(result.error());
    }

    return Result<Diff>::success(Diff::fromUnifiedDiff(result.value()));
}
