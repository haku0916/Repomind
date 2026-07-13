#include "mainwindow.h"
#include "branchespage.h"
#include "changespage.h"
#include "commitpanel.h"
#include "ConflictPage.h"
#include "diffviewer.h"
#include "historypage.h"
#include "repositorysidebar.h"
#include "RemoteSettingsPage.h"
#include "PullRequestsPage.h"
#include "StashPage.h"
#include "TerminalWidget.h"

#include <QAbstractItemModel>
#include <QAction>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeySequence>
#include <QLabel>
#include <QList>
#include <QListView>
#include <QMenu>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSizePolicy>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QTabBar>
#include <QToolBar>
#include <QVBoxLayout>
#include <QWidget>

namespace {
constexpr int SidebarWidth = 280;
constexpr int HeaderHeight = 88;

QLabel* createSectionLabel(const QString& text)
{
    auto* label = new QLabel(text);
    label->setObjectName(QStringLiteral("sectionLabel"));
    label->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    return label;
}

QFrame* createSeparator()
{
    auto* line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    return line;
}
}

// ========== 构造 / 析构 ==========

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
    m_openRepositoryAction(nullptr),
    m_cloneRepositoryAction(nullptr),
    m_refreshAction(nullptr),
    m_fetchAction(nullptr),
    m_pullAction(nullptr),
    m_pushAction(nullptr),
    m_preferencesAction(nullptr),
    m_loginAction(nullptr),
    m_repositoryNameLabel(nullptr),
    m_repositoryPathLabel(nullptr),
    m_repositoryBranchLabel(nullptr),
    m_statusLabel(nullptr),
    m_busyLabel(nullptr),
    m_loginStatusLabel(nullptr),
    m_rootSplitter(nullptr),
    m_repositorySidebar(nullptr),
    m_pageTabs(nullptr),
    m_pageStack(nullptr),
    m_changesPage(nullptr),
    m_conflictPage(nullptr),
    m_historyPage(nullptr),
    m_branchesPage(nullptr),
    m_stashPage(nullptr),
    m_remoteSettingsPage(nullptr),
    m_pullRequestsPage(nullptr),
    m_fileChangeListView(nullptr),
    m_commitHistoryListView(nullptr),
    m_diffPreview(nullptr),
    m_commitDetailView(nullptr),
    m_commitMessageEdit(nullptr),
    m_commitButton(nullptr),
    m_busy(false)
{
    setupUi();
}

MainWindow::~MainWindow()
{
}

// ========== Model setter ==========

void MainWindow::setRepositoryModel(QAbstractItemModel* model)
{
    m_repositorySidebar->setRepositoryModel(model);
}

QAbstractItemModel* MainWindow::repositoryModel() const
{
    return m_repositorySidebar->repositoryModel();
}

void MainWindow::setFileChangeModel(QAbstractItemModel* model)
{
    m_changesPage->setModel(model);
    // 保持旧成员同步（兼容外部可能通过指针直接使用的情况）
    m_fileChangeListView = m_changesPage->listView();
}

QAbstractItemModel* MainWindow::fileChangeModel() const
{
    return m_changesPage->model();
}

void MainWindow::setDiffLineModel(QAbstractItemModel* model)
{
    // DiffLineModel 被 ChangesPage 和 HistoryPage 共享
    m_changesPage->setDiffModel(model);
    m_historyPage->setDiffModel(model);
}

QAbstractItemModel* MainWindow::diffLineModel() const
{
    return m_changesPage->diffViewer()->model();
}

void MainWindow::setCommitHistoryModel(QAbstractItemModel* model)
{
    m_historyPage->setModel(model);
    // 保持旧成员同步
    m_commitHistoryListView = m_historyPage->listView();
}

QAbstractItemModel* MainWindow::commitHistoryModel() const
{
    return m_historyPage->model();
}

void MainWindow::setBranchListModel(QAbstractItemModel* model)
{
    m_branchesPage->setModel(model);
}

QAbstractItemModel* MainWindow::branchListModel() const
{
    return m_branchesPage->model();
}

void MainWindow::setStashListModel(QAbstractItemModel* model)
{
    m_stashPage->setModel(model);
}

QAbstractItemModel* MainWindow::stashListModel() const
{
    return m_stashPage->model();
}

void MainWindow::setRemoteListModel(QAbstractItemModel* model)
{
    if (m_remoteSettingsPage) {
        m_remoteSettingsPage->setModel(model);
    }
}

QAbstractItemModel* MainWindow::remoteListModel() const
{
    return m_remoteSettingsPage ? m_remoteSettingsPage->model() : nullptr;
}

void MainWindow::setTerminalModel(QAbstractItemModel* model)
{
    if (m_terminalWidget) {
        m_terminalWidget->setModel(model);
    }
}

ChangesPage* MainWindow::changesPage() const
{
    return m_changesPage;
}

ConflictPage* MainWindow::conflictPage() const
{
    return m_conflictPage;
}

void MainWindow::setPullRequestModel(QAbstractItemModel* model)
{
    if (m_pullRequestsPage) {
        m_pullRequestsPage->setModel(model);
    }
}

QAbstractItemModel* MainWindow::pullRequestModel() const
{
    return m_pullRequestsPage ? m_pullRequestsPage->model() : nullptr;
}

PullRequestsPage* MainWindow::pullRequestsPage() const
{
    return m_pullRequestsPage;
}
HistoryPage* MainWindow::historyPage() const
{
    return m_historyPage;
}

BranchesPage* MainWindow::branchesPage() const
{
    return m_branchesPage;
}

// ========== 仓库信息 ==========

void MainWindow::setCurrentRepository(const QString& name, const QString& path,
                                       const QString& branch, const QString& stateHint)
{
    m_currentRepositoryName = name.trimmed();
    m_currentRepositoryPath = path.trimmed();
    m_currentRepositoryBranch = branch.trimmed();

    // 如果传入了状态提示（如 "merging" / "rebasing"），追加到分支名后
    if (!stateHint.trimmed().isEmpty()) {
        m_currentRepositoryBranch = m_currentRepositoryBranch
            + QStringLiteral(" | ") + stateHint.trimmed();
    }

    updateRepositoryHeader();
}

QString MainWindow::currentRepositoryName() const
{
    return m_currentRepositoryName;
}

QString MainWindow::currentRepositoryPath() const
{
    return m_currentRepositoryPath;
}

// ========== 页面与状态 ==========

void MainWindow::setCurrentPage(Page page)
{
    const int index = static_cast<int>(page);
    if (index < 0 || index >= m_pageStack->count()) {
        return;
    }

    if (m_pageTabs->currentIndex() != index) {
        m_pageTabs->setCurrentIndex(index);
    }
    if (m_pageStack->currentIndex() != index) {
        m_pageStack->setCurrentIndex(index);
        emit pageChanged(index);
    }
}

MainWindow::Page MainWindow::currentPage() const
{
    return static_cast<Page>(m_pageStack->currentIndex());
}

void MainWindow::setStatusMessage(const QString& message, int timeoutMs)
{
    const QString cleanMessage = message.trimmed();
    m_statusLabel->setText(cleanMessage.isEmpty() ? tr("Ready") : cleanMessage);

    if (timeoutMs > 0) {
        statusBar()->showMessage(cleanMessage, timeoutMs);
    }
}

void MainWindow::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    updateBusyState();
}

bool MainWindow::isBusy() const
{
    return m_busy;
}

void MainWindow::setLoggedInUser(const QString& login)
{
    if (login.isEmpty()) {
        m_loginStatusLabel->setVisible(false);
        return;
    }
    m_loginStatusLabel->setText(QStringLiteral("GitHub: %1").arg(login));
    m_loginStatusLabel->setStyleSheet(QStringLiteral("color: #2da44e; font-weight: bold; padding-right: 12px;"));
    m_loginStatusLabel->setVisible(true);
}

void MainWindow::clearLoggedInUser()
{
    m_loginStatusLabel->setVisible(false);
}

// ========== 内部槽 ==========

void MainWindow::clearCommitMessage()
{
    if (m_changesPage && m_changesPage->commitPanel()) {
        m_changesPage->commitPanel()->clear();
    }
}

void MainWindow::setCommitDetail(const QString& detail)
{
    if (m_historyPage) {
        m_historyPage->setCommitDetail(detail);
    }
}

void MainWindow::handlePageTabChanged(int index)
{
    if (index < 0 || index >= m_pageStack->count()) {
        return;
    }
    if (m_pageStack->currentIndex() == index) {
        return;
    }

    m_pageStack->setCurrentIndex(index);
    emit pageChanged(index);
}

// ========== UI 搭建 ==========

void MainWindow::setupUi()
{
    setObjectName(QStringLiteral("MainWindow"));
    setWindowTitle(tr("RepoMind"));
    resize(1180, 760);

    setupActions();
    setupToolBar();
    setupCentralArea();
    setupStatusBar();
    updateRepositoryHeader();
    updateBusyState();
}

void MainWindow::setupActions()
{
    m_openRepositoryAction = new QAction(
        style()->standardIcon(QStyle::SP_DirOpenIcon), tr("Open"), this);
    m_openRepositoryAction->setShortcut(QKeySequence::Open);

    m_cloneRepositoryAction = new QAction(
        style()->standardIcon(QStyle::SP_DriveNetIcon), tr("Clone"), this);

    m_refreshAction = new QAction(
        style()->standardIcon(QStyle::SP_BrowserReload), tr("Refresh"), this);
    m_refreshAction->setShortcut(QKeySequence::Refresh);

    m_fetchAction = new QAction(
        style()->standardIcon(QStyle::SP_ArrowDown), tr("Fetch"), this);

    m_pullAction = new QAction(
        style()->standardIcon(QStyle::SP_ArrowDown), tr("Pull"), this);

    m_pushAction = new QAction(
        style()->standardIcon(QStyle::SP_ArrowUp), tr("Push"), this);

    m_preferencesAction = new QAction(
        style()->standardIcon(QStyle::SP_FileDialogDetailedView), tr("Preferences"), this);
    m_loginAction = new QAction(
        style()->standardIcon(QStyle::SP_ComputerIcon), tr("GitHub Login"), this);

    connect(m_openRepositoryAction, &QAction::triggered,
            this, &MainWindow::openRepositoryRequested);
    connect(m_cloneRepositoryAction, &QAction::triggered,
            this, &MainWindow::cloneRepositoryRequested);
    connect(m_refreshAction, &QAction::triggered,
            this, &MainWindow::refreshRequested);
    connect(m_fetchAction, &QAction::triggered,
            this, &MainWindow::fetchRequested);
    connect(m_pullAction, &QAction::triggered,
            this, &MainWindow::pullRequested);
    connect(m_pushAction, &QAction::triggered,
            this, &MainWindow::pushRequested);
    connect(m_preferencesAction, &QAction::triggered,
            this, &MainWindow::preferencesRequested);
    connect(m_loginAction, &QAction::triggered,
            this, &MainWindow::loginRequested);

    QMenu* fileMenu = menuBar()->addMenu(tr("File"));
    fileMenu->addAction(m_openRepositoryAction);
    fileMenu->addAction(m_cloneRepositoryAction);
    fileMenu->addSeparator();
    fileMenu->addAction(m_preferencesAction);

    QMenu* repositoryMenu = menuBar()->addMenu(tr("Repository"));
    repositoryMenu->addAction(m_refreshAction);
    repositoryMenu->addSeparator();
    repositoryMenu->addAction(m_fetchAction);
    repositoryMenu->addAction(m_pullAction);
    repositoryMenu->addAction(m_pushAction);

    QMenu* gitHubMenu = menuBar()->addMenu(tr("GitHub"));
    gitHubMenu->addAction(m_loginAction);
}

void MainWindow::setupToolBar()
{
    QToolBar* toolBar = addToolBar(tr("Main"));
    toolBar->setObjectName(QStringLiteral("mainToolBar"));
    toolBar->setMovable(false);
    toolBar->addAction(m_openRepositoryAction);
    toolBar->addAction(m_cloneRepositoryAction);
    toolBar->addSeparator();
    toolBar->addAction(m_refreshAction);
    toolBar->addSeparator();
    toolBar->addAction(m_fetchAction);
    toolBar->addAction(m_pullAction);
    toolBar->addAction(m_pushAction);
    toolBar->addSeparator();
    toolBar->addAction(m_loginAction);
}

void MainWindow::setupCentralArea()
{
    auto* central = new QWidget(this);
    auto* rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // 仓库标题头
    auto* header = new QWidget(central);
    header->setObjectName(QStringLiteral("repositoryHeader"));
    header->setMinimumHeight(HeaderHeight);

    auto* headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(16, 10, 16, 10);
    headerLayout->setSpacing(4);

    m_repositoryNameLabel = new QLabel(header);
    m_repositoryNameLabel->setObjectName(QStringLiteral("repositoryNameLabel"));

    m_repositoryPathLabel = new QLabel(header);
    m_repositoryPathLabel->setObjectName(QStringLiteral("repositoryPathLabel"));
    m_repositoryPathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

    m_repositoryBranchLabel = new QLabel(header);
    m_repositoryBranchLabel->setObjectName(QStringLiteral("repositoryBranchLabel"));
    m_repositoryBranchLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

    headerLayout->addWidget(m_repositoryNameLabel);
    headerLayout->addWidget(m_repositoryPathLabel);
    headerLayout->addWidget(m_repositoryBranchLabel);

    // 左右分割器
    m_rootSplitter = new QSplitter(Qt::Horizontal, central);
    m_rootSplitter->setChildrenCollapsible(false);
    m_rootSplitter->addWidget(createRepositorySidebar());

    // 右侧内容区
    auto* content = new QWidget(m_rootSplitter);
    auto* contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(12, 12, 12, 12);
    contentLayout->setSpacing(10);

    m_pageTabs = new QTabBar(content);
    m_pageTabs->setExpanding(false);
    m_pageTabs->addTab(tr("Changes"));
    m_pageTabs->addTab(tr("History"));
    m_pageTabs->addTab(tr("Branches"));
    m_pageTabs->addTab(tr("Stashes"));
    m_pageTabs->addTab(tr("Conflicts"));
    m_pageTabs->addTab(tr("Remotes"));
    m_pageTabs->addTab(tr("Terminal"));
    m_pageTabs->addTab(tr("Pull Requests"));
    m_pageTabs->addTab(tr("Settings"));

    // ---- 使用独立页面组件 ----
    m_pageStack = new QStackedWidget(content);

    m_changesPage = new ChangesPage(m_pageStack);
    m_pageStack->addWidget(m_changesPage);

    m_historyPage = new HistoryPage(m_pageStack);
    m_pageStack->addWidget(m_historyPage);

    m_branchesPage = new BranchesPage(m_pageStack);
    m_pageStack->addWidget(m_branchesPage);

    m_stashPage = new StashPage(m_pageStack);
    m_pageStack->addWidget(m_stashPage);
    m_conflictPage = new ConflictPage(m_pageStack);
    m_pageStack->addWidget(m_conflictPage);

    m_remoteSettingsPage = new RemoteSettingsPage(m_pageStack);
    m_pageStack->addWidget(m_remoteSettingsPage);

    m_terminalWidget = new TerminalWidget(m_pageStack);
    m_pageStack->addWidget(m_terminalWidget);
    m_pullRequestsPage = new PullRequestsPage(m_pageStack);
    m_pageStack->addWidget(m_pullRequestsPage);

    m_pageStack->addWidget(createSettingsPage());

    // 保持兼容成员引用
    m_fileChangeListView = m_changesPage->listView();
    m_commitHistoryListView = m_historyPage->listView();
    m_diffPreview = nullptr;              // 不再使用 QPlainTextEdit 显示 diff
    m_commitDetailView = nullptr;         // 由 HistoryPage 内部管理
    m_commitMessageEdit = nullptr;        // 由 CommitPanel 内部管理
    m_commitButton = nullptr;             // 由 CommitPanel 内部管理

    contentLayout->addWidget(m_pageTabs);
    contentLayout->addWidget(m_pageStack, 1);

    m_rootSplitter->addWidget(content);
    m_rootSplitter->setStretchFactor(0, 0);
    m_rootSplitter->setStretchFactor(1, 1);
    m_rootSplitter->setSizes(QList<int>() << SidebarWidth << 900);

    rootLayout->addWidget(header);
    rootLayout->addWidget(createSeparator());
    rootLayout->addWidget(m_rootSplitter, 1);

    setCentralWidget(central);

    // ---- 页面切换 ----
    connect(m_pageTabs, &QTabBar::currentChanged,
            this, &MainWindow::handlePageTabChanged);

    // ---- 从子组件转发信号到 MainWindow ----

    // ChangesPage → MainWindow
    connect(m_changesPage, &ChangesPage::fileActivated,
            this, &MainWindow::fileChangeActivated);

    connect(m_changesPage, &ChangesPage::stageRequested,
            this, &MainWindow::stageRequested);
    connect(m_changesPage, &ChangesPage::unstageRequested,
            this, &MainWindow::unstageRequested);
    connect(m_changesPage, &ChangesPage::stageAllRequested,
            this, &MainWindow::stageAllRequested);
    connect(m_changesPage, &ChangesPage::unstageAllRequested,
            this, &MainWindow::unstageAllRequested);

    connect(m_changesPage->commitPanel(), &CommitPanel::commitRequested,
            this, &MainWindow::commitRequested);

    // HistoryPage → MainWindow
    connect(m_historyPage, &HistoryPage::commitSelected,
            this, &MainWindow::commitActivated);

    // BranchesPage → MainWindow
    connect(m_branchesPage, &BranchesPage::createBranchRequested,
            this, &MainWindow::createBranchRequested);
    connect(m_branchesPage, &BranchesPage::deleteBranchRequested,
            this, &MainWindow::deleteBranchRequested);
    connect(m_branchesPage, &BranchesPage::checkoutRequested,
            this, &MainWindow::checkoutRequested);
    connect(m_branchesPage, &BranchesPage::mergeRequested,
            this, &MainWindow::mergeRequested);

    // StashPage → MainWindow
    connect(m_stashPage, &StashPage::saveStashRequested,
            this, &MainWindow::saveStashRequested);
    connect(m_stashPage, &StashPage::applyStashRequested,
            this, &MainWindow::applyStashRequested);
    connect(m_stashPage, &StashPage::dropStashRequested,
            this, &MainWindow::dropStashRequested);
    connect(m_stashPage, &StashPage::showDiffRequested,
            this, &MainWindow::showStashDiffRequested);
    connect(m_stashPage, &StashPage::refreshRequested,
            this, &MainWindow::refreshRequested);

    // RemoteSettingsPage → MainWindow
    connect(m_remoteSettingsPage, &RemoteSettingsPage::addRequested,
            this, &MainWindow::addRemoteRequested);
    connect(m_remoteSettingsPage, &RemoteSettingsPage::removeRequested,
            this, &MainWindow::removeRemoteRequested);
    connect(m_remoteSettingsPage, &RemoteSettingsPage::renameRequested,
            this, &MainWindow::renameRemoteRequested);
    connect(m_remoteSettingsPage, &RemoteSettingsPage::setUrlRequested,
            this, &MainWindow::setRemoteUrlRequested);

    // BranchesPage → MainWindow (Rebase)
    connect(m_branchesPage, &BranchesPage::rebaseRequested,
            this, &MainWindow::rebaseRequested);

    // PullRequestsPage → MainWindow
    connect(m_pullRequestsPage, &PullRequestsPage::createPullRequestRequested,
            this, &MainWindow::createPullRequestRequested);
    connect(m_pullRequestsPage, &PullRequestsPage::mergeRequested,
            this, &MainWindow::mergePullRequestRequested);
}

void MainWindow::setupStatusBar()
{
    m_statusLabel = new QLabel(tr("Ready"), this);
    m_busyLabel = new QLabel(tr("Ready"), this);
    m_loginStatusLabel = new QLabel(this);
    m_loginStatusLabel->setVisible(false);

    statusBar()->addWidget(m_statusLabel, 1);
    statusBar()->addPermanentWidget(m_loginStatusLabel);
    statusBar()->addPermanentWidget(m_busyLabel);
}

QWidget* MainWindow::createRepositorySidebar()
{
    m_repositorySidebar = new RepositorySidebar(this);
    m_repositorySidebar->setObjectName(QStringLiteral("repositorySidebar"));
    m_repositorySidebar->setMinimumWidth(220);
    m_repositorySidebar->setMaximumWidth(360);

    connect(m_repositorySidebar, &RepositorySidebar::openRepositoryRequested,
            m_openRepositoryAction, &QAction::trigger);
    connect(m_repositorySidebar, &RepositorySidebar::cloneRepositoryRequested,
            m_cloneRepositoryAction, &QAction::trigger);
    connect(m_repositorySidebar, &RepositorySidebar::refreshRequested,
            m_refreshAction, &QAction::trigger);
    connect(m_repositorySidebar, &RepositorySidebar::repositoryActivated,
            this, &MainWindow::repositoryActivated);
    connect(m_repositorySidebar, &RepositorySidebar::removeRepositoryRequested,
            this, &MainWindow::removeRepositoryRequested);
    connect(m_repositorySidebar, &RepositorySidebar::favoriteRepositoryRequested,
            this, &MainWindow::favoriteRepositoryRequested);

    return m_repositorySidebar;
}

QWidget* MainWindow::createSettingsPage()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto* label = createSectionLabel(tr("Settings"));
    auto* infoLabel = new QLabel(
        tr("Use File → Preferences to configure Git identity, default paths, and AI settings."), page);
    infoLabel->setWordWrap(true);

    layout->addWidget(label);
    layout->addWidget(infoLabel);
    layout->addStretch(1);

    return page;
}

// ========== 内部辅助 ==========

void MainWindow::updateRepositoryHeader()
{
    const bool hasRepository = !m_currentRepositoryName.isEmpty()
                               || !m_currentRepositoryPath.isEmpty();

    const QString name = !m_currentRepositoryName.isEmpty()
                             ? m_currentRepositoryName
                             : tr("No repository selected");

    const QString path = !m_currentRepositoryPath.isEmpty()
                             ? m_currentRepositoryPath
                             : tr("Open or clone a repository to begin.");
    const QString branch = hasRepository
                               ? tr("Branch: %1").arg(m_currentRepositoryBranch.isEmpty()
                                                         ? tr("detached HEAD")
                                                         : m_currentRepositoryBranch)
                               : tr("Branch: -");

    m_repositoryNameLabel->setText(name);
    m_repositoryPathLabel->setText(path);
    m_repositoryBranchLabel->setText(branch);
    m_refreshAction->setEnabled(hasRepository && !m_busy);
    m_fetchAction->setEnabled(hasRepository && !m_busy);
    m_pullAction->setEnabled(hasRepository && !m_busy);
    m_pushAction->setEnabled(hasRepository && !m_busy);
}

void MainWindow::updateBusyState()
{
    const bool hasRepository = !m_currentRepositoryName.isEmpty()
                               || !m_currentRepositoryPath.isEmpty();

    m_openRepositoryAction->setEnabled(!m_busy);
    m_cloneRepositoryAction->setEnabled(!m_busy);
    m_refreshAction->setEnabled(hasRepository && !m_busy);
    m_fetchAction->setEnabled(hasRepository && !m_busy);
    m_pullAction->setEnabled(hasRepository && !m_busy);
    m_pushAction->setEnabled(hasRepository && !m_busy);

    if (m_repositorySidebar) {
        m_repositorySidebar->setBusy(m_busy);
    }

    if (m_busyLabel) {
        m_busyLabel->setText(m_busy ? tr("Busy") : tr("Ready"));
    }
}
