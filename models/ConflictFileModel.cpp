#include "ConflictFileModel.h"

ConflictFileModel::ConflictFileModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int ConflictFileModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) return 0;
    return static_cast<int>(m_conflictFiles.size());
}

QVariant ConflictFileModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0
        || index.row() >= static_cast<int>(m_conflictFiles.size())) {
        return {};
    }

    const ConflictFile& cf = m_conflictFiles.at(index.row());

    switch (role) {
    case Qt::DisplayRole:
    case FilePathRole:
        return cf.path();
    case ConflictTypeRole:
        return cf.conflictType();
    case ConflictFileRole:
        return QVariant::fromValue(cf);
    default:
        return {};
    }
}

QHash<int, QByteArray> ConflictFileModel::roleNames() const
{
    QHash<int, QByteArray> roles = QAbstractListModel::roleNames();
    roles.insert(FilePathRole, "filePath");
    roles.insert(ConflictTypeRole, "conflictType");
    roles.insert(ConflictFileRole, "conflictFile");
    return roles;
}

void ConflictFileModel::setConflictFiles(const std::vector<ConflictFile>& files)
{
    beginResetModel();
    m_conflictFiles.clear();
    for (const auto& f : files) {
        if (f.isValid()) m_conflictFiles.push_back(f);
    }
    endResetModel();
    emit conflictFilesChanged();
}

ConflictFile ConflictFileModel::conflictFileAt(int row) const
{
    if (row < 0 || row >= static_cast<int>(m_conflictFiles.size()))
        return {};
    return m_conflictFiles.at(row);
}

QString ConflictFileModel::filePathAt(int row) const
{
    if (row < 0 || row >= static_cast<int>(m_conflictFiles.size()))
        return {};
    return m_conflictFiles.at(row).path();
}

void ConflictFileModel::clear()
{
    if (m_conflictFiles.empty()) return;
    beginResetModel();
    m_conflictFiles.clear();
    endResetModel();
    emit conflictFilesChanged();
}

int ConflictFileModel::count() const
{
    return static_cast<int>(m_conflictFiles.size());
}

bool ConflictFileModel::isEmpty() const
{
    return m_conflictFiles.empty();
}

QStringList ConflictFileModel::filePaths() const
{
    QStringList paths;
    for (const auto& f : m_conflictFiles)
        paths.append(f.path());
    return paths;
}
