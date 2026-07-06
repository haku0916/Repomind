#include "fileChange.h"

FileChange::FileChange()
    : m_status(Status::Unknown),
    m_stageState(StageState::Unknown)
{
}

FileChange::FileChange(const QString& path)
    : FileChange()
{
    setPath(path);
}

FileChange::FileChange(const QString& path, Status status)
    : FileChange(path)
{
    setStatus(status);
}

FileChange::FileChange(const QString& path, Status status, StageState stageState)
    : FileChange(path, status)
{
    setStageState(stageState);
}

QString FileChange::path() const
{
    return m_path;
}

void FileChange::setPath(const QString& path)
{
    m_path = cleanPath(path);
}

QString FileChange::oldPath() const
{
    return m_oldPath;
}

void FileChange::setOldPath(const QString& oldPath)
{
    m_oldPath = cleanPath(oldPath);
}

FileChange::Status FileChange::status() const
{
    return m_status;
}

void FileChange::setStatus(Status status)
{
    m_status = status;
}

FileChange::StageState FileChange::stageState() const
{
    return m_stageState;
}

void FileChange::setStageState(StageState stageState)
{
    m_stageState = stageState;
}

QString FileChange::indexStatus() const
{
    return m_indexStatus;
}

void FileChange::setIndexStatus(const QString& indexStatus)
{
    m_indexStatus = indexStatus.trimmed().left(1);
}

QString FileChange::worktreeStatus() const
{
    return m_worktreeStatus;
}

void FileChange::setWorktreeStatus(const QString& worktreeStatus)
{
    m_worktreeStatus = worktreeStatus.trimmed().left(1);
}

bool FileChange::isValid() const
{
    return !m_path.isEmpty();
}

bool FileChange::isStaged() const
{
    return m_stageState == StageState::Staged;
}

bool FileChange::isUnstaged() const
{
    return m_stageState == StageState::Unstaged;
}

bool FileChange::isPartiallyStaged() const
{
    return m_stageState == StageState::PartiallyStaged;
}

bool FileChange::isConflict() const
{
    return m_status == Status::Conflicted || m_stageState == StageState::Conflict;
}

bool FileChange::isDeleted() const
{
    return m_status == Status::Deleted;
}

bool FileChange::isRenamed() const
{
    return m_status == Status::Renamed;
}

bool FileChange::isUntracked() const
{
    return m_status == Status::Untracked;
}

bool FileChange::hasOldPath() const
{
    return !m_oldPath.isEmpty();
}

QString FileChange::displayPath() const
{
    if (isRenamed() && hasOldPath()) {
        return m_oldPath + QStringLiteral(" -> ") + m_path;
    }

    return m_path;
}

QString FileChange::statusText() const
{
    return statusToString(m_status);
}

QString FileChange::stageStateText() const
{
    return stageStateToString(m_stageState);
}

QString FileChange::porcelainCode() const
{
    const QString index = m_indexStatus.isEmpty() ? QStringLiteral(" ") : m_indexStatus.left(1);
    const QString worktree = m_worktreeStatus.isEmpty() ? QStringLiteral(" ") : m_worktreeStatus.left(1);

    return index + worktree;
}

FileChange::Status FileChange::statusFromPorcelain(const QString& code)
{
    const QString cleanCode = code.left(2);

    if (cleanCode == QStringLiteral("??")) {
        return Status::Untracked;
    }

    if (cleanCode == QStringLiteral("!!")) {
        return Status::Ignored;
    }

    if (cleanCode.contains(QLatin1Char('U'))) {
        return Status::Conflicted;
    }

    if (cleanCode == QStringLiteral("AA")
        || cleanCode == QStringLiteral("DD")
        || cleanCode == QStringLiteral("AU")
        || cleanCode == QStringLiteral("UA")
        || cleanCode == QStringLiteral("DU")
        || cleanCode == QStringLiteral("UD")) {
        return Status::Conflicted;
    }

    if (cleanCode.contains(QLatin1Char('R'))) {
        return Status::Renamed;
    }

    if (cleanCode.contains(QLatin1Char('C'))) {
        return Status::Copied;
    }

    if (cleanCode.contains(QLatin1Char('A'))) {
        return Status::Added;
    }

    if (cleanCode.contains(QLatin1Char('D'))) {
        return Status::Deleted;
    }

    if (cleanCode.contains(QLatin1Char('T'))) {
        return Status::TypeChanged;
    }

    if (cleanCode.contains(QLatin1Char('M'))) {
        return Status::Modified;
    }

    return Status::Unknown;
}

FileChange::StageState FileChange::stageStateFromPorcelain(const QString& code)
{
    const QString cleanCode = code.left(2);

    if (cleanCode.length() < 2) {
        return StageState::Unknown;
    }

    if (cleanCode == QStringLiteral("??")) {
        return StageState::Unstaged;
    }

    if (cleanCode.contains(QLatin1Char('U'))
        || cleanCode == QStringLiteral("AA")
        || cleanCode == QStringLiteral("DD")) {
        return StageState::Conflict;
    }

    const QChar indexStatus = cleanCode.at(0);
    const QChar worktreeStatus = cleanCode.at(1);

    const bool hasIndexChange = indexStatus != QLatin1Char(' ');
    const bool hasWorktreeChange = worktreeStatus != QLatin1Char(' ');

    if (hasIndexChange && hasWorktreeChange) {
        return StageState::PartiallyStaged;
    }

    if (hasIndexChange) {
        return StageState::Staged;
    }

    if (hasWorktreeChange) {
        return StageState::Unstaged;
    }

    return StageState::Unknown;
}

QString FileChange::statusToString(Status status)
{
    switch (status) {
    case Status::Added:
        return QStringLiteral("Added");
    case Status::Modified:
        return QStringLiteral("Modified");
    case Status::Deleted:
        return QStringLiteral("Deleted");
    case Status::Renamed:
        return QStringLiteral("Renamed");
    case Status::Copied:
        return QStringLiteral("Copied");
    case Status::TypeChanged:
        return QStringLiteral("Type changed");
    case Status::Untracked:
        return QStringLiteral("Untracked");
    case Status::Ignored:
        return QStringLiteral("Ignored");
    case Status::Conflicted:
        return QStringLiteral("Conflicted");
    case Status::Unknown:
    default:
        return QStringLiteral("Unknown");
    }
}

QString FileChange::stageStateToString(StageState stageState)
{
    switch (stageState) {
    case StageState::Unstaged:
        return QStringLiteral("Unstaged");
    case StageState::Staged:
        return QStringLiteral("Staged");
    case StageState::PartiallyStaged:
        return QStringLiteral("Partially staged");
    case StageState::Conflict:
        return QStringLiteral("Conflict");
    case StageState::Unknown:
    default:
        return QStringLiteral("Unknown");
    }
}

QString FileChange::cleanPath(const QString& path)
{
    QString clean = path.trimmed();
    clean.replace(QLatin1Char('\\'), QLatin1Char('/'));
    return clean;
}

bool FileChange::operator==(const FileChange& other) const
{
    return m_path == other.m_path
           && m_oldPath == other.m_oldPath
           && m_status == other.m_status
           && m_stageState == other.m_stageState;
}

bool FileChange::operator!=(const FileChange& other) const
{
    return !(*this == other);
}
