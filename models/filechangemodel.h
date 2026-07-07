#ifndef FILECHANGEMODEL_H
#define FILECHANGEMODEL_H

#include "domain/filechange.h"

#include <QAbstractListModel>
#include <QHash>
#include <QList>
#include <QModelIndex>
#include <QVariant>

class FileChangeModel : public QAbstractListModel
{
    Q_OBJECT

public:
    // 视图层可读取的自定义数据角色
    enum Role {
        FileChangeRole = Qt::UserRole + 1, // 完整 FileChange 对象
        PathRole,                          // 当前文件路径
        OldPathRole,                       // 重命名前的旧路径
        DisplayPathRole,                   // 用于界面展示的路径
        StatusRole,                        // 文件变更状态枚举值
        StatusTextRole,                    // 文件变更状态文本
        StageStateRole,                    // 暂存状态枚举值
        StageStateTextRole,                // 暂存状态文本
        IndexStatusRole,                   // Git porcelain 第一列状态
        WorktreeStatusRole,                // Git porcelain 第二列状态
        PorcelainCodeRole,                 // Git porcelain 两字符状态码
        StagedRole,                        // 是否已暂存
        UnstagedRole,                      // 是否未暂存
        PartiallyStagedRole,               // 是否部分暂存
        ConflictRole,                      // 是否冲突
        DeletedRole,                       // 是否删除
        RenamedRole,                       // 是否重命名
        UntrackedRole,                     // 是否未追踪
        HasOldPathRole,                    // 是否存在旧路径
        ValidRole                          // 是否为有效变更项
    };

public:
    // 创建文件变更列表模型
    explicit FileChangeModel(QObject* parent = nullptr);

    // 返回模型中的文件变更数量
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;

    // 返回指定索引和角色对应的数据
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    // 修改指定索引和角色对应的数据
    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;

    // 返回指定索引支持的交互标志
    Qt::ItemFlags flags(const QModelIndex& index) const override;

    // 返回自定义角色名称，便于 QML 或调试读取
    QHash<int, QByteArray> roleNames() const override;

    // 返回当前所有文件变更
    QList<FileChange> fileChanges() const;

    // 整体替换文件变更列表
    void setFileChanges(const QList<FileChange>& fileChanges);

    // 判断列表是否为空
    bool isEmpty() const;

    // 返回文件变更数量
    int count() const;

    // 返回指定行的文件变更；行无效时返回空对象
    FileChange fileChangeAt(int row) const;

    // 按当前路径查找文件变更；找不到时返回空对象
    FileChange fileChangeForPath(const QString& path) const;

    // 返回指定路径文件变更对应的模型索引
    QModelIndex indexForPath(const QString& path) const;

    // 返回指定路径文件变更所在行号；找不到时返回 -1
    int indexOfPath(const QString& path) const;

    // 判断列表中是否包含指定路径的文件变更
    bool containsPath(const QString& path) const;

    // 添加文件变更；如果路径已存在则更新原有项
    void addFileChange(const FileChange& fileChange);

    // 更新路径匹配的文件变更；找不到时返回 false
    bool updateFileChange(const FileChange& fileChange);

    // 新增或更新文件变更；更新返回 true，新增返回 false
    bool upsertFileChange(const FileChange& fileChange);

    // 移除指定行的文件变更
    bool removeFileChangeAt(int row);

    // 按当前路径移除文件变更
    bool removeFileChange(const QString& path);

    // 清空文件变更列表
    void clear();

    // 返回所有已暂存文件变更
    QList<FileChange> stagedChanges() const;

    // 返回所有未暂存文件变更
    QList<FileChange> unstagedChanges() const;

    // 返回所有冲突文件变更
    QList<FileChange> conflictedChanges() const;

    // 返回已暂存文件变更数量
    int stagedCount() const;

    // 返回未暂存文件变更数量
    int unstagedCount() const;

    // 返回冲突文件变更数量
    int conflictedCount() const;

signals:
    // 文件变更列表发生结构或内容变化时发出
    void fileChangesChanged();

    // 新文件变更添加后发出
    void fileChangeAdded(const FileChange& fileChange);

    // 文件变更内容更新后发出
    void fileChangeUpdated(const FileChange& fileChange);

    // 文件变更移除后发出
    void fileChangeRemoved(const QString& path);

private:
    // 判断行号是否有效
    bool isValidRow(int row) const;

    // 通知指定行的所有角色已变化
    void emitFileChangeChanged(int row);

    // 规范化用于比较的文件路径
    static QString normalizedPath(const QString& path);

private:
    // 当前模型持有的文件变更列表
    QList<FileChange> m_fileChanges;
};

#endif // FILECHANGEMODEL_H
