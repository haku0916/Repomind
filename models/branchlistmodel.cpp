#include "branchlistmodel.h"

BranchListModel::BranchListModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int BranchListModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }

    return static_cast<int>(branches_.size());
}

QVariant BranchListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid()) {
        return QVariant();
    }

    const int row = index.row();
    if (row < 0 || row >= static_cast<int>(branches_.size())) {
        return QVariant();
    }

    const Branch& branch = branches_.at(row);

    switch (role) {
    case Qt::DisplayRole:
    case NameRole:
        return branch.displayName();
    case Qt::ToolTipRole:
        return branch.fullName().isEmpty() ? branch.name() : branch.fullName();
    case IsCurrentRole:
        return branch.isCurrent();
    case IsRemoteRole:
        return branch.isRemote();
    default:
        return QVariant();
    }
}

QHash<int, QByteArray> BranchListModel::roleNames() const
{
    QHash<int, QByteArray> roles = QAbstractListModel::roleNames();
    roles.insert(NameRole, "name");
    roles.insert(IsCurrentRole, "isCurrent");
    roles.insert(IsRemoteRole, "isRemote");
    return roles;
}

void BranchListModel::setBranches(const std::vector<Branch>& branches)
{
    beginResetModel();
    branches_ = branches;
    endResetModel();
}

Branch BranchListModel::branchAt(int row) const
{
    if (row < 0 || row >= static_cast<int>(branches_.size())) {
        return Branch();
    }

    return branches_.at(row);
}

QString BranchListModel::branchNameAt(int row) const
{
    return branchAt(row).name();
}

void BranchListModel::clear()
{
    if (branches_.empty()) {
        return;
    }

    beginResetModel();
    branches_.clear();
    endResetModel();
}
