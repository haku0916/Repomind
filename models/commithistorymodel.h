#ifndef COMMITHISTORYMODEL_H
#define COMMITHISTORYMODEL_H

#include "domain/commit.h"

#include <QAbstractListModel>
#include <QHash>
#include <QList>
#include <QModelIndex>
#include <QVariant>

class CommitHistoryModel : public QAbstractListModel
{
    Q_OBJECT

public:
    // 视图层可读取的自定义数据角色
    enum Role {
        CommitRole = Qt::UserRole + 1, // 完整 Commit 对象
        HashRole,                      // 完整提交哈希
        ShortHashRole,                 // 短提交哈希
        SummaryRole,                   // 提交摘要
        BodyRole,                      // 提交正文
        MessageRole,                   // 完整提交消息
        DisplayTitleRole,              // 用于界面展示的标题
        AuthorNameRole,                // 作者名称
        AuthorEmailRole,               // 作者邮箱
        AuthorDateRole,                // 作者时间
        AuthorDisplayRole,             // 用于界面展示的作者
        AuthorDateTextRole,            // 用于界面展示的作者时间
        CommitterNameRole,             // 提交者名称
        CommitterEmailRole,            // 提交者邮箱
        CommitterDateRole,             // 提交者时间
        ParentHashesRole,              // 父提交哈希列表
        ParentCountRole,               // 父提交数量
        ChangedFilesRole,              // 变更文件列表
        ChangedFileCountRole,          // 变更文件数量
        MergeCommitRole,               // 是否为合并提交
        HasBodyRole,                   // 是否包含正文
        ValidRole                      // 是否为有效提交
    };

public:
    // 创建提交历史列表模型
    explicit CommitHistoryModel(QObject* parent = nullptr);

    // 返回模型中的提交数量
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;

    // 返回指定索引和角色对应的数据
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    // 修改指定索引和角色对应的数据
    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;

    // 返回指定索引支持的交互标志
    Qt::ItemFlags flags(const QModelIndex& index) const override;

    // 返回自定义角色名称，便于 QML 或调试读取
    QHash<int, QByteArray> roleNames() const override;

    // 返回当前所有提交
    QList<Commit> commits() const;

    // 整体替换提交列表
    void setCommits(const QList<Commit>& commits);

    // 判断列表是否为空
    bool isEmpty() const;

    // 返回提交数量
    int count() const;

    // 返回指定行的提交；行无效时返回空对象
    Commit commitAt(int row) const;

    // 按完整或短哈希查找提交；找不到时返回空对象
    Commit commitForHash(const QString& hash) const;

    // 返回指定哈希提交对应的模型索引
    QModelIndex indexForHash(const QString& hash) const;

    // 返回指定哈希提交所在行号；找不到时返回 -1
    int indexOfHash(const QString& hash) const;

    // 判断列表中是否包含指定哈希的提交
    bool containsHash(const QString& hash) const;

    // 添加提交；如果哈希已存在则更新原有项
    void addCommit(const Commit& commit);

    // 更新哈希匹配的提交；找不到时返回 false
    bool updateCommit(const Commit& commit);

    // 新增或更新提交；更新返回 true，新增返回 false
    bool upsertCommit(const Commit& commit);

    // 移除指定行的提交
    bool removeCommitAt(int row);

    // 按完整或短哈希移除提交
    bool removeCommit(const QString& hash);

    // 清空提交列表
    void clear();

    // 返回所有合并提交
    QList<Commit> mergeCommits() const;

    // 返回包含指定文件路径的提交
    QList<Commit> commitsTouchingFile(const QString& filePath) const;

    // 返回合并提交数量
    int mergeCommitCount() const;

    // 返回最近一条提交；列表为空时返回空对象
    Commit latestCommit() const;

signals:
    // 提交列表发生结构或内容变化时发出
    void commitsChanged();

    // 新提交添加后发出
    void commitAdded(const Commit& commit);

    // 提交内容更新后发出
    void commitUpdated(const Commit& commit);

    // 提交移除后发出
    void commitRemoved(const QString& hash);

private:
    // 判断行号是否有效
    bool isValidRow(int row) const;

    // 通知指定行的所有角色已变化
    void emitCommitChanged(int row);

    // 规范化用于比较的提交哈希
    static QString normalizedHash(const QString& hash);

    // 判断提交哈希是否匹配完整或短哈希
    static bool hashMatches(const QString& commitHash, const QString& queryHash);

    // 规范化用于比较的文件路径
    static QString normalizedFilePath(const QString& filePath);

private:
    // 当前模型持有的提交列表
    QList<Commit> m_commits;
};

#endif // COMMITHISTORYMODEL_H
