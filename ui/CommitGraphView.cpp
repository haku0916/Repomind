#include "CommitGraphView.h"
#include "models/CommitGraphModel.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScrollBar>
#include <QToolTip>

CommitGraphView::CommitGraphView(QWidget* parent)
    : QWidget(parent)
    , m_model(nullptr)
    , m_historyModel(nullptr)
    , m_hoveredRow(-1)
{
    setMouseTracking(true);
    setMinimumHeight(120);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void CommitGraphView::setModel(CommitGraphModel* model)
{
    if (m_model) {
        disconnect(m_model, nullptr, this, nullptr);
    }
    m_model = model;
    if (m_model) {
        connect(m_model, &CommitGraphModel::layoutChanged, this, [this]() {
            const int h = m_model->totalRows() * kRowHeight + kRowHeight + 10;
            setMinimumHeight(qMax(80, h));
            update();
        });
        const int h = m_model->totalRows() * kRowHeight + kRowHeight + 10;
        setMinimumHeight(qMax(80, h));
    }
    update();
}

void CommitGraphView::setCommitHistoryModel(CommitHistoryModel* model)
{
    m_historyModel = model;
}

int CommitGraphView::rowToY(int row) const
{
    return row * kRowHeight + kRowHeight;
}

int CommitGraphView::yToRow(int y) const
{
    return (y - 10 + kRowHeight / 2) / kRowHeight;
}

int CommitGraphView::colToX(int col) const
{
    return kLeftMargin + col * kColumnWidth + kColumnWidth / 2;
}

void CommitGraphView::computeVisibleRows(int& fromRow, int& toRow) const
{
    if (!m_model || m_model->totalRows() == 0) {
        fromRow = -1; toRow = -1; return;
    }
    fromRow = qMax(0, yToRow(0));
    toRow = qMin(m_model->totalRows() - 1, yToRow(height()) + 1);
}

// ---------- 绘制 ----------

void CommitGraphView::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(rect(), QColor(0xFF, 0xFF, 0xFF));

    if (!m_model || m_model->totalRows() == 0) {
        p.setPen(QColor(0x99, 0x99, 0x99));
        p.drawText(rect(), Qt::AlignCenter, QStringLiteral("No commit graph data"));
        return;
    }

    int fromRow, toRow;
    computeVisibleRows(fromRow, toRow);
    if (fromRow < 0) return;

    drawLines(p, fromRow, toRow);
    drawNodes(p, fromRow, toRow);
    drawBranchLabels(p, fromRow, toRow);
}

void CommitGraphView::drawLines(QPainter& p, int visibleFrom, int visibleTo)
{
    QPen pen;
    pen.setWidth(2);
    pen.setCapStyle(Qt::RoundCap);

    for (const auto& line : m_model->lines()) {
        if (line.fromRow > visibleTo + 5 || line.toRow < visibleFrom - 5) continue;
        pen.setColor(line.color);
        p.setPen(pen);

        if (line.fromColumn == line.toColumn) {
            // 竖线
            int y1 = rowToY(line.fromRow);
            int y2 = rowToY(line.toRow);
            int x = colToX(line.fromColumn);
            p.drawLine(x, y1, x, y2);
        } else {
            // 斜线
            int y1 = rowToY(line.fromRow);
            int y2 = rowToY(line.toRow);
            int x1 = colToX(line.fromColumn);
            int x2 = colToX(line.toColumn);
            QPainterPath path;
            path.moveTo(x1, y1);
            path.cubicTo(x1, (y1 + y2) / 2, x2, (y1 + y2) / 2, x2, y2);
            p.drawPath(path);
        }
    }
}

void CommitGraphView::drawNodes(QPainter& p, int visibleFrom, int visibleTo)
{
    p.setPen(Qt::NoPen);

    for (int row = visibleFrom; row <= visibleTo; ++row) {
        const auto* node = m_model->nodeAt(row);
        if (!node) continue;

        int cx = colToX(node->column);
        int cy = rowToY(row);

        // 节点圆
        QColor nodeColor = QColor(0x55, 0x55, 0x55); // 默认灰色
        if (!node->branchLabels.isEmpty()) {
            nodeColor = m_model->branchColor(node->branchLabels.first());
        }

        // HEAD 外圈
        if (node->isHEAD) {
            p.setBrush(QColor(0x4C, 0xAF, 0x50)); // green
            p.drawEllipse(QPointF(cx, cy), kNodeRadius + 2, kNodeRadius + 2);
        }

        // 主体
        if (row == m_hoveredRow) {
            p.setBrush(nodeColor.lighter(130));
            p.drawEllipse(QPointF(cx, cy), kNodeRadius + 1, kNodeRadius + 1);
        }

        p.setBrush(nodeColor);
        p.drawEllipse(QPointF(cx, cy), kNodeRadius, kNodeRadius);

        // 短哈希 + summary 文字
        int textX = kLeftMargin + m_model->totalColumns() * kColumnWidth + kColumnWidth;
        p.setPen(QColor(0x33, 0x33, 0x33));
        QFont font;
        font.setPixelSize(12);
        p.setFont(font);

        QString label = node->shortHash + QStringLiteral(" ") + node->summary.left(72);
        QRect textRect(textX, cy - 8, width() - textX - 8, 16);
        p.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, label);
    }
}

void CommitGraphView::drawBranchLabels(QPainter& p, int visibleFrom, int visibleTo)
{
    QFont font;
    font.setPixelSize(12);
    p.setFont(font);

    for (int row = visibleFrom; row <= visibleTo; ++row) {
        const auto* node = m_model->nodeAt(row);
        if (!node) continue;

        int labelX = kLeftMargin + m_model->totalColumns() * kColumnWidth + kColumnWidth;
        int cy = rowToY(row);

        // 分支标签
        int offsetX = 0;
        for (const QString& brName : node->branchLabels) {
            QColor bg = m_model->branchColor(brName);
            QString text = node->isHEAD && node->branchLabels.first() == brName
                ? QStringLiteral("HEAD -> ") + brName : brName;

            QFontMetrics fm(font);
            int textW = fm.horizontalAdvance(text) + 14;
            QRect r(labelX + offsetX, cy - 10, textW, 20);
            p.setPen(Qt::NoPen);
            p.setBrush(bg);
            p.drawRoundedRect(r, 5, 5);
            p.setPen(Qt::white);
            p.drawText(r.adjusted(1, 0, -1, 0), Qt::AlignCenter, text);
            offsetX += textW + 5;
        }

        // Tag 标签（黄色背景 + 深色文字）
        for (const QString& tName : node->tagLabels) {
            QFontMetrics fm(font);
            int textW = fm.horizontalAdvance(tName) + 12;
            QRect r(labelX + offsetX, cy - 10, textW, 20);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0xFF, 0xD5, 0x4F)); // brighter amber
            p.drawRoundedRect(r, 4, 4);
            p.setPen(QColor(0x33, 0x33, 0x33)); // dark text
            p.drawText(r.adjusted(1, 0, -1, 0), Qt::AlignCenter, tName);
            offsetX += textW + 5;
        }
    }
}

// ---------- 交互 ----------

void CommitGraphView::mousePressEvent(QMouseEvent* event)
{
    if (!m_model || event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    int row = yToRow(event->pos().y());
    const auto* node = m_model->nodeAt(row);
    if (node) {
        emit commitNodeClicked(node->hash);
    }
}

void CommitGraphView::mouseMoveEvent(QMouseEvent* event)
{
    int row = yToRow(event->pos().y());
    const auto* node = m_model->nodeAt(row);
    if (row != m_hoveredRow) {
        m_hoveredRow = row;
        update();
    }
    if (node) {
        QString tip = node->hash + QStringLiteral("\n")
                    + node->summary + QStringLiteral("\n")
                    + node->authorDate.toString(QStringLiteral("yyyy-MM-dd HH:mm"));
        if (node->isMerge()) tip += QStringLiteral("\n[Merge]");
        setToolTip(tip);
    } else {
        setToolTip(QString());
    }
}

void CommitGraphView::leaveEvent(QEvent*)
{
    m_hoveredRow = -1;
    update();
}
