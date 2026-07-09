=================================================================
SERVICES 层技术文档
=================================================================

目录：E:/RepoMind/src/services/
定位：业务逻辑层——封装常用 Git 操作，将 GitCommandExecutor 的原始输出
      转换为 domain 对象，提供给 Controller 调用。

=================================================================
一、设计思路
=================================================================

1.1 分层定位
-----------
  infrastructure → domain → services → controllers
                               ↑
  Service 调用 GitCommandExecutor（通过 GitService），
  将原始字符串解析为 domain 对象（Branch、Commit、FileChange、Diff），
  包装为 Result<T> 返回给 Controller。

1.2 文件清单
-----------
  gitservice.h / .cpp            — 核心 Git 业务服务（35+ 方法）
  gittaskrunner.h / .cpp         — 异步 Git 任务执行器（QObject + QtConcurrent）
  branchservice.h / .cpp         — 分支操作门面（委托 GitService）
  repositoryservice.h / .cpp     — 仓库操作门面（委托 GitService + SettingsService）
  settingsservice.h / .cpp       — 用户配置服务（QSettings 包装）
  syncservice.h / .cpp           — 远程同步门面（委托 GitService）

=================================================================
二、GitService —— 核心业务服务
=================================================================

2.1 概述
-------
  GitService 是 services 层的核心。它组合了 GitCommandExecutor（值语义），
  封装了 35+ 个 Git 操作，负责将命令行输出解析为 domain 对象。

2.2 成员变量
-----------
  GitCommandExecutor m_executor  — 值语义组合

2.3 读取操作
----------
  checkGitAvailable()                 → Result<void>
  openRepository(path)                → Result<Repository>
    流程：normalizePath → isRepository → repositoryRoot →
          currentBranch（best-effort）→ readDefaultBranch →
          remoteUrl（best-effort）→ 构造 Repository(Ready 状态)
  status(path)                        → Result<QList<FileChange>>
    调用 statusPorcelain → parseStatusOutput() 解析
  rawDiff(path, filePath="")          → Result<QString>
  diff(path, filePath="")             → Result<Diff>
    调用 rawDiff → Diff::fromUnifiedDiff() 解析
  commitHistory(path, maxCount=100)   → Result<QList<Commit>>
    自定义分隔符格式（0x1F 字段分隔，0x1E 记录分隔）→ parseLogOutput() 解析
  branches(path)                      → Result<QList<Branch>>
    for-each-ref → parseBranchOutput() 解析
  currentBranch(path)                 → Result<QString>

2.4 变更操作
----------
  stageFile(path, file)               → Result<void>
  unstageFile(path, file)             → Result<void>
  commit(path, message)               → Result<void>
  fetch(path, remoteName)             → Result<void>（toVoidResult）
  pull(path)                          → Result<void>
  push(path, remote, branch)          → Result<void>

2.5 仓库操作
----------
  init(path)                          → Result<void>
  clone(url, targetPath)              → Result<void>
  isGitRepository(path)              → Result<bool>

2.6 分支操作
----------
  createBranch(path, name)            → Result<void>
  checkoutBranch(path, name)          → Result<void>
  deleteBranch(path, name, force)     → Result<void>
  merge(path, name)                   → Result<void>
  renameBranch(path, old, new)        → Result<void>

2.7 远程操作
----------
  listRemotes(path)                   → Result<QStringList>
  addRemote(path, name, url)          → Result<void>
  removeRemote(path, name)            → Result<void>

2.8 匿名命名空间解析函数
-----------------------
  parseStatusOutput(output)     — 解析 git status --porcelain
    识别 2 字符 porcelain 码 → FileStatus + StageState
    自动检测重命名（" -> " 分隔符）
  parseLogOutput(output)        — 解析自定义分隔符格式的 git log
    字段：hash|parents|author|email|date|committer|cmail|cdate|subject|body
  parseBranchOutput(output)     — 解析 git for-each-ref
    字段：refname|shortname|objectname|subject|date|upstream
    自动填充 ahead/behind 计数（git rev-list --left-right --count）
  readDefaultBranch(executor, path) — 读取 origin/HEAD 指向
  fillAheadBehind(executor, path, branch) — 计算 ahead/behind
  toVoidResult(Result<CommandResult>) — CommandResult → Result<void> 转换

=================================================================
三、GitTaskRunner —— 异步任务执行器
=================================================================

3.1 概述
-------
  继承 QObject，组合 GitService（值语义），将所有 GitService 方法
  包装为异步槽函数，通过 QtConcurrent::run 在线程池执行。

3.2 成员变量
-----------
  GitService m_service
  int m_activeTaskCount    — 活跃任务计数

3.3 公有槽（14 个）
-------------------
  与 GitService 方法一一对应：checkGitAvailable、openRepository、
  loadStatus、loadRawDiff、loadDiff、loadCommitHistory、loadBranches、
  loadCurrentBranch、stageFile、unstageFile、commit、fetch、pull、push

3.4 异步执行模式（每个槽一致）
----------------------------
  1. startTask(taskName)
  2. 拷贝 m_service 到 lambda
  3. QPointer<GitTaskRunner> self(this)
  4. QtConcurrent::run 中同步调用 service.method()
  5. QMetaObject::invokeMethod + Qt::QueuedConnection 回到主线程
  6. 检查 self 存活 → 发出成功/失败信号 → finishTask(taskName)

3.5 信号（18 个）
----------------
  taskStarted / taskFinished / busyChanged（通用）
  gitAvailableChecked / repositoryOpened / statusLoaded / rawDiffLoaded /
  diffLoaded / commitHistoryLoaded / branchesLoaded / currentBranchLoaded /
  fileStaged / fileUnstaged / commitFinished / fetchFinished /
  pullFinished / pushFinished（各操作完成信号）

3.6 线程安全
----------
  - GitService 按值拷贝到工作线程
  - QPointer 防止 Runner 被销毁后回调
  - 主线程回调使用 Qt::QueuedConnection

=================================================================
四、BranchService —— 分支操作门面
=================================================================

4.1 概述
-------
  非 QObject 类。持有 GitService*（非拥有），所有方法委托到 GitService。
  增加空指针保护（nullptr → 失败 Result）。

4.2 方法
-------
  listBranches / currentBranch / createBranch / checkoutBranch /
  deleteBranch / mergeBranch / renameBranch

4.3 空指针保护模式
-----------------
  if (gitService_ == nullptr)
    return Result<T>::failure("GitService is not initialized.");

=================================================================
五、RepositoryService —— 仓库操作门面
=================================================================

5.1 概述
-------
  持有 GitService* 和 SettingsService*（均非拥有）。
  管理当前打开的仓库状态（std::optional<Repository> currentRepository_）。

5.2 方法
-------
  openRepository(path)     — 调用 GitService → 存储 currentRepository_
                             → SettingsService 添加最近仓库
  initRepository(path)     — git init → openRepository
  cloneRepository(url, tgt)— git clone → openRepository
  closeRepository(path)    — 匹配路径则重置 currentRepository_
  currentRepository()      — 返回 currentRepository_ 或错误
  currentBranch(path)      — 委托 GitService
  isGitRepository(path)    — 委托 GitService
  recentRepositoryPaths()  — SettingsService 委托
  recentRepositories()     — SettingsService 委托
  addRecentRepository()    — SettingsService 委托
  removeRecentRepository() — SettingsService 委托

=================================================================
六、SettingsService —— 用户配置服务
=================================================================

6.1 概述
-------
  包装 QSettings，提供类型安全的读写接口。
  使用 orgName/appName 确定 QSettings 存储位置。

6.2 枚举
-------
  Theme { System, Light, Dark }

6.3 设置键常量
------------
  repositories/recent, repositories/maxRecent,
  repositories/lastOpenedPath, repositories/defaultClonePath,
  git/executablePath, ui/theme,
  ui/mainWindowGeometry, ui/mainWindowState

6.4 读写方法
----------
  最近仓库：setRecentRepositories / recentRepositories /
            addRecentRepository（去重+前置+截断）/ removeRecentRepository /
            clearRecentRepositories / maxRecentRepositories (默认 20)
  路径：lastOpenedRepositoryPath / defaultClonePath / gitExecutablePath
  主题：theme() / setTheme() + themeToString / themeFromString
  窗口：mainWindowGeometry / mainWindowState
  通用：value(key, default) / setValue(key, value) / contains / remove
  生命周期：sync() / clear()

6.5 仓库序列化
------------
  私有方法 writeRepository / readRepository：
  按字段写入/读取 QSettings 数组（id, name, localPath, currentBranch,
  defaultBranch, remoteName, remoteUrl, provider, state, lastOpenedAt, favorite）

6.6 回退链
---------
  defaultClonePath：设置值 → DocumentsLocation → homePath
  gitExecutablePath：设置值 → "git"

=================================================================
七、SyncService —— 远程同步门面
=================================================================

7.1 概述
-------
  持有 GitService*，委托 fetch/pull/push/remote 操作。

7.2 方法
-------
  fetch / pull / push（两个重载）/ listRemotes / addRemote / removeRemote

=================================================================
八、依赖关系图
=================================================================

  GitCommandExecutor (infrastructure)
      ↑ (值组合)
  GitService ────────────────────────────┐
      ↑ (指针注入)                       │ (值组合)
      ├── BranchService                  │
      ├── RepositoryService              │
      │      ↑ (指针注入)                │
      │   SettingsService                │
      ├── SyncService                    │
      └── GitTaskRunner ← 值组合 GitService

  所有 Service 返回 Result<T>，T 为 domain 对象或 void。
