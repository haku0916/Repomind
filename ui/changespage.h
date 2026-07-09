#ifndef CHANGESPAGE_H
#define CHANGESPAGE_H

#include <QWidget>

class QAbstractItemModel;
class QListView;
class QModelIndex;
class QPoint;
class QSortFilterProxyModel;
class QToolButton;
class CommitPanel;
class DiffViewer;
class QSplitter;

// 文件变更页面——文件列表 + diff 查看器 + 提交面板。
// 规范接口：setModel(FileChangeModel*)
// 信号：fileActivated, stageRequested, unstageRequested, stageAllRequested, unstageAllRequested
class ChangesPage : public QWidget
{
    Q_OBJECT

public:
    explicit ChangesPage(QWidget* parent = nullptr);

    // 设置文件变更列表数据源
    void setModel(QAbstractItemModel* model);

    // 返回文件变更模型
    QAbstractItemModel* model() const;

    // 设置 diff 数据源
    void setDiffModel(QAbstractItemModel* model);

    // 返回 DiffViewer 和 CommitPanel（供外部访问）
    DiffViewer* diffViewer() const;
    CommitPanel* commitPanel() const;

    // 返回文件列表视图
    QListView* listView() const;

signals:
    // 文件变更列表项被激活（点击/回车）
    void fileActivated(const QModelIndex& index);

    // 请求暂存指定文件
    void stageRequested(const QModelIndex& index);

    // 请求取消暂存指定文件
    void unstageRequested(const QModelIndex& index);

    // 请求暂存全部文件
    void stageAllRequested();

    // 请求取消暂存全部文件
    void unstageAllRequested();

private slots:
    void handleStagedContextMenu(const QPoint& pos);
    void handleUnstagedContextMenu(const QPoint& pos);

private:
    void setupUi();
    QModelIndex toSourceIndex(const QModelIndex& index) const;
    void emitFileActivated(const QModelIndex& index);

    QListView* m_stagedListView;
    QListView* m_unstagedListView;
    QSortFilterProxyModel* m_stagedProxyModel;
    QSortFilterProxyModel* m_unstagedProxyModel;
    QToolButton* m_stageAllButton;
    QToolButton* m_unstageAllButton;
    QSplitter* m_workArea;
    DiffViewer* m_diffViewer;
    CommitPanel* m_commitPanel;
};

#endif // CHANGESPAGE_H
