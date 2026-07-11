#ifndef COMMITGRAPHVIEW_H
#define COMMITGRAPHVIEW_H

#include <QScrollArea>
#include <QString>

class CommitGraphModel;
class CommitHistoryModel;

// 提交树形图控件——自绘图形视图，用 QPainter 绘制提交节点、分支线、
// 分支标签、tag 标注和 HEAD 指针。放在 HistoryPage 顶部。
class CommitGraphView : public QWidget
{
    Q_OBJECT

public:
    explicit CommitGraphView(QWidget* parent = nullptr);

    // 设置图形布局模型
    void setModel(CommitGraphModel* model);

    // 设置提交历史模型（用于点击节点时同步下方列表）
    void setCommitHistoryModel(CommitHistoryModel* model);

    // 获取当前模型
    CommitGraphModel* model() const { return m_model; }

signals:
    // 用户点击了某个提交节点
    void commitNodeClicked(const QString& hash);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    // 行号 → Y 坐标
    int rowToY(int row) const;

    // Y 坐标 → 行号
    int yToRow(int y) const;

    // 列号 → X 坐标（节点圆心的 X）
    int colToX(int col) const;

    // 绘制分支线
    void drawLines(QPainter& p, int visibleFromRow, int visibleToRow);

    // 绘制提交节点
    void drawNodes(QPainter& p, int visibleFromRow, int visibleToRow);

    // 绘制分支标签
    void drawBranchLabels(QPainter& p, int visibleFromRow, int visibleToRow);

    // 确定可见行范围
    void computeVisibleRows(int& fromRow, int& toRow) const;

    static constexpr int kRowHeight = 32;
    static constexpr int kColumnWidth = 18;
    static constexpr int kNodeRadius = 5;
    static constexpr int kLeftMargin = 8;
    static constexpr int kLabelHeight = 18;

    CommitGraphModel* m_model;
    CommitHistoryModel* m_historyModel;
    int m_hoveredRow;
};

#endif // COMMITGRAPHVIEW_H
