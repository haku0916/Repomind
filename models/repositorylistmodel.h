#ifndef REPOSITORYLISTMODEL_H
#define REPOSITORYLISTMODEL_H

#include "domain/repository.h"

#include <QAbstractListModel>
#include <QHash>
#include <QList>
#include <QModelIndex>
#include <QVariant>

class RepositoryListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    // 视图层可读取的自定义数据角色
    enum Role {
        RepositoryRole = Qt::UserRole + 1, // 完整 Repository 对象
        IdRole,                            // 仓库唯一标识
        NameRole,                          // 仓库名称
        DisplayNameRole,                   // 用于界面展示的名称
        LocalPathRole,                     // 本地仓库路径
        CurrentBranchRole,                 // 当前分支
        DefaultBranchRole,                 // 默认分支
        RemoteNameRole,                    // 默认远程名
        RemoteUrlRole,                     // 默认远程地址
        ProviderRole,                      // 远程托管平台枚举值
        ProviderTextRole,                  // 远程托管平台文本
        StateRole,                         // 仓库状态枚举值
        StateTextRole,                     // 仓库状态文本
        LastOpenedAtRole,                  // 最近打开时间
        FavoriteRole,                      // 是否收藏
        ValidRole,                         // 是否为可用仓库
        MissingRole,                       // 是否路径缺失
        HasRemoteRole                      // 是否配置远程仓库
    };

public:
    // 创建仓库列表模型
    explicit RepositoryListModel(QObject* parent = nullptr);

    // 返回模型中的仓库数量
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;

    // 返回指定索引和角色对应的数据
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    // 修改指定索引和角色对应的数据
    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;

    // 返回指定索引支持的交互标志
    Qt::ItemFlags flags(const QModelIndex& index) const override;

    // 返回自定义角色名称，便于 QML 或调试读取
    QHash<int, QByteArray> roleNames() const override;

    // 返回当前所有仓库
    QList<Repository> repositories() const;

    // 整体替换仓库列表
    void setRepositories(const QList<Repository>& repositories);

    // 判断列表是否为空
    bool isEmpty() const;

    // 返回仓库数量
    int count() const;

    // 返回指定行的仓库；行无效时返回空对象
    Repository repositoryAt(int row) const;

    // 按本地路径查找仓库；找不到时返回空对象
    Repository repositoryForPath(const QString& localPath) const;

    // 返回指定路径仓库对应的模型索引
    QModelIndex indexForPath(const QString& localPath) const;

    // 返回指定路径仓库所在行号；找不到时返回 -1
    int indexOfPath(const QString& localPath) const;

    // 判断列表中是否包含指定路径的仓库
    bool containsPath(const QString& localPath) const;

    // 添加仓库；如果路径已存在则更新原有项
    void addRepository(const Repository& repository);

    // 更新路径匹配的仓库；找不到时返回 false
    bool updateRepository(const Repository& repository);

    // 新增或更新仓库；更新返回 true，新增返回 false
    bool upsertRepository(const Repository& repository);

    // 移除指定行的仓库
    bool removeRepositoryAt(int row);

    // 按本地路径移除仓库
    bool removeRepository(const QString& localPath);

    // 清空仓库列表
    void clear();

    // 设置指定路径仓库的收藏状态
    bool setFavorite(const QString& localPath, bool favorite);

signals:
    // 仓库列表发生结构或内容变化时发出
    void repositoriesChanged();

    // 新仓库添加后发出
    void repositoryAdded(const Repository& repository);

    // 仓库内容更新后发出
    void repositoryUpdated(const Repository& repository);

    // 仓库移除后发出
    void repositoryRemoved(const QString& localPath);

private:
    // 判断行号是否有效
    bool isValidRow(int row) const;

    // 通知指定行的所有角色已变化
    void emitRepositoryChanged(int row);

    // 规范化用于比较的仓库路径
    static QString normalizedPath(const QString& localPath);

private:
    // 当前模型持有的仓库列表
    QList<Repository> m_repositories;
};

#endif // REPOSITORYLISTMODEL_H
