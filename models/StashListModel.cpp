#include "StashListModel.h"

StashListModel::StashListModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int StashListModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }

    return static_cast<int>(stashes_.size());
}

QVariant StashListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid()) {
        return QVariant();
    }

    const int row = index.row();
    if (row < 0 || row >= static_cast<int>(stashes_.size())) {
        return QVariant();
    }

    const Stash& stash = stashes_.at(row);

    switch (role) {
    case Qt::DisplayRole:
    case NameRole:
        return stash.displayName();
    case IndexRole:
        return stash.index();
    case MessageRole:
        return stash.message();
    case BranchRole:
        return stash.displayBranch();
    case Qt::ToolTipRole:
        return stash.message();
    default:
        return QVariant();
    }
}

QHash<int, QByteArray> StashListModel::roleNames() const
{
    QHash<int, QByteArray> roles = QAbstractListModel::roleNames();
    roles.insert(IndexRole, "stashIndex");
    roles.insert(NameRole, "name");
    roles.insert(MessageRole, "message");
    roles.insert(BranchRole, "branch");
    return roles;
}

void StashListModel::setStashes(const std::vector<Stash>& stashes)
{
    beginResetModel();
    stashes_ = stashes;
    endResetModel();
}

Stash StashListModel::stashAt(int row) const
{
    if (row < 0 || row >= static_cast<int>(stashes_.size())) {
        return Stash();
    }

    return stashes_.at(row);
}

int StashListModel::stashIndexAt(int row) const
{
    return stashAt(row).index();
}

void StashListModel::clear()
{
    if (stashes_.empty()) {
        return;
    }

    beginResetModel();
    stashes_.clear();
    endResetModel();
}
