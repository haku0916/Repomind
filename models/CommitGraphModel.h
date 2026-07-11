#ifndef COMMITGRAPHMODEL_H
#define COMMITGRAPHMODEL_H

#include "domain/branch.h"
#include "domain/commit.h"
#include "domain/Tag.h"

#include <QColor>
#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>
#include <vector>

// 图形中一个提交节点的布局信息
struct CommitGraphNode
{
    int row = 0;                  // 行号（0 = 最新提交，从上到下排列）
    int column = 0;               // 列号（每列代表一条分支线）
    QString hash;                 // 提交哈希
    QString shortHash;            // 7 位短哈希
    QString summary;              // 提交概要
    QDateTime authorDate;         // 作者时间
    QStringList branchLabels;     // 该节点上的分支标签列表
    QStringList tagLabels;        // 该节点上的 tag 标签列表
    bool isHEAD = false;          // HEAD 是否指向此提交
    QStringList parentHashes;     // 父提交哈希（用于绘制连接线）

    bool hasBranchLabels() const { return !branchLabels.isEmpty(); }
    bool hasTagLabels() const { return !tagLabels.isEmpty(); }
    bool isMerge() const { return parentHashes.size() > 1; }
};

// 分支线的线段——用于绘制竖线或斜线
struct CommitGraphLine
{
    int fromRow;     // 起始行
    int fromColumn;  // 起始列
    int toRow;       // 结束行
    int toColumn;    // 结束列
    QColor color;    // 线条颜色
};

// 提交图形布局模型——持有拓扑排序后的节点坐标和连线信息。
// 供 CommitGraphView 在 paintEvent 中读取并绘制。
class CommitGraphModel : public QObject
{
    Q_OBJECT

public:
    explicit CommitGraphModel(QObject* parent = nullptr);

    // 构建图形布局（Phase 1 核心算法）
    void buildLayout(const std::vector<Commit>& commits,
                     const std::vector<Branch>& branches,
                     const std::vector<Tag>& tags,
                     const QString& headHash);

    // 查询
    int totalRows() const { return static_cast<int>(m_nodes.size()); }
    int totalColumns() const { return m_totalColumns; }
    const CommitGraphNode* nodeAt(int row) const;
    const std::vector<CommitGraphLine>& lines() const { return m_lines; }

    // 分支颜色映射（供 View 使用）
    QColor branchColor(const QString& branchName) const;

    // 清空
    void clear();

signals:
    void layoutChanged();

private:
    // 颜色调色板
    QColor colorForIndex(int index) const;

    std::vector<CommitGraphNode> m_nodes;
    std::vector<CommitGraphLine> m_lines;
    int m_totalColumns = 0;
    mutable QHash<QString, QColor> m_branchColorCache;
};

#endif // COMMITGRAPHMODEL_H
