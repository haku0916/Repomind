#include "mainwindow.h"
#include "repositorysidebar.h"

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
constexpr int HeaderHeight = 72;
constexpr int CommitPanelHeight = 150;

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

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
    m_openRepositoryAction(nullptr),
    m_cloneRepositoryAction(nullptr),
    m_refreshAction(nullptr),
    m_fetchAction(nullptr),
    m_pullAction(nullptr),
    m_pushAction(nullptr),
    m_repositoryNameLabel(nullptr),
    m_repositoryPathLabel(nullptr),
    m_statusLabel(nullptr),
    m_busyLabel(nullptr),
    m_rootSplitter(nullptr),
    m_repositorySidebar(nullptr),
    m_pageTabs(nullptr),
    m_pageStack(nullptr),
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
    m_fileChangeListView->setModel(model);
}

QAbstractItemModel* MainWindow::fileChangeModel() const
{
    return m_fileChangeListView->model();
}

void MainWindow::setCommitHistoryModel(QAbstractItemModel* model)
{
    m_commitHistoryListView->setModel(model);
}

QAbstractItemModel* MainWindow::commitHistoryModel() const
{
    return m_commitHistoryListView->model();
}

void MainWindow::setCurrentRepository(const QString& name, const QString& path)
{
    m_currentRepositoryName = name.trimmed();
    m_currentRepositoryPath = path.trimmed();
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
        emit pageChanged(page);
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

void MainWindow::handlePageTabChanged(int index)
{
    if (index < 0 || index >= m_pageStack->count()) {
        return;
    }

    if (m_pageStack->currentIndex() == index) {
        return;
    }

    m_pageStack->setCurrentIndex(index);
    emit pageChanged(static_cast<Page>(index));
}

void MainWindow::handleCommitButtonClicked()
{
    const QString message = m_commitMessageEdit->toPlainText().trimmed();

    if (message.isEmpty()) {
        setStatusMessage(tr("Commit message cannot be empty."), 3000);
        return;
    }

    emit commitRequested(message);
}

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
    m_openRepositoryAction = new QAction(style()->standardIcon(QStyle::SP_DirOpenIcon),
                                         tr("Open"), this);
    m_openRepositoryAction->setShortcut(QKeySequence::Open);

    m_cloneRepositoryAction = new QAction(style()->standardIcon(QStyle::SP_DriveNetIcon),
                                          tr("Clone"), this);

    m_refreshAction = new QAction(style()->standardIcon(QStyle::SP_BrowserReload),
                                  tr("Refresh"), this);
    m_refreshAction->setShortcut(QKeySequence::Refresh);

    m_fetchAction = new QAction(style()->standardIcon(QStyle::SP_ArrowDown),
                                tr("Fetch"), this);

    m_pullAction = new QAction(style()->standardIcon(QStyle::SP_ArrowDown),
                               tr("Pull"), this);

    m_pushAction = new QAction(style()->standardIcon(QStyle::SP_ArrowUp),
                               tr("Push"), this);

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

    QMenu* fileMenu = menuBar()->addMenu(tr("File"));
    fileMenu->addAction(m_openRepositoryAction);
    fileMenu->addAction(m_cloneRepositoryAction);

    QMenu* repositoryMenu = menuBar()->addMenu(tr("Repository"));
    repositoryMenu->addAction(m_refreshAction);
    repositoryMenu->addSeparator();
    repositoryMenu->addAction(m_fetchAction);
    repositoryMenu->addAction(m_pullAction);
    repositoryMenu->addAction(m_pushAction);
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
}

void MainWindow::setupCentralArea()
{
    auto* central = new QWidget(this);
    auto* rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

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

    headerLayout->addWidget(m_repositoryNameLabel);
    headerLayout->addWidget(m_repositoryPathLabel);

    m_rootSplitter = new QSplitter(Qt::Horizontal, central);
    m_rootSplitter->setChildrenCollapsible(false);
    m_rootSplitter->addWidget(createRepositorySidebar());

    auto* content = new QWidget(m_rootSplitter);
    auto* contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(12, 12, 12, 12);
    contentLayout->setSpacing(10);

    m_pageTabs = new QTabBar(content);
    m_pageTabs->setExpanding(false);
    m_pageTabs->addTab(tr("Changes"));
    m_pageTabs->addTab(tr("History"));
    m_pageTabs->addTab(tr("Branches"));
    m_pageTabs->addTab(tr("Settings"));

    m_pageStack = new QStackedWidget(content);
    m_pageStack->addWidget(createChangesPage());
    m_pageStack->addWidget(createHistoryPage());
    m_pageStack->addWidget(createBranchesPage());
    m_pageStack->addWidget(createSettingsPage());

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

    connect(m_pageTabs, &QTabBar::currentChanged,
            this, &MainWindow::handlePageTabChanged);
}

void MainWindow::setupStatusBar()
{
    m_statusLabel = new QLabel(tr("Ready"), this);
    m_busyLabel = new QLabel(tr("Ready"), this);

    statusBar()->addWidget(m_statusLabel, 1);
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

QWidget* MainWindow::createChangesPage()
{
    auto* page = new QWidget(this);
    auto* pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(10);

    auto* workArea = new QSplitter(Qt::Horizontal, page);
    workArea->setChildrenCollapsible(false);

    auto* changesPanel = new QWidget(workArea);
    auto* changesLayout = new QVBoxLayout(changesPanel);
    changesLayout->setContentsMargins(0, 0, 0, 0);
    changesLayout->setSpacing(6);

    m_fileChangeListView = new QListView(changesPanel);
    m_fileChangeListView->setObjectName(QStringLiteral("fileChangeListView"));
    m_fileChangeListView->setAlternatingRowColors(true);
    m_fileChangeListView->setEditTriggers(QListView::NoEditTriggers);

    changesLayout->addWidget(createSectionLabel(tr("Working Tree")));
    changesLayout->addWidget(m_fileChangeListView, 1);

    auto* diffPanel = new QWidget(workArea);
    auto* diffLayout = new QVBoxLayout(diffPanel);
    diffLayout->setContentsMargins(0, 0, 0, 0);
    diffLayout->setSpacing(6);

    m_diffPreview = new QPlainTextEdit(diffPanel);
    m_diffPreview->setObjectName(QStringLiteral("diffPreview"));
    m_diffPreview->setReadOnly(true);
    m_diffPreview->setLineWrapMode(QPlainTextEdit::NoWrap);

    diffLayout->addWidget(createSectionLabel(tr("Diff")));
    diffLayout->addWidget(m_diffPreview, 1);

    workArea->addWidget(changesPanel);
    workArea->addWidget(diffPanel);
    workArea->setStretchFactor(0, 0);
    workArea->setStretchFactor(1, 1);
    workArea->setSizes(QList<int>() << 320 << 650);

    auto* commitPanel = new QWidget(page);
    commitPanel->setMinimumHeight(CommitPanelHeight);

    auto* commitLayout = new QVBoxLayout(commitPanel);
    commitLayout->setContentsMargins(0, 0, 0, 0);
    commitLayout->setSpacing(6);

    auto* commitHeaderLayout = new QHBoxLayout;
    commitHeaderLayout->setContentsMargins(0, 0, 0, 0);
    commitHeaderLayout->addWidget(createSectionLabel(tr("Commit Message")), 1);

    m_commitButton = new QPushButton(style()->standardIcon(QStyle::SP_DialogApplyButton),
                                     tr("Commit"), commitPanel);
    commitHeaderLayout->addWidget(m_commitButton);

    m_commitMessageEdit = new QPlainTextEdit(commitPanel);
    m_commitMessageEdit->setObjectName(QStringLiteral("commitMessageEdit"));
    m_commitMessageEdit->setMaximumBlockCount(200);

    commitLayout->addLayout(commitHeaderLayout);
    commitLayout->addWidget(m_commitMessageEdit, 1);

    pageLayout->addWidget(workArea, 1);
    pageLayout->addWidget(commitPanel);

    connect(m_fileChangeListView, &QListView::activated,
            this, &MainWindow::fileChangeActivated);
    connect(m_commitButton, &QPushButton::clicked,
            this, &MainWindow::handleCommitButtonClicked);
    connect(m_commitMessageEdit, &QPlainTextEdit::textChanged,
            this, &MainWindow::updateBusyState);

    return page;
}

QWidget* MainWindow::createHistoryPage()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);

    auto* splitter = new QSplitter(Qt::Horizontal, page);
    splitter->setChildrenCollapsible(false);

    auto* historyPanel = new QWidget(splitter);
    auto* historyLayout = new QVBoxLayout(historyPanel);
    historyLayout->setContentsMargins(0, 0, 0, 0);
    historyLayout->setSpacing(6);

    m_commitHistoryListView = new QListView(historyPanel);
    m_commitHistoryListView->setObjectName(QStringLiteral("commitHistoryListView"));
    m_commitHistoryListView->setAlternatingRowColors(true);
    m_commitHistoryListView->setEditTriggers(QListView::NoEditTriggers);

    historyLayout->addWidget(createSectionLabel(tr("Commits")));
    historyLayout->addWidget(m_commitHistoryListView, 1);

    auto* detailPanel = new QWidget(splitter);
    auto* detailLayout = new QVBoxLayout(detailPanel);
    detailLayout->setContentsMargins(0, 0, 0, 0);
    detailLayout->setSpacing(6);

    m_commitDetailView = new QPlainTextEdit(detailPanel);
    m_commitDetailView->setObjectName(QStringLiteral("commitDetailView"));
    m_commitDetailView->setReadOnly(true);
    m_commitDetailView->setLineWrapMode(QPlainTextEdit::NoWrap);

    detailLayout->addWidget(createSectionLabel(tr("Details")));
    detailLayout->addWidget(m_commitDetailView, 1);

    splitter->addWidget(historyPanel);
    splitter->addWidget(detailPanel);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes(QList<int>() << 420 << 560);

    layout->addWidget(splitter, 1);

    connect(m_commitHistoryListView, &QListView::activated,
            this, &MainWindow::commitActivated);

    return page;
}

QWidget* MainWindow::createBranchesPage()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto* label = createSectionLabel(tr("Branches"));
    auto* placeholder = new QPlainTextEdit(page);
    placeholder->setObjectName(QStringLiteral("branchesPlaceholder"));
    placeholder->setReadOnly(true);

    layout->addWidget(label);
    layout->addWidget(placeholder, 1);

    return page;
}

QWidget* MainWindow::createSettingsPage()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto* label = createSectionLabel(tr("Settings"));
    auto* placeholder = new QPlainTextEdit(page);
    placeholder->setObjectName(QStringLiteral("settingsPlaceholder"));
    placeholder->setReadOnly(true);

    layout->addWidget(label);
    layout->addWidget(placeholder, 1);

    return page;
}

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

    m_repositoryNameLabel->setText(name);
    m_repositoryPathLabel->setText(path);
    m_refreshAction->setEnabled(hasRepository && !m_busy);
    m_fetchAction->setEnabled(hasRepository && !m_busy);
    m_pullAction->setEnabled(hasRepository && !m_busy);
    m_pushAction->setEnabled(hasRepository && !m_busy);
}

void MainWindow::updateBusyState()
{
    const bool hasRepository = !m_currentRepositoryName.isEmpty()
                               || !m_currentRepositoryPath.isEmpty();
    const bool hasCommitMessage = m_commitMessageEdit
                                  && !m_commitMessageEdit->toPlainText().trimmed().isEmpty();

    m_openRepositoryAction->setEnabled(!m_busy);
    m_cloneRepositoryAction->setEnabled(!m_busy);
    m_refreshAction->setEnabled(hasRepository && !m_busy);
    m_fetchAction->setEnabled(hasRepository && !m_busy);
    m_pullAction->setEnabled(hasRepository && !m_busy);
    m_pushAction->setEnabled(hasRepository && !m_busy);

    if (m_repositorySidebar) {
        m_repositorySidebar->setBusy(m_busy);
    }

    if (m_commitButton) {
        m_commitButton->setEnabled(hasRepository && hasCommitMessage && !m_busy);
    }

    if (m_busyLabel) {
        m_busyLabel->setText(m_busy ? tr("Busy") : tr("Ready"));
    }
}
