# RepoMind 项目架构与功能说明

## 一、项目概述

RepoMind 是一个基于 Qt6 的 Git 仓库可视化管理工具，提供图形化界面来操作 Git。采用 **DDD 分层架构**：UI → Controllers → Services → Infrastructure → Git。

\---

## 二、整体分层架构

```
┌─────────────────────────────────────────────────────┐
│                     UI 层 (src/ui/)                  │
│  页面组件：BranchesPage, ChangesPage, StashPage ...  │
│  对话框：MergeDialog, RebaseDialog, CloneDialog ...  │
│  复用组件：PageHeaderWidget, ConflictResolver ...    │
└──────────────────────┬──────────────────────────────┘
                       │ 信号/槽连接
┌──────────────────────▼──────────────────────────────┐
│                 Controllers (src/controllers/)       │
│  MainController 统筹调度各子控制器                    │
│  BranchController, StashController, ConflictController│
│  MergeController, RebaseController (异步专用)         │
└──────────────────────┬──────────────────────────────┘
                       │ 业务逻辑编排
┌──────────────────────▼──────────────────────────────┐
│                 Services (src/services/)              │
│  GitService 统一 Git 操作入口                        │
│  各 Service 封装特定领域的业务规则                    │
│  GitTaskRunner 异步任务调度器                         │
└──────────────────────┬──────────────────────────────┘
                       │ 命令执行
┌──────────────────────▼──────────────────────────────┐
│           Infrastructure (src/infrastructure/)        │
│  GitCommandExecutor: QProcess 封装                   │
│  Result<T>: 函数式错误处理                            │
│  Error: 结构化错误信息                                │
└──────────────────────┬──────────────────────────────┘
                       │
┌──────────────────────▼──────────────────────────────┐
│          Domain (src/domain/) — 纯数据结构            │
│  Branch, Commit, FileChange, Diff, Stash,            │
│  ConflictFile, GitOperationResult, MergeFileContent  │
│  GitTypes: 工具函数与枚举                             │
└─────────────────────────────────────────────────────┘
```

\---

## 三、各层文件功能

### 3.1 应用入口 (src/)

|文件|功能|
|-|-|
|`main.cpp`|程序入口，解析命令行参数，支持 `--run-xxx-test` 运行测试或启动 GUI|

### 3.2 应用层 (src/app/)

|文件|功能|
|-|-|
|`Application`|组装依赖注入 —— 创建所有 Service/Model/Controller/UI 并连接信号|
|`AppContext`|全局上下文，持有所有核心对象引用（仓库、服务、设置等）|

### 3.3 领域层 (src/domain/)

纯数据结构，不包含任何 Qt GUI 依赖和 Git 执行逻辑。

|文件|功能|
|-|-|
|`gittypes.h/.cpp`|Git 相关枚举（BranchType, DiffLineType, FileStatus...）和工具函数（shortRefName, shortHash, cleanPathSeparators...）|
|`Branch`|分支实体：名称、类型（本地/远程）、HEAD 指向、上下游、领先/落后计数|
|`Commit`|提交实体：哈希、作者、摘要、正文、父提交列表、变更文件列表|
|`FileChange`|文件变更实体：路径、状态（staged/unstaged/conflict）、新旧路径|
|`Diff` / `DiffHunk` / `DiffLine`|结构化 Diff 对象，支持从 unified diff 文本解析|
|`Stash`|Stash 实体：索引、消息、来源分支、commit 哈希、日期|
|`ConflictFile`|冲突文件实体：路径、冲突类型（merge/rebase）|
|`GitOperationResult`|Merge/Rebase 操作结果：成功/失败/冲突状态、冲突文件列表|
|`MergeFileContent`|三方合并内容：base、ours、theirs 三份文本|
|`Repository`|仓库实体：本地路径、当前分支、remote 信息|
|`DomainUtils.h`|域层内联工具：`assignTrimmed`, `valueOrDefault`, `addUniqueTrimmed`|
|`Operators.h`|CRTP 混入：`EqualityOperators<T>` 自动生成 `operator!=`|

### 3.4 基础设施层 (src/infrastructure/)

|文件|功能|
|-|-|
|`GitCommandExecutor`|**核心**：通过 QProcess 执行 git 命令，返回 `Result<CommandResult>`。提供 `executeAndCheck` 消除重复模式|
|`Result<T>`|函数式错误处理模板：`Result<T>::success(value)` / `Result<T>::failure(error)`|
|`Error`|结构化错误：错误码（None/Unknown/GitError...）、消息、详情、上下文键值对|
|`Logger`|日志系统|
|`ResultUtils.h`|`toVoidResult` 辅助函数、`ServiceError` 共享常量|
|`PathUtils.h`|`cleanWorkingDirectory`、`normalizeSeparators` 路径清洗函数|

### 3.5 服务层 (src/services/) — 基类: `BaseService`

|文件|功能|关键方法|
|-|-|-|
|`GitService`|**中心服务**，封装所有 Git 操作：打开仓库、分支、提交、diff、暂存、fetch/pull/push、stash、合并/变基、冲突处理|80+ 个方法|
|`BranchService`|分支 CRUD + 合并/重命名|`listBranches`, `createBranch`, `checkoutBranch`|
|`StashService`|Stash 管理|`list`, `save`, `apply`, `drop`, `diff`|
|`MergeService`|合并操作 + 前置检查|`merge` (检查 isMerging 状态), `abort`|
|`RebaseService`|变基操作 + 前置检查|`rebase` (检查 isRebasing 状态), `continueRebase`, `abortRebase`|
|`ConflictService`|冲突检测与批量处理|`hasConflicts`, `listFiles`, `acceptOurs`, `acceptTheirs`, `markResolved`|
|`MergeToolService`|三方合并内容读写|`loadThreeWayContent`, `saveResolvedContent`|
|`SyncService`|远程同步|`fetch`, `pull`, `push`, `listRemotes`, `addRemote`, `removeRemote`|
|`RepositoryService`|仓库打开/初始化/克隆 + 最近列表管理|`openRepository`, `initRepository`, `cloneRepository`|
|`SettingsService`|用户设置持久化|最近仓库路径、偏好设置|
|`GitTaskRunner`|异步任务调度器，将 Git 操作包装为 QtConcurrent 后台任务|14 个槽方法|

### 3.6 模型层 (src/models/) — 基类: `BaseListModel<T>`, `BaseTableModel<T, Cols>`, `BaseKeyedTableModel<T, K, Cols>`

将 `std::vector<T>` 包装为 Qt Model，供 UI 直接绑定。

|文件|继承|功能|
|-|-|-|
|`BranchListModel`|`BaseListModel<Branch>`|分支列表|
|`StashListModel`|`BaseListModel<Stash>`|Stash 列表|
|`ConflictFileModel`|`BaseListModel<ConflictFile>`|冲突文件列表|
|`MergeLineModel`|`BaseListModel<MergeLineData>`|三方合并行列表|
|`DiffLineModel`|`BaseTableModel<DiffLine, 3>`|Diff 行列表（带着色）|
|`FileChangeModel`|`BaseKeyedTableModel<FileChange, QString, 3>`|文件变更列表（暂存/未暂存分栏）|
|`CommitHistoryModel`|`BaseKeyedTableModel<Commit, QString, 5>`|提交历史列表|
|`RepositoryListModel`|`BaseKeyedTableModel<Repository, QString, 3>`|最近仓库列表|

### 3.7 控制器层 (src/controllers/) — 基类: `BaseController`, `GitOperationController`

|文件|继承|功能|
|-|-|-|
|`MainController`|`QObject`|**调度中心**，注入所有子控制器，协调仓库切换/刷新/关闭|
|`RepositoryController`|`BaseController`|仓库打开/初始化/克隆|
|`ChangesController`|`BaseController`|变更列表刷新、暂存/取消暂存、提交|
|`HistoryController`|`BaseController`|提交历史加载、diff 加载|
|`BranchController`|`BaseController`|分支 CRUD、Merge/Rebase 对话框触发|
|`StashController`|`BaseController`|Stash 的加载/保存/应用/删除/查看|
|`SyncController`|`BaseController`|Fetch/Pull/Push|
|`ConflictController`|`BaseController`|冲突检测、acceptOurs/Theirs、markResolved|
|`MergeToolController`|`BaseController`|三方内容加载与保存|
|`MergeController`|`GitOperationController`|异步合并执行（QtConcurrent::run）|
|`RebaseController`|`GitOperationController`|异步变基执行（QtConcurrent::run）|

### 3.8 UI 层 (src/ui/)

|文件|功能|
|-|-|
|`MainWindow`|主窗口：侧边栏 + 内容区（QStackedWidget 切换页面）|
|`RepositorySidebar`|仓库侧边栏：最近仓库列表、打开/初始化/克隆操作|
|`BranchesPage`|分支页面：列表 + 创建/切换/删除/合并/变基操作|
|`ChangesPage`|变更页面：暂存/未暂存分栏列表 + diff 查看器/冲突编辑器 + 提交面板|
|`HistoryPage`|历史页面：提交列表 + diff 查看器|
|`StashPage`|Stash 页面：Stash 列表 + 创建/应用/删除/查看 diff|
|`ConflictPage`|冲突页面：左侧冲突文件列表 + 右侧 ConflictResolver 编辑器|
|`DiffViewer`|Diff 查看器（基于 DiffLineModel 的 QListView）|
|`CommitPanel`|提交面板：消息输入框 + 提交按钮|
|`CloneDialog`|克隆对话框：URL + 目标路径|
|`PreferencesDialog`|设置对话框|
|`MergeDialog`|合并对话框：选择目标分支 + 自动 stash 选项|
|`RebaseDialog`|变基对话框：选择基准分支 + 风险确认|
|`ConflictResolver`|冲突编辑器：解析 `<<<<<<<`/`=======`/`>>>>>>>` 标记，高亮着色，接受 ours/theirs，保存，标记已解决|
|`ThreeWayMergeViewer`|三方合并视图：BASE / OURS / THEIRS 三栏并排显示|
|`MergeEditor`|合并编辑器：包装 ConflictResolver 转发信号|
|`ToastManager`|Toast 消息管理器|
|`PageHeaderWidget`|可复用标题栏组件（标题 + 状态标签 + 刷新按钮）|
|`uiutils.h`|`createListView()` 工厂函数|

\---

## 四、典型功能调用路径

### 4.1 打开仓库

```
MainWindow → RepositorySidebar 用户选择路径
  → emit openRequested(path)
    → MainController::openRepository(path)
      → RepositoryController::openRepository(path)
        → RepositoryService::openRepository(path)
          → GitService::openRepository(path)
            → GitCommandExecutor::run(\["rev-parse", "--show-toplevel"], path)
              → QProcess::start("git", args)
          → GitService::branches(repoPath)
          → parseBranchOutput()
        → 构造 Repository 对象返回
      → emit repositoryOpened(repo)
    → MainController::switchToRepository(repoPath)
      → ChangesController::refreshChanges()
      → HistoryController::loadHistory()
      → BranchController::loadBranches()
      → StashController::loadStashes()
      → ConflictController::loadConflicts()   // 检查是否有冲突
```

### 4.2 提交变更

```
ChangesPage 用户点击 Commit
  → CommitPanel::commitRequested(message)
    → ChangesController::commit(repoPath, message)
      → GitService::commit(repoPath, message)
        → GitCommandExecutor::executeAndCheckVoid(\["commit", "-m", message], repoPath, "commit")
          → run(\["commit", "-m", message], repoPath)
            → QProcess::start("git", args)
      → ChangesController::refreshChanges(repoPath)  // 自动刷新列表
        → GitService::status(repoPath)
          → GitCommandExecutor::statusPorcelain()
          → parseStatusOutput()
        → FileChangeModel::setFileChanges()
```

### 4.3 创建并应用 Stash

```
StashPage 用户输入消息 → 点击 Save Stash
  → StashController::saveStash(repoPath, message)
    → StashService::save(repoPath, message)
      → GitService::createStash(repoPath, message)
        → GitCommandExecutor::executeAndCheckVoid(\["stash", "push", "-m", msg], ...)
  → loadStashes(repoPath)  // 自动刷新
    → StashService::list(repoPath)
      → GitService::listStashes(repoPath)

用户右键 Stash → Apply
  → StashController::applyStash(repoPath, index)
    → StashService::apply(repoPath, index)
      → GitService::applyStash(repoPath, index)
        → GitCommandExecutor::executeAndCheckVoid(\["stash", "apply", "stash@{n}"], ...)
```

### 4.4 分支合并（完整冲突流程）

```
BranchController::showMergeDialog(repoPath, currentBranch)
  → 创建 MergeDialog → 用户选择目标分支 → emit mergeConfirmed(branchName)
    → MergeController::performMerge(repoPath, branchName)
      → 异步: QtConcurrent::run → MergeService::merge(repoPath, branchName)
        → 检查 isMerging 状态
        → GitService::mergeBranch(repoPath, branchName)
          → GitCommandExecutor::run(\["merge", branchName], repoPath)
          → parseMergeRebaseOutput() → GitOperationResult
      → 回调: 检查 hasConflicts
        → 有冲突: emit mergeConflict(result)
          → BranchController → emit mergeRebaseCompleted("merge", summary)
          → UI 切换到冲突页面
        → 无冲突: emit mergeCompleted(result)

--- 冲突解决流程 ---

ConflictController::loadConflicts(repoPath)
  → ConflictService::listFiles(repoPath)
    → GitService::listConflictFiles(repoPath)
      → GitCommandExecutor::run(\["diff", "--name-only", "--diff-filter=U"], ...)
  → ConflictFileModel 更新，ConflictPage 显示冲突文件列表

用户点击冲突文件
  → ConflictPage::conflictFileSelected(filePath)
    → ConflictResolver::loadFile(repoPath, filePath)
      → 读取文件内容 → applyConflictHighlighting()
      → 红色高亮 Ours 区域，蓝色高亮 Theirs 区域

用户点击 Accept Ours / Accept Theirs
  → ConflictResolver::replaceAllWithOurs/Theirs()
    → 解析冲突标记 → 替换内容 → 更新编辑器

用户点击 Save → 写入文件
用户点击 Mark Resolved
  → emit markResolvedRequested(repoPath, filePath)
    → ConflictController::markResolved(repoPath, filePath)
      → ConflictService::markResolved(repoPath, filePath)
        → GitService::markResolved(repoPath, filePath)
          → GitCommandExecutor::run(\["add", filePath], repoPath)
      → loadConflicts(repoPath)  // 自动刷新

所有冲突解决后:
  → 用户继续合并 (git add + git commit 自动完成)
  → 或 MergeController::abortMerge → GitService::abortMerge
```

### 4.5 Fetch / Pull / Push

```
SyncController::fetch(repoPath)
  → SyncService::fetch(repoPath)
    → GitService::fetch(repoPath)
      → GitCommandExecutor::run(\["fetch", "origin"], repoPath)
      → 返回 Result<void>（通过 toVoidResult）

// Pull 依赖 fetch，实际执行 git pull
SyncController::pull(repoPath)
  → SyncService::pull(repoPath)
    → GitService::pull(repoPath)
      → GitCommandExecutor::run(\["pull"], repoPath)
```

\---

## 五、错误处理机制

整个项目使用 `Result<T>` 函数式错误处理：

```cpp
// 每层传递 Result
GitCommandExecutor::run()           → Result<CommandResult>
GitService::branches()              → Result<QList<Branch>>
BranchService::listBranches()       → Result<QList<Branch>>    // 空指针守卫
BranchController::loadBranches()    // 检查失败 → emit errorOccurred + branchesLoaded(false)
MainController::onSubControllerError() → emit globalError()   // 统一收集
```

**错误传播路径**：`GitCommandExecutor` → `GitService` → `Service` → `Controller` → `MainController::globalError`（或 UI 层局部处理）

**BaseService 空指针守卫**：每个 Service 方法统一使用：

```cpp
if (!isInitialized())
    return serviceNotInitialized<T>();
```

**GitCommandExecutor 辅助方法**：`executeAndCheck` / `executeAndCheckVoid` 统一处理 `run()` → 检查 `isFailure()` → 检查 `!isSuccess()` → 返回 stdout/void 的三步模式。

\---

## 六、异步 vs 同步

|操作类型|采用方式|控制器|
|-|-|-|
|Merge / Rebase|**异步**（QtConcurrent::run）|MergeController, RebaseController|
|其他所有操作|**同步**|所有其他控制器|

异步操作的模板封装在 `GitOperationController::executeGitOperation`，统一处理：

1. 空指针检查 → `emit errorOccurred`
2. `emit operationStarted`
3. 后台线程调用 Service
4. 回调：检查成功/冲突/失败 → emit 对应信号

\---

## 七、新增文件的功能说明（重构产物）

|文件|类型|说明|
|-|-|-|
|`BaseController.h`|控制器基类|10 个控制器共享的 `errorOccurred`、`operationFinished` 信号和 `clear()`|
|`GitOperationController.h`|控制器基类|Merge/Rebase 专用：`operationStarted`、`preconditionsChecked`、异步执行模板|
|`BaseService.h`|服务基类|标准化的 `m\_gitService` 依赖注入和 `serviceNotInitialized<T>()` 空指针守卫|
|`BaseListModel.h`|模型模板|一行代码获得 `rowCount`/`clear`/`setItems`/`itemAt`，子类只需实现 `roleNames`/`dataForRole`|
|`BaseTableModel.h`|模型模板|表格模型基类：列标题、`headerData`、`flags`、`isValidRow`|
|`BaseKeyedTableModel.h`|模型模板|键控操作：`add`/`update`/`upsert`/`remove`/`indexOf`|
|`DomainUtils.h`|域工具|`assignTrimmed`、`valueOrDefault`、`addUniqueTrimmed`|
|`Operators.h`|CRTP 混入|`EqualityOperators<T>` 自动生成 `operator!=`|
|`ResultUtils.h`|通用工具|`toVoidResult`、`ServiceError` 错误常量|
|`PathUtils.h`|路径工具|`cleanWorkingDirectory`、`normalizeSeparators`|
|`PageHeaderWidget`|UI 组件|可复用标题栏（标题 + 状态标签 + 刷新按钮）|
|`uiutils.h`|UI 工具|`createListView()` 工厂函数|



