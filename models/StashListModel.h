#ifndef STASHLISTMODEL_H
#define STASHLISTMODEL_H

#include "domain/Stash.h"

#include <QAbstractListModel>
#include <QHash>
#include <QModelIndex>
#include <QVariant>
#include <vector>

class StashListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        IndexRole = Qt::UserRole + 1,
        NameRole,
        MessageRole,
        BranchRole
    };

    explicit StashListModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setStashes(const std::vector<Stash>& stashes);
    Stash stashAt(int row) const;
    int stashIndexAt(int row) const;
    void clear();

private:
    std::vector<Stash> stashes_;
};

#endif // STASHLISTMODEL_H
