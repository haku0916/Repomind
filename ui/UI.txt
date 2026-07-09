=================================================================
UI 层技术文档
=================================================================

目录：E:/RepoMind/src/ui/
定位：用户界面层——Qt Widget 组件，通过 QAbstractItemModel 绑定数据，
      通过信号发送用户操作给 Controller。

=================================================================
一、设计思路
=================================================================

1.1 分层定位
-----------
  UI 位于 Controller 和 Model 之上：
    Model → Qt Model/View 自动刷新 → UI
    用户操作 → UI signal → Controller slot

  UI 层原则：
    - 只通过 QAbstractItemModel* 访问数据（不 include 具体 Model 类）
    - 不调用任何 Service 或 Controller 方法
    - 只发出信号，由外部 connect 到 Controller

1.2 文件清单（22 个文件）
--------------------------
  mainwindow.h / .cpp / .ui   — 主窗口
  repositorysidebar.h / .cpp  — 仓库侧边栏
  changespage.h / .cpp        — 文件变更页面
  historypage.h / .cpp        — 提交历史页面
  branchespage.h / .cpp       — 分支管理页面
  diffviewer.h / .cpp         — Diff 查看器
  commitpanel.h / .cpp        — 提交面板
  clonedialog.h / .cpp        — 克隆对话框
  preferencesdialog.h / .cpp  — 设置对话框
  toastmanager.h / .cpp       — 消息提示组件

=================================================================
二、MainWindow —— 主窗口
=================================================================

2.1 概述
-------
  继承 QMainWindow。包含顶部仓库标题头、左侧仓库侧边栏、
  右侧四页标签（Changes/History/Branches/Settings）、底部状态栏。

2.2 Model Setter（7 个）
-----------------------
  setRepositoryModel(QAbstractItemModel*)    → RepositorySidebar
  setFileChangeModel(QAbstractItemModel*)    → ChangesPage
  setDiffLineModel(QAbstractItemModel*)      → ChangesPage + HistoryPage（共享）
  setCommitHistoryModel(QAbstractItemModel*) → HistoryPage
  setBranchListModel(QAbstractItemModel*)    → BranchesPage

2.3 信号（17 个）
----------------
  仓库操作：
    openRepositoryRequested / cloneRepositoryRequested / refreshRequested
    fetchRequested / pullRequested / pushRequested
  列表激活：
    repositoryActivated / fileChangeActivated / commitActivated
  仓库右键：
    removeRepositoryRequested / favoriteRepositoryRequested
  分支操作（从 BranchesPage 转发）：
    createBranchRequested / deleteBranchRequested /
    checkoutRequested / mergeRequested
  暂存操作（从 ChangesPage 转发）：
    stageRequested / unstageRequested /
    stageAllRequested / unstageAllRequested
  导航：
    pageChanged(int)

2.4 页面枚举
----------
  ChangesPageIdx=0, HistoryPageIdx, BranchesPageIdx, SettingsPageIdx

2.5 内部子组件
------------
  RepositorySidebar* m_repositorySidebar
  ChangesPage* m_changesPage
  HistoryPage* m_historyPage
  BranchesPage* m_branchesPage
  QTabBar* m_pageTabs
  QStackedWidget* m_pageStack

=================================================================
三、RepositorySidebar —— 仓库侧边栏
=================================================================

3.1 概述
-------
  左侧面板。包含标题栏、过滤输入框、仓库列表、操作按钮，
  以及右键菜单（Open/Clone/Refresh/Favorite/Remove）。

3.2 接口
-------
  setRepositoryModel(QAbstractItemModel* model)
    设置源模型，通过 QSortFilterProxyModel 过滤。
    proxyModel 按 DisplayNameRole 不区分大小写过滤。

  QSortFilterProxyModel* proxyModel() const
  QListView* listView() const
  setCurrentRepositoryIndex(sourceIndex)
  currentRepositoryIndex() const
  setFilterText(text) / filterText()
  setBusy(bool) / isBusy()          — 禁用按钮
  setEmptyText(text) / emptyText()

3.3 信号（8 个）
--------------
  openRepositoryRequested / cloneRepositoryRequested / refreshRequested
  repositoryActivated / repositorySelectionChanged
  removeRepositoryRequested / favoriteRepositoryRequested
  filterTextChanged

=================================================================
四、ChangesPage —— 文件变更页面
=================================================================

4.1 概述
-------
  组合组件：文件列表(QListView) + DiffViewer + CommitPanel。
  布局：上半部分 QSplitter（左列表/右 diff），下半部分 CommitPanel。

4.2 接口
-------
  setModel(QAbstractItemModel*)        — 设置 FileChangeModel
  setDiffModel(QAbstractItemModel*)    — 设置 DiffLineModel
  DiffViewer* diffViewer() const
  CommitPanel* commitPanel() const
  QListView* listView() const

4.3 信号（5 个）
--------------
  fileActivated(index)
  stageRequested(index) / unstageRequested(index)
  stageAllRequested() / unstageAllRequested()

4.4 右键菜单
----------
  Stage / Unstage（对选中文件）

=================================================================
五、HistoryPage —— 提交历史页面
=================================================================

5.1 概述
-------
  组合组件：提交列表(QListView) + 详情面板(QPlainTextEdit) + DiffViewer。
  布局：上半部分 QSplitter（左列表/右详情），下半部分 DiffViewer。

5.2 接口
-------
  setModel(QAbstractItemModel*)        — 设置 CommitHistoryModel
  setDiffModel(QAbstractItemModel*)    — 设置 DiffLineModel
  setCommitDetail(const QString& detail)
  DiffViewer* diffViewer() const
  QListView* listView() const

5.3 信号（2 个）
--------------
  commitSelected(index)
  loadMoreRequested()              — 预留，触发加载更多

=================================================================
六、BranchesPage —— 分支管理页面
=================================================================

6.1 概述
-------
  分支列表(QListView) + 创建分支输入框 + "Create Branch" 按钮。
  右键菜单：Checkout / Merge into current / Delete。

6.2 接口
-------
  setModel(QAbstractItemModel*)    — 设置 BranchListModel
  QListView* listView() const

6.3 信号（5 个）
--------------
  branchSelected(index)
  createBranchRequested(name) / deleteBranchRequested(name)
  checkoutRequested(name) / mergeRequested(name)

=================================================================
七、DiffViewer —— Diff 查看器
=================================================================

7.1 概述
-------
  QTableView 包装。绑定 DiffLineModel，自动适配列宽，
  支持有数据/无数据占位切换。

7.2 接口
-------
  setModel(QAbstractItemModel* model)  — 有数据时显示表格，无数据时显示占位
  QAbstractItemModel* model() const
  QTableView* tableView() const
  void clear()
  void setPlaceholderText(const QString& text)

7.3 列宽
-------
  行号列固定 60px，内容列自动拉伸。

=================================================================
八、CommitPanel —— 提交面板
=================================================================

8.1 概述
-------
  提交消息输入框(QPlainTextEdit) + "Commit" 按钮(QPushButton)。
  按钮在消息为空时自动禁用。

8.2 接口
-------
  void setMessage(const QString& message)
  QString message() const
  void clear()
  void setCommitEnabled(bool enabled)
  void setReadOnly(bool readOnly)  — 隐藏提交按钮

8.3 信号（2 个）
--------------
  commitRequested(message)   — 仅在消息非空时发出
  messageChanged(text)

=================================================================
九、CloneDialog —— 克隆对话框
=================================================================

9.1 概述
-------
  QDialog。URL 输入 + 目标路径 + Browse 按钮。
  OK 按钮仅在 URL 和路径均非空时启用。

9.2 接口
-------
  setDefaultPath(path) / setUrl(url) / url()
  setTargetPath(path) / targetPath()

9.3 信号
-------
  cloneRequested(url, targetPath)  — 确认后发出

=================================================================
十、PreferencesDialog —— 设置对话框
==================================================================

10.1 概述
--------
  QDialog。默认仓库路径(Browse) + Git 用户名 + Git 邮箱。

10.2 接口
--------
  setDefaultRepositoryPath / defaultRepositoryPath
  setGitUserName / gitUserName
  setGitUserEmail / gitUserEmail

10.3 信号
--------
  settingsChanged()  — 确认后发出

=================================================================
十一、ToastManager —— 消息提示
==================================================================

11.1 概述
--------
  轻量级静态消息提示。在父窗口底部显示临时 QLabel，
  定时器到期后自动消失并 self-destruct。

11.2 静态方法
-----------
  showMessage(parent, message, timeoutMs=3000)   — 蓝色
  showError(parent, message, timeoutMs=5000)     — 红色
  showSuccess(parent, message, timeoutMs=3000)   — 绿色

11.3 实现细节
-----------
  - 每次调用创建新的 ToastManager 实例
  - QLabel 定位在父窗口底部居中
  - 使用 QTimer::singleShot 控制显示时长
  - 定时器到期 → hide + deleteLater
