#include "CommitGraphModel.h"

#include <QDateTime>
#include <QMap>

// 12 色调色板（Material Design 色系）
static const QColor s_palette[] = {
    QColor(0x42, 0xA5, 0xF5), // blue
    QColor(0xEF, 0x53, 0x50), // red
    QColor(0x66, 0xBB, 0x6A), // green
    QColor(0xFF, 0xA7, 0x26), // orange
    QColor(0xAB, 0x47, 0xBC), // purple
    QColor(0x26, 0xC6, 0xDA), // cyan
    QColor(0xEC, 0x40, 0x7A), // pink
    QColor(0x78, 0x90, 0x9C), // blue-grey
    QColor(0x8D, 0x6E, 0x63), // brown
    QColor(0x7C, 0xB3, 0x42), // light-green
    QColor(0x5C, 0x6B, 0xC0), // indigo
    QColor(0xFF, 0xCA, 0x28), // amber
};
static constexpr int kPaletteSize = 12;

CommitGraphModel::CommitGraphModel(QObject* parent)
    : QObject(parent), m_totalColumns(0)
{
}

void CommitGraphModel::buildLayout(const std::vector<Commit>& commits,
                                    const std::vector<Branch>& branches,
                                    const std::vector<Tag>& tags,
                                    const QString& headHash)
{
    m_nodes.clear();
    m_lines.clear();
    m_branchColorCache.clear();

    if (commits.empty()) return;

    // --- Step 1: hash → Commit 索引映射 ---
    QHash<QString, int> hashToIndex;
    for (int i = 0; i < static_cast<int>(commits.size()); ++i) {
        hashToIndex.insert(commits[i].hash(), i);
    }

    // --- Step 2: hash → branch labels / tag labels / isHEAD ---
    QHash<QString, QStringList> commitBranchLabels;
    QHash<QString, QStringList> commitTagLabels;
    QHash<QString, bool> commitIsHEAD;

    for (const Branch& b : branches) {
        if (!b.headCommitHash().isEmpty()) {
            commitBranchLabels[b.headCommitHash()].append(b.name());
            // 确保当前分支颜色已缓存
            if (!m_branchColorCache.contains(b.name())) {
                m_branchColorCache.insert(b.name(),
                    colorForIndex(static_cast<int>(m_branchColorCache.size())));
            }
        }
    }
    for (const Tag& t : tags) {
        if (t.isValid()) {
            commitTagLabels[t.targetHash()].append(t.name());
        }
    }
    if (!headHash.isEmpty()) {
        commitIsHEAD[headHash] = true;
    }

    // --- Step 3: 列分配算法 ---
    // 策略：每个提交尽量继承第一个 parent 的列号。
    // 新分支开新列。merge 节点占据 parent 中最小的列。
    // 同时跟踪每列的"活跃范围"用于绘制竖线。

    std::vector<int> commitColumn(commits.size(), -1);
    struct ColumnInfo { int activeFromRow; int activeToRow; };
    std::vector<ColumnInfo> columns;
    int nextCol = 0;

    auto allocColumn = [&](int rowHint) -> int {
        int c = nextCol++;
        columns.push_back({rowHint, rowHint});
        return c;
    };

    // 从最早到最新分配列（topo-order 下 index 大 = 早）
    for (int i = static_cast<int>(commits.size()) - 1; i >= 0; --i) {
        const Commit& c = commits[i];
        const auto& parents = c.parentHashes();

        if (parents.isEmpty()) {
            // 根提交：分配新列
            commitColumn[i] = allocColumn(i);
        } else {
            // 优先继承第一个已知 parent 的列
            int inheritedCol = -1;
            for (const QString& ph : parents) {
                auto it = hashToIndex.find(ph);
                if (it != hashToIndex.end() && commitColumn[it.value()] >= 0) {
                    inheritedCol = commitColumn[it.value()];
                    break;
                }
            }

            if (inheritedCol < 0) {
                // 所有 parent 都还没分配列（跨越多层的情况很少见）
                inheritedCol = allocColumn(i);
            }

            commitColumn[i] = inheritedCol;

            // 更新此列的活跃范围
            if (static_cast<size_t>(inheritedCol) < columns.size()) {
                columns[inheritedCol].activeFromRow = qMin(columns[inheritedCol].activeFromRow, i);
                columns[inheritedCol].activeToRow = qMax(columns[inheritedCol].activeToRow, i);
            }

            // 如果有多个 parent，为每个 parent 绘制汇聚线
            if (parents.size() > 1) {
                for (const QString& ph : parents) {
                    auto it = hashToIndex.find(ph);
                    if (it != hashToIndex.end() && commitColumn[it.value()] >= 0
                        && commitColumn[it.value()] != inheritedCol) {
                        CommitGraphLine line;
                        line.fromRow = it.value();
                        line.fromColumn = commitColumn[it.value()];
                        line.toRow = i;
                        line.toColumn = inheritedCol;
                        line.color = QColor(0x99, 0x99, 0x99); // 汇聚线灰色
                        m_lines.push_back(line);
                    }
                }
            }
        }
    }

    // --- Step 4: 生成节点列表 ---
    m_totalColumns = nextCol;
    m_nodes.reserve(commits.size());

    for (int i = 0; i < static_cast<int>(commits.size()); ++i) {
        const Commit& c = commits[i];

        CommitGraphNode node;
        node.row = i;
        node.column = commitColumn[i] >= 0 ? commitColumn[i] : 0;
        node.hash = c.hash();
        node.shortHash = c.shortHash(7);
        node.summary = c.summary();
        node.authorDate = c.authorDate();
        node.parentHashes = c.parentHashes();
        node.isMerge();

        auto blIt = commitBranchLabels.find(c.hash());
        if (blIt != commitBranchLabels.end()) node.branchLabels = blIt.value();

        auto tlIt = commitTagLabels.find(c.hash());
        if (tlIt != commitTagLabels.end()) node.tagLabels = tlIt.value();

        auto hdIt = commitIsHEAD.find(c.hash());
        if (hdIt != commitIsHEAD.end()) node.isHEAD = hdIt.value();

        m_nodes.push_back(node);
    }

    // --- Step 5: 生成竖线（同一列的父子节点之间） ---
    for (int col = 0; col < static_cast<int>(columns.size()); ++col) {
        const auto& ci = columns[col];
        QColor lineColor = colorForIndex(col);
        // 找到此列上所有连续的节点对
        for (int r = ci.activeFromRow; r < ci.activeToRow; ++r) {
            // 检查此列上 r 和 r+1 是否属于同一个分支线
            // 如果 r+1 的 parent 是 r 且在同列，则画竖线
            if (static_cast<size_t>(r + 1) < m_nodes.size()) {
                const auto& child = m_nodes[r + 1];
                bool sharesColumn = false;
                for (const QString& ph : child.parentHashes) {
                    auto pit = hashToIndex.find(ph);
                    if (pit != hashToIndex.end() && pit.value() == r
                        && commitColumn[r] == col && commitColumn[r + 1] == col) {
                        sharesColumn = true;
                        break;
                    }
                }
                if (sharesColumn) {
                    CommitGraphLine line;
                    line.fromRow = r;
                    line.fromColumn = col;
                    line.toRow = r + 1;
                    line.toColumn = col;
                    line.color = lineColor;
                    m_lines.push_back(line);
                }
            }
        }
    }

    emit layoutChanged();
}

const CommitGraphNode* CommitGraphModel::nodeAt(int row) const
{
    if (row < 0 || row >= static_cast<int>(m_nodes.size())) return nullptr;
    return &m_nodes[row];
}

QColor CommitGraphModel::branchColor(const QString& branchName) const
{
    if (m_branchColorCache.contains(branchName))
        return m_branchColorCache.value(branchName);
    QColor c = colorForIndex(m_branchColorCache.size());
    m_branchColorCache.insert(branchName, c);
    return c;
}

void CommitGraphModel::clear()
{
    m_nodes.clear();
    m_lines.clear();
    m_branchColorCache.clear();
    m_totalColumns = 0;
    emit layoutChanged();
}

QColor CommitGraphModel::colorForIndex(int index) const
{
    return s_palette[index % kPaletteSize];
}
