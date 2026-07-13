#include "historypage.h"
#include "CommitGraphView.h"
#include "diffviewer.h"
#include "models/CommitGraphModel.h"
#include "models/commithistorymodel.h"

#include <QAbstractItemModel>
#include <QApplication>
#include <QClipboard>
#include <QCursor>
#include <QLabel>
#include <QListView>
#include <QMenu>
#include <QPlainTextEdit>
#include <QSizePolicy>
#include <QScrollArea>
#include <QSplitter>
#include <QVBoxLayout>

HistoryPage::HistoryPage(QWidget* parent)
    : QWidget(parent),
    m_commitListView(nullptr),
    m_commitDetailView(nullptr),
    m_splitter(nullptr),
    m_diffViewer(nullptr),
    m_graphView(nullptr)
{
    setupUi();
}

void HistoryPage::setModel(QAbstractItemModel* model)
{
    m_commitListView->setModel(model);
}

QAbstractItemModel* HistoryPage::model() const
{
    return m_commitListView->model();
}

void HistoryPage::setDiffModel(QAbstractItemModel* model)
{
    m_diffViewer->setModel(model);
}

void HistoryPage::setGraphModel(CommitGraphModel* model)
{
    m_graphView->setModel(model);
    // 同时将历史模型传给 graph view（用于点击节点同步列表）
    if (auto* histModel = qobject_cast<CommitHistoryModel*>(m_commitListView->model())) {
        m_graphView->setCommitHistoryModel(histModel);
    }
}

void HistoryPage::setCommitDetail(const QString& detail)
{
    m_commitDetailView->setPlainText(detail);
}

DiffViewer* HistoryPage::diffViewer() const
{
    return m_diffViewer;
}

CommitGraphView* HistoryPage::graphView() const
{
    return m_graphView;
}

QListView* HistoryPage::listView() const
{
    return m_commitListView;
}

void HistoryPage::setupUi()
{
    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(8);

    // 树形图面板（ScrollArea 包裹，内容超长时可上下滚动）
    auto* graphScrollArea = new QScrollArea(this);
    graphScrollArea->setWidgetResizable(false);
    graphScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    graphScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOn);

    m_graphView = new CommitGraphView(graphScrollArea);
    m_graphView->setObjectName(QStringLiteral("commitGraphView"));
    graphScrollArea->setWidget(m_graphView);

    // 整体分栏：上方树形图 + 下方列表/详情/diff
    m_splitter = new QSplitter(Qt::Vertical, this);
    m_splitter->setChildrenCollapsible(false);
    m_splitter->addWidget(graphScrollArea);

    // 上半部分：提交列表 + 详情（左右分栏）
    auto* topSplitter = new QSplitter(Qt::Horizontal, m_splitter);
    topSplitter->setChildrenCollapsible(false);

    // 左侧：提交列表
    auto* historyPanel = new QWidget(topSplitter);
    auto* historyLayout = new QVBoxLayout(historyPanel);
    historyLayout->setContentsMargins(0, 0, 0, 0);
    historyLayout->setSpacing(6);

    auto* historyLabel = new QLabel(tr("Commits"), historyPanel);
    historyLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    m_commitListView = new QListView(historyPanel);
    m_commitListView->setObjectName(QStringLiteral("commitHistoryListView"));
    m_commitListView->setAlternatingRowColors(true);
    m_commitListView->setEditTriggers(QListView::NoEditTriggers);

    historyLayout->addWidget(historyLabel);
    historyLayout->addWidget(m_commitListView, 1);

    // 右侧：提交详情
    auto* detailPanel = new QWidget(topSplitter);
    auto* detailLayout = new QVBoxLayout(detailPanel);
    detailLayout->setContentsMargins(0, 0, 0, 0);
    detailLayout->setSpacing(6);

    auto* detailLabel = new QLabel(tr("Details"), detailPanel);
    detailLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    m_commitDetailView = new QPlainTextEdit(detailPanel);
    m_commitDetailView->setObjectName(QStringLiteral("commitDetailView"));
    m_commitDetailView->setReadOnly(true);
    m_commitDetailView->setLineWrapMode(QPlainTextEdit::NoWrap);

    detailLayout->addWidget(detailLabel);
    detailLayout->addWidget(m_commitDetailView, 1);

    topSplitter->addWidget(historyPanel);
    topSplitter->addWidget(detailPanel);
    topSplitter->setStretchFactor(0, 0);
    topSplitter->setStretchFactor(1, 1);
    topSplitter->setSizes({420, 560});

    // 下半部分：DiffViewer
    m_diffViewer = new DiffViewer(m_splitter);
    m_diffViewer->setPlaceholderText(tr("Select a commit to view its diff"));

    m_splitter->addWidget(topSplitter);
    m_splitter->addWidget(m_diffViewer);
    m_splitter->setStretchFactor(0, 0);
    m_splitter->setStretchFactor(1, 1);

    rootLayout->addWidget(m_splitter, 1);

    // 默认：树形图占 30%，列表/详情/diff 占 70%
    m_splitter->setSizes({200, 560});

    // ---- 信号连接 ----
    connect(m_commitListView, &QListView::activated,
            this, &HistoryPage::commitSelected);
    connect(m_commitListView, &QListView::clicked,
            this, &HistoryPage::commitSelected);

    // 点击图中节点 → 同步下方列表
    connect(m_graphView, &CommitGraphView::commitNodeClicked, this,
            [this](const QString& hash) {
        if (auto* hm = qobject_cast<CommitHistoryModel*>(m_commitListView->model())) {
            QModelIndex idx = hm->indexForHash(hash);
            if (idx.isValid()) {
                m_commitListView->scrollTo(idx);
                m_commitListView->setCurrentIndex(idx);
                emit commitSelected(idx);
            }
        }
    });

    // 右键图中节点 → 弹出菜单
    connect(m_graphView, &CommitGraphView::commitNodeRightClicked,
            this, &HistoryPage::handleGraphContextMenu);
}

void HistoryPage::handleGraphContextMenu(const QString& hash) {
    const CommitGraphNode* found = nullptr;
    for (int r = 0; r < m_graphView->model()->totalRows(); ++r) {
        auto* n = m_graphView->model()->nodeAt(r);
        if (n && n->hash == hash) { found = n; break; }
    }
    if (!found) return;

    if (!m_contextMenu) m_contextMenu = new QMenu(this);
    m_contextMenu->clear();
    QAction* copyAction = m_contextMenu->addAction(tr("Copy Hash"));
    m_contextMenu->addSeparator();
    QAction* checkoutAction = m_contextMenu->addAction(tr("Checkout this commit"));
    QAction* branchAction  = m_contextMenu->addAction(tr("Create branch here..."));
    m_contextMenu->addSeparator();
    QAction* resetSoftAction = m_contextMenu->addAction(tr("Reset --soft to here"));
    QAction* resetHardAction = m_contextMenu->addAction(tr("Reset --hard to here"));

    QAction* chosen = m_contextMenu->exec(QCursor::pos());

    if (chosen == copyAction)        { QApplication::clipboard()->setText(hash); }
    else if (chosen == checkoutAction)  emit checkoutCommitRequested(hash);
    else if (chosen == branchAction)    emit createBranchAtCommitRequested(hash);
    else if (chosen == resetSoftAction) emit resetToCommitRequested(hash, QStringLiteral("soft"));
    else if (chosen == resetHardAction) emit resetToCommitRequested(hash, QStringLiteral("hard"));
}
