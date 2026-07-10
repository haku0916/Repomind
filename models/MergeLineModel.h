#ifndef MERGELINEMODEL_H
#define MERGELINEMODEL_H

#include <QAbstractListModel>
#include <QList>
#include <QString>

// 三方合并行模型，每行来自 base/ours/theirs 其中一版
class MergeLineModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum LineSource {
        Base = 0,
        Ours,
        Theirs,
        Resolved
    };

    struct MergeLine {
        QString text;
        LineSource source = Base;
        bool isConflict = false;
    };

    enum Role {
        TextRole = Qt::UserRole + 1,
        SourceRole,
        IsConflictRole
    };

    explicit MergeLineModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setLines(const QList<MergeLine>& lines);
    void clear();

    MergeLine lineAt(int row) const;
    int count() const;

private:
    QList<MergeLine> m_lines;
};

#endif // MERGELINEMODEL_H
