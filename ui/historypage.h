#ifndef HISTORYPAGE_H
#define HISTORYPAGE_H

#include <QWidget>

class QAbstractItemModel;
class QListView;
class QPlainTextEdit;
class QSplitter;
class CommitGraphModel;
class CommitGraphView;
class DiffViewer;

// 提交历史页面——提交列表 + 提交详情 + diff 查看器。
// 规范接口：setModel(CommitHistoryModel*)
// 信号：commitSelected(index), loadMoreRequested()
class HistoryPage : public QWidget
{
    Q_OBJECT

public:
    explicit HistoryPage(QWidget* parent = nullptr);

    // 设置提交历史列表数据源
    void setModel(QAbstractItemModel* model);

    // 返回提交历史模型
    QAbstractItemModel* model() const;

    // 设置 diff 数据源（查看选中提交的 diff）
    void setDiffModel(QAbstractItemModel* model);

    // 设置提交树形图模型
    void setGraphModel(CommitGraphModel* model);

    // 设置选中提交的详情文本
    void setCommitDetail(const QString& detail);

    // 返回组件（供外部设置样式）
    DiffViewer* diffViewer() const;
    CommitGraphView* graphView() const;
    QListView* listView() const;

signals:
    void commitSelected(const QModelIndex& index);
    void loadMoreRequested();

    // 右键菜单操作信号
    void checkoutCommitRequested(const QString& hash);
    void createBranchAtCommitRequested(const QString& hash);
    void resetToCommitRequested(const QString& hash, const QString& mode);
    void copyHashRequested(const QString& hash);

private slots:
    void handleGraphContextMenu(const QString& hash);

private:
    void setupUi();

    QListView* m_commitListView;
    QPlainTextEdit* m_commitDetailView;
    QSplitter* m_splitter;
    DiffViewer* m_diffViewer;
    CommitGraphView* m_graphView;
    QMenu* m_contextMenu = nullptr;
};

#endif // HISTORYPAGE_H
