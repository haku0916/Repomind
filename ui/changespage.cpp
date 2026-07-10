#include "changespage.h"
#include "commitpanel.h"
#include "ConflictResolver.h"
#include "diffviewer.h"

#include <QAbstractItemModel>
#include <QLabel>
#include <QListView>
#include <QMenu>
#include <QSizePolicy>
#include <QSplitter>
#include <QStackedWidget>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>

ChangesPage::ChangesPage(QWidget* parent)
    : QWidget(parent),
    m_fileChangeListView(nullptr),
    m_stageAllButton(nullptr),
    m_unstageAllButton(nullptr),
    m_workArea(nullptr),
    m_rightPanelStack(nullptr),
    m_diffViewer(nullptr),
    m_conflictResolver(nullptr),
    m_commitPanel(nullptr)
{
    setupUi();
}

void ChangesPage::setModel(QAbstractItemModel* model)
{
    m_fileChangeListView->setModel(model);
}

QAbstractItemModel* ChangesPage::model() const
{
    return m_fileChangeListView->model();
}

void ChangesPage::setDiffModel(QAbstractItemModel* model)
{
    m_diffViewer->setModel(model);
}

DiffViewer* ChangesPage::diffViewer() const
{
    return m_diffViewer;
}

ConflictResolver* ChangesPage::conflictResolver() const
{
    return m_conflictResolver;
}

CommitPanel* ChangesPage::commitPanel() const
{
    return m_commitPanel;
}

QListView* ChangesPage::listView() const
{
    return m_fileChangeListView;
}

void ChangesPage::showConflictFile(const QString& repoPath, const QString& filePath)
{
    if (m_conflictResolver) {
        m_conflictResolver->loadFile(repoPath, filePath);
        m_rightPanelStack->setCurrentIndex(1); // ConflictResolver
    }
}

void ChangesPage::showDiffView()
{
    m_rightPanelStack->setCurrentIndex(0); // DiffViewer
}

void ChangesPage::setupUi()
{
    auto* pageLayout = new QVBoxLayout(this);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(10);

    // 上半部分：文件列表 + diff 查看器（左右分栏）
    m_workArea = new QSplitter(Qt::Horizontal, this);
    m_workArea->setChildrenCollapsible(false);

    // 左侧：文件变更列表
    auto* changesPanel = new QWidget(m_workArea);
    auto* changesLayout = new QVBoxLayout(changesPanel);
    changesLayout->setContentsMargins(0, 0, 0, 0);
    changesLayout->setSpacing(6);

    auto* changesHeader = new QHBoxLayout;
    auto* changesLabel = new QLabel(tr("Working Tree"), changesPanel);
    changesLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    m_stageAllButton = new QToolButton(changesPanel);
    m_stageAllButton->setToolTip(tr("Stage all changes"));
    m_stageAllButton->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));

    m_unstageAllButton = new QToolButton(changesPanel);
    m_unstageAllButton->setToolTip(tr("Unstage all changes"));
    m_unstageAllButton->setIcon(style()->standardIcon(QStyle::SP_MediaStop));

    changesHeader->addWidget(changesLabel, 1);
    changesHeader->addWidget(m_stageAllButton);
    changesHeader->addWidget(m_unstageAllButton);

    m_fileChangeListView = new QListView(changesPanel);
    m_fileChangeListView->setObjectName(QStringLiteral("fileChangeListView"));
    m_fileChangeListView->setAlternatingRowColors(true);
    m_fileChangeListView->setEditTriggers(QListView::NoEditTriggers);
    m_fileChangeListView->setContextMenuPolicy(Qt::CustomContextMenu);

    changesLayout->addLayout(changesHeader);
    changesLayout->addWidget(m_fileChangeListView, 1);

    // 右侧：Diff 查看器 + 冲突编辑器（QStackedWidget 切换）
    m_rightPanelStack = new QStackedWidget(m_workArea);

    m_diffViewer = new DiffViewer(m_rightPanelStack);
    m_diffViewer->setPlaceholderText(tr("Select a changed file to view diff"));
    m_rightPanelStack->addWidget(m_diffViewer); // index 0

    m_conflictResolver = new ConflictResolver(m_rightPanelStack);
    m_conflictResolver->setPlaceholderText(tr("Select a conflicted file to resolve"));
    m_rightPanelStack->addWidget(m_conflictResolver); // index 1

    m_rightPanelStack->setCurrentIndex(0); // 默认显示 DiffViewer

    m_workArea->addWidget(changesPanel);
    m_workArea->addWidget(m_rightPanelStack);
    m_workArea->setStretchFactor(0, 0);
    m_workArea->setStretchFactor(1, 1);
    m_workArea->setSizes({320, 650});

    // 下半部分：提交面板
    m_commitPanel = new CommitPanel(this);

    pageLayout->addWidget(m_workArea, 1);
    pageLayout->addWidget(m_commitPanel);

    // ---- 信号连接 ----
    connect(m_fileChangeListView, &QListView::activated,
            this, &ChangesPage::fileActivated);

    connect(m_fileChangeListView, &QListView::customContextMenuRequested,
            this, &ChangesPage::handleContextMenu);

    connect(m_stageAllButton, &QToolButton::clicked,
            this, &ChangesPage::stageAllRequested);

    connect(m_unstageAllButton, &QToolButton::clicked,
            this, &ChangesPage::unstageAllRequested);
}

void ChangesPage::handleContextMenu(const QPoint& pos)
{
    const QModelIndex index = m_fileChangeListView->indexAt(pos);
    if (!index.isValid()) {
        return;
    }

    QMenu menu(this);

    QAction* stageAction = menu.addAction(tr("Stage"));
    QAction* unstageAction = menu.addAction(tr("Unstage"));

    QAction* chosenAction = menu.exec(m_fileChangeListView->viewport()->mapToGlobal(pos));
    if (chosenAction == stageAction) {
        emit stageRequested(index);
    } else if (chosenAction == unstageAction) {
        emit unstageRequested(index);
    }
}
