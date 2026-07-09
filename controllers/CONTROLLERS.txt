=================================================================
CONTROLLERS 层技术文档
=================================================================

目录：E:/RepoMind/src/controllers/
定位：控制层——连接 UI 信号到 Service 调用，将 Service 返回的 domain 数据
      写入 Model，通知 UI 刷新。Controller 是 UI ↔ Service ↔ Model 的枢纽。

=================================================================
一、设计思路
=================================================================

1.1 分层定位
-----------
  Controller 位于 UI 和 Service 之间：
    UI signal → Controller slot → Service call → Result<T>
      → Model setter → Model signal → UI auto-refresh

  Controller 持有：
    - Service*（执行业务逻辑）
    - Model*（写入数据供 UI 显示）
  但不持有 UI 引用——UI 通过 Qt signal/slot 机制与 Controller 交互。

1.2 文件清单
-----------
  branchcontroller.h / .cpp       — 分支管理控制器
  changescontroller.h / .cpp     — 文件变更控制器
  historycontroller.h / .cpp     — 提交历史控制器
  maincontroller.h / .cpp        — 主协调控制器
  repositorycontroller.h / .cpp  — 仓库管理控制器
  synccontroller.h / .cpp        — 远程同步控制器

=================================================================
二、BranchController
=================================================================

  依赖注入：BranchService*, BranchListModel*

2.1 公有方法
-----------
  loadBranches(repoPath)          — service->listBranches → model->setBranches
  createBranch(repoPath, name)    — service->createBranch → 自动 loadBranches
  checkoutBranch(repoPath, name)  — service->checkoutBranch → 自动 loadBranches
  deleteBranch(repoPath, name, force=false) — service->deleteBranch → 自动 loadBranches
  mergeBranch(repoPath, name)     — service->mergeBranch（不自动刷新）
  renameBranch(repoPath, old, new)— service->renameBranch → 自动 loadBranches
  currentBranchName(repoPath)     — service->currentBranch
  branchListModel()               — 返回模型指针
  clear()                         — model->clear()

2.2 信号
-------
  branchesLoaded(success, errorMessage)
  operationFinished(operation, success, errorMessage)
  errorOccurred(operation, errorMessage)

2.3 自动刷新模式
--------------
  所有变更操作成功后自动调用 loadBranches() 刷新列表，
  合并分支除外（merge 后需手动刷新）。

=================================================================
三、ChangesController
=================================================================

  依赖注入：GitService*, FileChangeModel*, DiffLineModel*

3.1 公有方法
-----------
  refreshChanges(repoPath)        — service->status → model->setFileChanges
  loadDiff(repoPath, filePath)    — service->diff → model->setDiff
  stageFile(repoPath, filePath)   — service->stageFile → 自动 refreshChanges
  stageAllFiles(repoPath)         — 遍历未暂存文件逐个 stageFile
  unstageFile(repoPath, filePath) — service->unstageFile → 自动 refreshChanges
  unstageAllFiles(repoPath)       — 遍历已暂存文件逐个 unstageFile
  commit(repoPath, message)       — service->commit → 自动 refreshChanges
  discardChanges(repoPath, file)  — 未实现（预留接口）
  fileChangeModel() / diffLineModel()
  clear()

3.2 信号
-------
  changesRefreshed(success, errorMessage)
  diffLoaded(success, filePath, errorMessage)
  fileStaged(success, filePath, errorMessage)
  fileUnstaged(success, filePath, errorMessage)
  commitFinished(success, errorMessage)
  errorOccurred(operation, errorMessage)

3.3 LQList → std::vector 转换
------------------------------
  refreshChanges 中执行：QList<FileChange> → std::vector<FileChange>
  以适应 Model 层的 std::vector 存储。

=================================================================
四、HistoryController
=================================================================

  依赖注入：GitService*, CommitHistoryModel*, DiffLineModel*

4.1 公有方法
-----------
  loadHistory(repoPath, maxCount=100)        — service->commitHistory → model->setCommits
  getCommitDetail(repoPath, hash)            — 先在 model 中查找缓存，否则从 rawDiff 推算
  loadCommitDiff(repoPath, hash)             — service->rawDiff → Diff::fromUnifiedDiff →
                                               model->setDiff
  filterByAuthor(author) const               — 遍历 model 中所有 commit 过滤
  searchByMessage(keyword) const             — 遍历 model 中所有 commit 过滤
  commitHistoryModel() / diffLineModel()
  clear()

4.2 信号
-------
  historyLoaded(success, errorMessage)
  commitDiffLoaded(success, commitHash, errorMessage)
  errorOccurred(operation, errorMessage)

=================================================================
五、MainController
=================================================================

  依赖注入：RepositoryController*, ChangesController*, HistoryController*,
            BranchController*, SyncController*, GitService*, SettingsService*

5.1 依赖注入（7 个 setter）
---------------------------
  setRepositoryController / setChangesController / setHistoryController /
  setBranchController / setSyncController / setGitService / setSettingsService
  每次注入时自动连接子控制器的 errorOccurred 信号到 onSubControllerError 槽。

5.2 操作
-------
  switchToRepository(repoPath)  — 同时刷新 changes/history/branches
  openRepository(path)          — 委托 RepositoryController
  closeCurrentRepository()      — 清空所有 Model + 路径
  refreshAll()                  — 刷新当前仓库所有数据

5.3 查询
-------
  currentRepositoryPath() / repositoryController() / changesController() /
  historyController() / branchController() / syncController()

5.4 信号
-------
  repositorySwitched(repoPath)  — 仓库切换完成
  repositoryClosed()            — 仓库已关闭
  refreshCompleted()            — 全量刷新完成
  globalError(title, message)   — 全局错误（汇总所有子控制器错误）

5.5 私有槽
---------
  onSubControllerError(operation, errorMessage)
    将子控制器的 errorOccurred 转发为 globalError 信号。
    operation 作为 title，errorMessage 作为 message。

5.6 错误汇总模式
--------------
  所有 5 个子控制器的 errorOccurred 信号统一连接到 onSubControllerError，
  UI 只需监听 MainController::globalError 即可获取所有错误。

=================================================================
六、RepositoryController
=================================================================

  依赖注入：RepositoryService*, RepositoryListModel*

6.1 公有方法
-----------
  openRepository(path)          — service->openRepository → model->upsertRepository
  initRepository(path)          — service->initRepository → model->upsertRepository
  cloneRepository(url, target)  — service->cloneRepository → model->addRepository
  closeRepository(path)         — service->closeRepository
  loadRecentRepositories()      — service->recentRepositories → model->setRepositories
  addRecentRepository(repo)     — service + model 双向更新
  removeRecentRepository(path)  — service + model 双向删除
  clearRecentRepositories()     — model->clear()
  isGitRepository(path)         — service->isGitRepository
  repositoryListModel()

6.2 信号
-------
  repositoryOpened(repository)
  openFailed(path, errorMessage)
  repositoryInitialized(repository)
  repositoryCloned(repository)
  cloneFailed(url, errorMessage)
  recentRepositoriesLoaded()
  errorOccurred(operation, errorMessage)

=================================================================
七、SyncController
=================================================================

  依赖注入：SyncService*

7.1 公有方法
-----------
  fetch(repoPath, remoteName="origin")
  pull(repoPath)
  push(repoPath)                        — 单参数重载
  push(repoPath, remote, branch)        — 三参数重载
  listRemotes(repoPath)                 — 返回值
  addRemote(repoPath, name, url)
  removeRemote(repoPath, name)

7.2 信号
-------
  fetchFinished(success, errorMessage)
  pullFinished(success, errorMessage)
  pushFinished(success, errorMessage)
  remoteOperationFinished(operation, success, errorMessage)
  errorOccurred(operation, errorMessage)

=================================================================
八、统一模式
=================================================================

  所有控制器遵循相同的模式：

  操作流程：
    1. Service 空指针检查 → 失败则返回错误
    2. 调用 Service 方法
    3. 失败 → 发出 errorOccurred + 特定操作完成信号
    4. 成功 → 写入 Model / 自动刷新 / 发出成功信号

  错误传播：
    Controller 级：errorOccurred(operation, errorMessage)
    MainController 级：汇总所有子控制器错误 → globalError(title, message)

  数据转换：
    QList<T> (Service 返回) → std::vector<T> (Model 接受)
    转换发生在 Controller 层的 setter 调用处。
