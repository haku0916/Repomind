#include "historypage.h"
#include "diffviewer.h"

#include <QAbstractItemModel>
#include <QLabel>
#include <QListView>
#include <QPlainTextEdit>
#include <QSizePolicy>
#include <QSplitter>
#include <QVBoxLayout>

HistoryPage::HistoryPage(QWidget* parent)
    : QWidget(parent),
    m_commitListView(nullptr),
    m_commitDetailView(nullptr),
    m_splitter(nullptr),
    m_diffViewer(nullptr)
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

void HistoryPage::setCommitDetail(const QString& detail)
{
    m_commitDetailView->setPlainText(detail);
}

DiffViewer* HistoryPage::diffViewer() const
{
    return m_diffViewer;
}

QListView* HistoryPage::listView() const
{
    return m_commitListView;
}

void HistoryPage::setupUi()
{
    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(10);

    m_splitter = new QSplitter(Qt::Vertical, this);
    m_splitter->setChildrenCollapsible(false);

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

    // 下半部分：选中 commit 的 diff 查看器
    m_diffViewer = new DiffViewer(m_splitter);
    m_diffViewer->setPlaceholderText(tr("Select a commit to view its diff"));

    m_splitter->addWidget(topSplitter);
    m_splitter->addWidget(m_diffViewer);
    m_splitter->setStretchFactor(0, 0);
    m_splitter->setStretchFactor(1, 1);

    rootLayout->addWidget(m_splitter, 1);

    // ---- 信号连接 ----
    connect(m_commitListView, &QListView::activated,
            this, &HistoryPage::commitSelected);
    connect(m_commitListView, &QListView::clicked,
            this, &HistoryPage::commitSelected);
}
