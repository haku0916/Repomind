# GitDeskQt 架构指导

本文档整理 GitDeskQt 的核心模块职责、推荐目录结构，以及最小可运行版本（MVP）所需文件清单。

## 1\. 各模块功能表

|类 / 模块|作用|
|-|-|
|`Application`|程序入口封装，初始化服务、主题、数据库。|
|`AppContext`|全局依赖容器，保存 Service、Controller、配置。|
|`MainWindow`|主窗口，包含仓库列表、变更页、历史页、分支页。|
|`MainController`|主界面调度，切换仓库、页面、全局状态。|
|`RepositoryController`|打开、克隆、添加、移除本地仓库。|
|`ChangesController`|获取工作区变更、暂存、取消暂存、提交。|
|`HistoryController`|加载提交历史、提交详情、文件 diff。|
|`BranchController`|创建、切换、删除、合并分支。|
|`SyncController`|执行 fetch、pull、push、发布仓库等同步操作。|
|`PullRequestController`|加载 GitHub PR、创建 PR、查看 PR 状态。|
|`GitService`|对外提供统一 Git API。|
|`GitTaskRunner`|在线程池中执行耗时 Git 操作，避免阻塞 UI。|
|`GitCommandExecutor`|封装 `git status`、`git commit`、`git push` 等命令。|
|`GitRepositoryBackend`|如果使用 `libgit2`，这里封装底层仓库访问。|
|`GitHubApiClient`|调用 GitHub REST / GraphQL API。|
|`AuthService`|OAuth 登录、Token 刷新、账号状态维护。|
|`CredentialStore`|保存 Token，可接入系统 Keychain。|
|`SettingsService`|QSettings 封装，保存主题、默认路径、用户偏好。|
|`DatabaseService`|SQLite 初始化与迁移。|
|`RepositoryListModel`|左侧仓库列表模型，继承 `QAbstractListModel`。|
|`FileChangeModel`|文件变更列表模型。|
|`CommitHistoryModel`|提交历史模型。|
|`BranchListModel`|分支列表模型。|
|`DiffLineModel`|diff 行级展示模型。|

## 2\. 推荐目录结构

```text
GitDeskQt/
├─ CMakeLists.txt
├─ src/
│  ├─ main.cpp
│  ├─ app/
│  │  ├─ Application.h / Application.cpp
│  │  ├─ AppContext.h / AppContext.cpp
│  │  ├─ AppController.h / AppController.cpp
│  │  └─ AppSignals.h / AppSignals.cpp
│  ├─ domain/
│  │  ├─ Repository.h / Repository.cpp
│  │  ├─ Commit.h / Commit.cpp
│  │  ├─ Branch.h / Branch.cpp
│  │  ├─ Remote.h / Remote.cpp
│  │  ├─ FileChange.h / FileChange.cpp
│  │  ├─ Diff.h / Diff.cpp
│  │  ├─ PullRequest.h / PullRequest.cpp
│  │  ├─ Account.h / Account.cpp
│  │  └─ GitTypes.h
│  ├─ services/
│  │  ├─ GitService.h / GitService.cpp
│  │  ├─ GitTaskRunner.h / GitTaskRunner.cpp
│  │  ├─ RepositoryService.h / RepositoryService.cpp
│  │  ├─ SyncService.h / SyncService.cpp
│  │  ├─ GitHubApiClient.h / GitHubApiClient.cpp
│  │  ├─ AuthService.h / AuthService.cpp
│  │  ├─ CredentialStore.h / CredentialStore.cpp
│  │  ├─ SettingsService.h / SettingsService.cpp
│  │  ├─ DatabaseService.h / DatabaseService.cpp
│  │  └─ NotificationService.h / NotificationService.cpp
│  ├─ infrastructure/
│  │  ├─ GitCommandExecutor.h / GitCommandExecutor.cpp
│  │  ├─ GitRepositoryBackend.h / GitRepositoryBackend.cpp
│  │  ├─ HttpClient.h / HttpClient.cpp
│  │  ├─ SqliteStore.h / SqliteStore.cpp
│  │  ├─ Logger.h / Logger.cpp
│  │  ├─ Result.h
│  │  └─ Error.h / Error.cpp
│  ├─ controllers/
│  │  ├─ MainController.h / MainController.cpp
│  │  ├─ RepositoryController.h / RepositoryController.cpp
│  │  ├─ ChangesController.h / ChangesController.cpp
│  │  ├─ HistoryController.h / HistoryController.cpp
│  │  ├─ BranchController.h / BranchController.cpp
│  │  ├─ SyncController.h / SyncController.cpp
│  │  └─ PullRequestController.h / PullRequestController.cpp
│  ├─ models/
│  │  ├─ RepositoryListModel.h / RepositoryListModel.cpp
│  │  ├─ FileChangeModel.h / FileChangeModel.cpp
│  │  ├─ CommitHistoryModel.h / CommitHistoryModel.cpp
│  │  ├─ BranchListModel.h / BranchListModel.cpp
│  │  ├─ PullRequestModel.h / PullRequestModel.cpp
│  │  └─ DiffLineModel.h / DiffLineModel.cpp
│  └─ ui/
│     ├─ MainWindow.h / MainWindow.cpp
│     ├─ RepositorySidebar.h / RepositorySidebar.cpp
│     ├─ ChangesPage.h / ChangesPage.cpp
│     ├─ HistoryPage.h / HistoryPage.cpp
│     ├─ BranchesPage.h / BranchesPage.cpp
│     ├─ PullRequestsPage.h / PullRequestsPage.cpp
│     ├─ DiffViewer.h / DiffViewer.cpp
│     ├─ CommitPanel.h / CommitPanel.cpp
│     ├─ CloneDialog.h / CloneDialog.cpp
│     ├─ LoginDialog.h / LoginDialog.cpp
│     ├─ PreferencesDialog.h / PreferencesDialog.cpp
│     └─ ToastManager.h / ToastManager.cpp
```

## 3\. 最小可运行版本（MVP）

MVP 阶段建议优先实现仓库打开、变更查看、diff 展示、提交历史、基础配置与日志能力。下面按职责分组列出必要文件。

### 3.1 应用启动与全局上下文

|文件|作用|
|-|-|
|`main.cpp`|程序入口，创建 `QApplication`，初始化 `Application`，显示主窗口。|
|`Application.h/.cpp`|应用总启动器，负责初始化配置、日志、核心服务、主窗口。|
|`AppContext.h/.cpp`|全局上下文 / 依赖容器，保存 `GitService`、`SettingsService`、主 Controller 等共享对象。|

### 3.2 UI 界面

|文件|作用|
|-|-|
|`MainWindow.h/.cpp`|主窗口，负责整体布局：左侧仓库栏、顶部工具栏、中心页面区域。|
|`RepositorySidebar.h/.cpp`|左侧仓库列表，显示最近打开的仓库，支持切换仓库。|
|`ChangesPage.h/.cpp`|“变更”页面，显示修改文件列表、diff、提交区域。|
|`HistoryPage.h/.cpp`|“历史”页面，显示 commit 记录和单个 commit 详情。|
|`DiffViewer.h/.cpp`|展示文件 diff，高亮新增、删除、修改行。|
|`CommitPanel.h/.cpp`|提交面板，包含 commit message 输入框和提交按钮。|

### 3.3 Git 服务层

|文件|作用|
|-|-|
|`GitService.h/.cpp`|Git 操作统一入口，提供 `status`、`diff`、`commit`、`log` 等方法。|
|`GitTaskRunner.h/.cpp`|后台任务执行器，把耗时 Git 操作放到线程中，避免 UI 卡顿。|
|`GitCommandExecutor.h/.cpp`|真正执行 Git 命令，例如 `git status --porcelain`、`git diff`、`git log`。|

### 3.4 领域对象

|文件|作用|
|-|-|
|`Repository.h/.cpp`|表示一个本地仓库，包含路径、名称、当前分支、远程地址。|
|`Commit.h/.cpp`|表示一次提交，包含 hash、作者、时间、message、变更文件。|
|`Branch.h/.cpp`|表示 Git 分支，包含分支名、是否当前分支、是否远程分支。|
|`FileChange.h/.cpp`|表示一个变更文件，包含路径、状态：新增、修改、删除、重命名等。|
|`Diff.h/.cpp`|表示 diff 内容，可包含文件级 diff、行级 diff、增删标记。|

### 3.5 Qt 模型

|文件|作用|
|-|-|
|`RepositoryListModel.h/.cpp`|给左侧仓库列表使用，继承 `QAbstractListModel`。|
|`FileChangeModel.h/.cpp`|给变更文件列表使用，展示哪些文件被修改。|
|`CommitHistoryModel.h/.cpp`|给提交历史列表使用，展示 commit 列表。|

### 3.6 基础设施与配置

|文件|作用|
|-|-|
|`SettingsService.h/.cpp`|保存用户配置，例如最近仓库列表、窗口大小、主题、Git 用户名。|
|`Logger.h/.cpp`|统一日志输出，方便记录 Git 命令、错误、调试信息。|
|`Result.h`|通用操作结果类型，例如成功 / 失败、错误消息、返回数据。|



