#ifndef CONFLICTFILEMODEL_H
#define CONFLICTFILEMODEL_H

#include "domain/ConflictFile.h"

#include <QAbstractListModel>
#include <QModelIndex>
#include <QVariant>
#include <vector>

// 冲突文件列表模型，供 ConflictPage 展示冲突文件清单
class ConflictFileModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        FilePathRole = Qt::UserRole + 1,
        ConflictTypeRole,
        ConflictFileRole
    };

    explicit ConflictFileModel(QObject* parent = nullptr);

    // QAbstractListModel 接口
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    // 数据操作
    void setConflictFiles(const std::vector<ConflictFile>& files);
    ConflictFile conflictFileAt(int row) const;
    QString filePathAt(int row) const;
    void clear();
    int count() const;
    bool isEmpty() const;

    // 返回冲突文件路径列表
    QStringList filePaths() const;

signals:
    void conflictFilesChanged();

private:
    std::vector<ConflictFile> m_conflictFiles;
};

#endif // CONFLICTFILEMODEL_H
