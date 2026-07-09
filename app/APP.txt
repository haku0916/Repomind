=================================================================
APP 层技术文档
=================================================================

目录：E:/RepoMind/src/app/
定位：程序启动与整合层——创建全局对象、初始化日志/服务/窗口、运行事件循环。

=================================================================
一、设计思路
=================================================================

1.1 文件清单
-----------
  appcontext.h / .cpp    — 全局上下文（持有 Service + Model 指针）
  application.h / .cpp   — 程序启动器（创建 Logger/Service/Window，运行事件循环）

1.2 Application 与 AppContext 的区别
-----------------------------------
  Application 是真正的启动入口：
    - main() 创建 Application 并调用 run()
    - 创建 Logger（控制台+文件）、GitService、GitTaskRunner、MainWindow
    - 管理 QApplication 事件循环
    - 不创建 Model

  AppContext 是数据上下文/仓库：
    - 继承 QObject（可发信号）
    - 同时创建 Service 和 Model（RepositoryListModel, FileChangeModel, CommitHistoryModel）
    - 追踪当前仓库（currentRepository）
    - 管理最近仓库持久化
    - 不管理 Logger 或窗口状态

  注意：两个类创建了各自独立的 Service 对象集合，可能存在代码重复，
        需要后续整合。

=================================================================
二、Application —— 程序启动器
=================================================================

2.1 成员变量
-----------
  QApplication& m_qtApplication       — Qt 应用引用（外部注入）
  unique_ptr<SettingsService>         — 配置服务
  unique_ptr<GitService>              — 核心 Git 服务
  unique_ptr<GitTaskRunner>           — 异步任务执行器
  unique_ptr<MainWindow>              — 主窗口
  bool m_initialized                  — 初始化标志
  bool m_loggerInstalled              — Qt 消息处理器标志
  QString m_lastError                 — 最近错误
  QMetaObject::Connection m_aboutToQuitConnection

2.2 关键方法
-----------
  initialize() → Result<void>
    1. configureApplicationMetadata()  — QCoreApplication 元数据
    2. initializeLogger()              — 控制台 + 文件（Debug 级别）
    3. initializeServices()            — SettingsService + GitService + GitTaskRunner
    4. initializeMainWindow()          — 创建 MainWindow + 恢复窗口状态
    5. connectApplicationSignals()     — aboutToQuit → 保存状态
    6. 设置 m_initialized = true

  showMainWindow() → Result<void>
    幂等调用 initialize() → m_mainWindow->show/raise/activateWindow

  run() → int
    showMainWindow() → m_qtApplication.exec()（进入事件循环）

  shutdown()
    保存窗口状态 → 销毁 MainWindow → 销毁 GitTaskRunner →
    销毁 GitService → sync SettingsService → 卸载 Logger

  updateGitExecutablePath(path)
    更新 settingsService + gitService + gitTaskRunner 三处

2.3 启动流程
-----------
  main() → Application( QApplication )
         → Application::run()
           → showMainWindow()
             → initialize()
               → configureApplicationMetadata()
               → initializeLogger()
               → initializeServices()
               → initializeMainWindow()
               → connectApplicationSignals()
             → MainWindow::show()
           → QApplication::exec()

2.4 关闭流程
-----------
  ~Application()
    → saveMainWindowState()
    → 断开 aboutToQuit 连接
    → reset mainWindow / gitTaskRunner / gitService
    → sync + reset settingsService
    → Logger::uninstallQtMessageHandler()

=================================================================
三、AppContext —— 全局上下文
=================================================================

3.1 成员变量
-----------
  unique_ptr<SettingsService>    m_settingsService
  unique_ptr<GitService>         m_gitService
  unique_ptr<GitTaskRunner>      m_gitTaskRunner
  unique_ptr<RepositoryListModel> m_repositoryListModel
  unique_ptr<FileChangeModel>    m_fileChangeModel
  unique_ptr<CommitHistoryModel> m_commitHistoryModel
  MainWindow* m_mainWindow       — 非拥有指针
  Repository m_currentRepository — 当前仓库
  bool m_initialized

3.2 关键方法
-----------
  initialize()
    createDefaultObjects() → applyGitExecutablePath() → loadRecentRepositories()

  shutdown()
    保存最近仓库 → 清除仓库数据 → 按序销毁 Model → 销毁 Service

  setMainWindow(MainWindow*) → emit mainWindowChanged
  setCurrentRepository(Repository) → emit currentRepositoryChanged
  clearCurrentRepository() → emit currentRepositoryCleared + currentRepositoryChanged
  clearRepositoryData() → fileChangeModel->clear() + commitHistoryModel->clear()

  loadRecentRepositories / saveRecentRepositories — SettingsService ↔ Model
  addRecentRepository / removeRecentRepository    — 双向同步
  updateGitExecutablePath(path)                   — 三处同步

3.3 信号（5 个）
--------------
  initialized()                                       — 初始化完成
  shutdownRequested()                                 — 即将关闭
  mainWindowChanged(MainWindow*)                      — 主窗口变化
  currentRepositoryChanged(const Repository&)         — 当前仓库变化
  currentRepositoryCleared()                          — 仓库清除

3.4 创建默认对象
--------------
  createDefaultObjects() 在 initialize() 中被调用：
    如果 m_settingsService 为空 → make_unique<SettingsService>(orgName, appName)
    如果 m_gitService 为空      → make_unique<GitService>()
    如果 m_gitTaskRunner 为空   → make_unique<GitTaskRunner>(this)
    如果 m_repositoryListModel → make_unique<RepositoryListModel>(this)
    如果 m_fileChangeModel     → make_unique<FileChangeModel>(this)
    如果 m_commitHistoryModel  → make_unique<CommitHistoryModel>(this)

=================================================================
四、依赖关系
=================================================================

  Application 依赖：
    infrastructure/Logger
    services/SettingsService, GitService, GitTaskRunner
    ui/MainWindow
    Qt: QApplication, QCoreApplication, QDir, QStandardPaths

  AppContext 依赖：
    services/SettingsService, GitService, GitTaskRunner
    models/RepositoryListModel, FileChangeModel, CommitHistoryModel
    domain/Repository
    Qt: QObject, QCoreApplication

=================================================================
五、匿名命名空间常量（Application）
=================================================================

  const char* OrganizationName   = "RepoMind"
  const char* ApplicationName    = "RepoMind"
  const char* ApplicationVersion = "0.1.0"

  defaultLogFilePath()
    → AppLocalDataLocation/logs/repomind.log
    → 回退到 ~/.repomind/logs/repomind.log
