#include "commithistorymodel.h"

#include <Qt>

CommitHistoryModel::CommitHistoryModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int CommitHistoryModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }

    return m_commits.size();
}

QVariant CommitHistoryModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || !isValidRow(index.row())) {
        return QVariant();
    }

    const Commit& commit = m_commits.at(index.row());

    switch (role) {
    case Qt::DisplayRole:
    case DisplayTitleRole:
        return commit.displayTitle();
    case Qt::EditRole:
    case SummaryRole:
        return commit.summary();
    case Qt::ToolTipRole:
        return commit.message();
    case CommitRole:
        return QVariant::fromValue(commit);
    case HashRole:
        return commit.hash();
    case ShortHashRole:
        return commit.shortHash();
    case BodyRole:
        return commit.body();
    case MessageRole:
        return commit.message();
    case AuthorNameRole:
        return commit.authorName();
    case AuthorEmailRole:
        return commit.authorEmail();
    case AuthorDateRole:
        return commit.authorDate();
    case AuthorDisplayRole:
        return commit.displayAuthor();
    case AuthorDateTextRole:
        return commit.displayDate();
    case CommitterNameRole:
        return commit.committerName();
    case CommitterEmailRole:
        return commit.committerEmail();
    case CommitterDateRole:
        return commit.committerDate();
    case ParentHashesRole:
        return commit.parentHashes();
    case ParentCountRole:
        return commit.parentHashes().size();
    case ChangedFilesRole:
        return commit.changedFiles();
    case ChangedFileCountRole:
        return commit.changedFiles().size();
    case MergeCommitRole:
        return commit.isMergeCommit();
    case HasBodyRole:
        return commit.hasBody();
    case ValidRole:
        return commit.isValid();
    default:
        return QVariant();
    }
}

bool CommitHistoryModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (!index.isValid() || !isValidRow(index.row())) {
        return false;
    }

    Commit& commit = m_commits[index.row()];
    bool changed = false;

    switch (role) {
    case HashRole: {
        const QString hash = value.toString().trimmed();
        if (commit.hash() != hash) {
            commit.setHash(hash);
            changed = true;
        }
        break;
    }
    case Qt::EditRole:
    case SummaryRole: {
        const QString summary = value.toString().trimmed();
        if (commit.summary() != summary) {
            commit.setSummary(summary);
            changed = true;
        }
        break;
    }
    case BodyRole: {
        const QString body = value.toString().trimmed();
        if (commit.body() != body) {
            commit.setBody(body);
            changed = true;
        }
        break;
    }
    case MessageRole: {
        const QString message = value.toString();
        if (commit.message() != message.trimmed()) {
            commit.setMessage(message);
            changed = true;
        }
        break;
    }
    case AuthorNameRole: {
        const QString authorName = value.toString().trimmed();
        if (commit.authorName() != authorName) {
            commit.setAuthorName(authorName);
            changed = true;
        }
        break;
    }
    case AuthorEmailRole: {
        const QString authorEmail = value.toString().trimmed();
        if (commit.authorEmail() != authorEmail) {
            commit.setAuthorEmail(authorEmail);
            changed = true;
        }
        break;
    }
    case AuthorDateRole: {
        const QDateTime authorDate = value.toDateTime();
        if (commit.authorDate() != authorDate) {
            commit.setAuthorDate(authorDate);
            changed = true;
        }
        break;
    }
    case CommitterNameRole: {
        const QString committerName = value.toString().trimmed();
        if (commit.committerName() != committerName) {
            commit.setCommitterName(committerName);
            changed = true;
        }
        break;
    }
    case CommitterEmailRole: {
        const QString committerEmail = value.toString().trimmed();
        if (commit.committerEmail() != committerEmail) {
            commit.setCommitterEmail(committerEmail);
            changed = true;
        }
        break;
    }
    case CommitterDateRole: {
        const QDateTime committerDate = value.toDateTime();
        if (commit.committerDate() != committerDate) {
            commit.setCommitterDate(committerDate);
            changed = true;
        }
        break;
    }
    case ParentHashesRole: {
        const QStringList parentHashes = value.toStringList();
        if (commit.parentHashes() != parentHashes) {
            commit.setParentHashes(parentHashes);
            changed = true;
        }
        break;
    }
    case ChangedFilesRole: {
        const QStringList changedFiles = value.toStringList();
        if (commit.changedFiles() != changedFiles) {
            commit.setChangedFiles(changedFiles);
            changed = true;
        }
        break;
    }
    case CommitRole: {
        if (!value.canConvert<Commit>()) {
            return false;
        }

        commit = value.value<Commit>();
        changed = true;
        break;
    }
    default:
        return false;
    }

    if (!changed) {
        return false;
    }

    emitCommitChanged(index.row());
    return true;
}

Qt::ItemFlags CommitHistoryModel::flags(const QModelIndex& index) const
{
    if (!index.isValid() || !isValidRow(index.row())) {
        return Qt::NoItemFlags;
    }

    return Qt::ItemIsEnabled
           | Qt::ItemIsSelectable
           | Qt::ItemIsEditable;
}

QHash<int, QByteArray> CommitHistoryModel::roleNames() const
{
    QHash<int, QByteArray> roles = QAbstractListModel::roleNames();
    roles.insert(CommitRole, "commit");
    roles.insert(HashRole, "hash");
    roles.insert(ShortHashRole, "shortHash");
    roles.insert(SummaryRole, "summary");
    roles.insert(BodyRole, "body");
    roles.insert(MessageRole, "message");
    roles.insert(DisplayTitleRole, "displayTitle");
    roles.insert(AuthorNameRole, "authorName");
    roles.insert(AuthorEmailRole, "authorEmail");
    roles.insert(AuthorDateRole, "authorDate");
    roles.insert(AuthorDisplayRole, "authorDisplay");
    roles.insert(AuthorDateTextRole, "authorDateText");
    roles.insert(CommitterNameRole, "committerName");
    roles.insert(CommitterEmailRole, "committerEmail");
    roles.insert(CommitterDateRole, "committerDate");
    roles.insert(ParentHashesRole, "parentHashes");
    roles.insert(ParentCountRole, "parentCount");
    roles.insert(ChangedFilesRole, "changedFiles");
    roles.insert(ChangedFileCountRole, "changedFileCount");
    roles.insert(MergeCommitRole, "mergeCommit");
    roles.insert(HasBodyRole, "hasBody");
    roles.insert(ValidRole, "valid");
    return roles;
}

QList<Commit> CommitHistoryModel::commits() const
{
    return m_commits;
}

void CommitHistoryModel::setCommits(const QList<Commit>& commits)
{
    beginResetModel();

    m_commits.clear();

    for (const Commit& commit : commits) {
        if (!commit.isValid()) {
            continue;
        }

        const int existingRow = indexOfHash(commit.hash());

        if (existingRow >= 0) {
            m_commits[existingRow] = commit;
        } else {
            m_commits.append(commit);
        }
    }

    endResetModel();
    emit commitsChanged();
}

bool CommitHistoryModel::isEmpty() const
{
    return m_commits.isEmpty();
}

int CommitHistoryModel::count() const
{
    return m_commits.size();
}

Commit CommitHistoryModel::commitAt(int row) const
{
    if (!isValidRow(row)) {
        return Commit();
    }

    return m_commits.at(row);
}

Commit CommitHistoryModel::commitForHash(const QString& hash) const
{
    const int row = indexOfHash(hash);

    if (row < 0) {
        return Commit();
    }

    return m_commits.at(row);
}

QModelIndex CommitHistoryModel::indexForHash(const QString& hash) const
{
    const int row = indexOfHash(hash);

    if (row < 0) {
        return QModelIndex();
    }

    return index(row, 0);
}

int CommitHistoryModel::indexOfHash(const QString& hash) const
{
    const QString targetHash = normalizedHash(hash);

    if (targetHash.isEmpty()) {
        return -1;
    }

    for (int row = 0; row < m_commits.size(); ++row) {
        if (hashMatches(m_commits.at(row).hash(), targetHash)) {
            return row;
        }
    }

    return -1;
}

bool CommitHistoryModel::containsHash(const QString& hash) const
{
    return indexOfHash(hash) >= 0;
}

void CommitHistoryModel::addCommit(const Commit& commit)
{
    if (!commit.isValid()) {
        return;
    }

    const int existingRow = indexOfHash(commit.hash());

    if (existingRow >= 0) {
        m_commits[existingRow] = commit;
        emitCommitChanged(existingRow);
        return;
    }

    const int row = m_commits.size();
    beginInsertRows(QModelIndex(), row, row);
    m_commits.append(commit);
    endInsertRows();

    emit commitAdded(commit);
    emit commitsChanged();
}

bool CommitHistoryModel::updateCommit(const Commit& commit)
{
    const int row = indexOfHash(commit.hash());

    if (row < 0) {
        return false;
    }

    m_commits[row] = commit;
    emitCommitChanged(row);
    return true;
}

bool CommitHistoryModel::upsertCommit(const Commit& commit)
{
    const int row = indexOfHash(commit.hash());

    if (row >= 0) {
        m_commits[row] = commit;
        emitCommitChanged(row);
        return true;
    }

    addCommit(commit);
    return false;
}

bool CommitHistoryModel::removeCommitAt(int row)
{
    if (!isValidRow(row)) {
        return false;
    }

    const QString removedHash = m_commits.at(row).hash();

    beginRemoveRows(QModelIndex(), row, row);
    m_commits.removeAt(row);
    endRemoveRows();

    emit commitRemoved(removedHash);
    emit commitsChanged();
    return true;
}

bool CommitHistoryModel::removeCommit(const QString& hash)
{
    const int row = indexOfHash(hash);

    if (row < 0) {
        return false;
    }

    return removeCommitAt(row);
}

void CommitHistoryModel::clear()
{
    if (m_commits.isEmpty()) {
        return;
    }

    beginResetModel();
    m_commits.clear();
    endResetModel();

    emit commitsChanged();
}

QList<Commit> CommitHistoryModel::mergeCommits() const
{
    QList<Commit> commits;

    for (const Commit& commit : m_commits) {
        if (commit.isMergeCommit()) {
            commits.append(commit);
        }
    }

    return commits;
}

QList<Commit> CommitHistoryModel::commitsTouchingFile(const QString& filePath) const
{
    QList<Commit> commits;
    const QString targetPath = normalizedFilePath(filePath);

    if (targetPath.isEmpty()) {
        return commits;
    }

    for (const Commit& commit : m_commits) {
        const QStringList changedFiles = commit.changedFiles();

        for (const QString& changedFile : changedFiles) {
            if (normalizedFilePath(changedFile) == targetPath) {
                commits.append(commit);
                break;
            }
        }
    }

    return commits;
}

int CommitHistoryModel::mergeCommitCount() const
{
    int count = 0;

    for (const Commit& commit : m_commits) {
        if (commit.isMergeCommit()) {
            ++count;
        }
    }

    return count;
}

Commit CommitHistoryModel::latestCommit() const
{
    if (m_commits.isEmpty()) {
        return Commit();
    }

    return m_commits.first();
}

bool CommitHistoryModel::isValidRow(int row) const
{
    return row >= 0 && row < m_commits.size();
}

void CommitHistoryModel::emitCommitChanged(int row)
{
    if (!isValidRow(row)) {
        return;
    }

    const QModelIndex changedIndex = index(row, 0);
    emit dataChanged(changedIndex, changedIndex);
    emit commitUpdated(m_commits.at(row));
    emit commitsChanged();
}

QString CommitHistoryModel::normalizedHash(const QString& hash)
{
    return hash.trimmed().toLower();
}

bool CommitHistoryModel::hashMatches(const QString& commitHash, const QString& queryHash)
{
    const QString cleanCommitHash = normalizedHash(commitHash);
    const QString cleanQueryHash = normalizedHash(queryHash);

    if (cleanCommitHash.isEmpty() || cleanQueryHash.isEmpty()) {
        return false;
    }

    return cleanCommitHash == cleanQueryHash
           || cleanCommitHash.startsWith(cleanQueryHash)
           || cleanQueryHash.startsWith(cleanCommitHash);
}

QString CommitHistoryModel::normalizedFilePath(const QString& filePath)
{
    QString cleanPath = filePath.trimmed();
    cleanPath.replace(QLatin1Char('\\'), QLatin1Char('/'));
    return cleanPath;
}
