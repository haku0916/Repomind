#include "MergeLineModel.h"

MergeLineModel::MergeLineModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int MergeLineModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) return 0;
    return static_cast<int>(m_lines.size());
}

QVariant MergeLineModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_lines.size())
        return {};

    const MergeLine& line = m_lines.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case TextRole:
        return line.text;
    case SourceRole:
        return static_cast<int>(line.source);
    case IsConflictRole:
        return line.isConflict;
    default:
        return {};
    }
}

QHash<int, QByteArray> MergeLineModel::roleNames() const
{
    QHash<int, QByteArray> roles = QAbstractListModel::roleNames();
    roles.insert(TextRole, "text");
    roles.insert(SourceRole, "source");
    roles.insert(IsConflictRole, "isConflict");
    return roles;
}

void MergeLineModel::setLines(const QList<MergeLine>& lines)
{
    beginResetModel();
    m_lines = lines;
    endResetModel();
}

void MergeLineModel::clear()
{
    if (m_lines.isEmpty()) return;
    beginResetModel();
    m_lines.clear();
    endResetModel();
}

MergeLineModel::MergeLine MergeLineModel::lineAt(int row) const
{
    if (row < 0 || row >= m_lines.size()) return {};
    return m_lines.at(row);
}

int MergeLineModel::count() const
{
    return m_lines.size();
}
