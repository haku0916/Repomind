=================================================================
INFRASTRUCTURE 层技术文档
=================================================================

目录：E:/RepoMind/src/infrastructure/
定位：基础工具层——提供统一返回值、错误包装、日志系统、Git 命令执行。
      不依赖 domain/services/models/controllers/ui/app 中的任何代码。
      仅依赖 Qt Core 和 C++ 标准库。

=================================================================
一、设计思路
=================================================================

1.1 分层定位
-----------
  infrastructure 位于项目最底层：
    infrastructure → domain → services → controllers → models → ui → app

  目标是为上层提供：
    - 统一的成功/失败返回值模型（Result<T>）
    - 结构化的错误信息（Error）
    - 线程安全的日志输出（Logger）
    - Git 子进程的封装（GitCommandExecutor）

1.2 设计原则
-----------
  - 无异常：所有错误通过 Result<T> 返回，不抛出异常。
  - 值语义：Error/Result/CommandResult 均为可拷贝的值类型。
  - 模板特化：Result<void> 为 Result<T> 的完全特化，无 value 成员。
  - 单例 Logger：Meyers Singleton + QMutex 线程安全。
  - 工厂方法：Error 和 Result 均通过静态方法构造。

1.3 文件清单
-----------
  error.h / error.cpp                     — Error 类
  result.h / result.cpp                   — Result<T> 模板 + Result<void> 特化
  logger.h / logger.cpp                   — Logger 单例
  gitcommandexecutor.h / gitcommandexecutor.cpp — GitCommandExecutor

=================================================================
二、Error —— 错误信息类
=================================================================

2.1 枚举 Error::Code
-------------------
  None              — 无错误
  Unknown           — 未知错误（默认）
  InvalidArgument   — 参数无效
  NotFound          — 资源未找到
  PermissionDenied  — 权限不足
  ProcessFailed     — 子进程启动失败
  Timeout           — 子进程超时
  GitError          — Git 命令错误
  IOError           — 文件读写错误
  ConfigurationError— 配置无效

2.2 成员变量（私有）
------------------
  Code m_code                     — 错误类别
  QString m_message               — 简短描述（构造时 trim）
  QString m_detail                — 详细/调试描述（构造时 trim）
  QMap<QString, QString> m_context— 键值对元数据

2.3 构造函数
-----------
  Error()                                     — Code::None
  Error(Code code, const QString& message)
  Error(Code code, const QString& message, const QString& detail)

2.4 静态工厂方法
--------------
  Error::none()
  Error::unknown(message, detail = "")
  Error::invalidArgument(message, detail = "")
  Error::notFound(message, detail = "")
  Error::gitError(message, detail = "")

2.5 访问器 / 修改器
-----------------
  bool isValid() const           — m_code != None
  bool isEmpty() const           — !isValid()
  Code code() const
  QString message() const
  QString detail() const
  void setDetail(const QString&)
  QMap<QString, QString> context() const
  QString contextValue(const QString& key) const
  void setContextValue(key, value)  — value 为空时删除该 key
  Error withContextValue(key, value) const — 链式调用（返回副本）

2.6 诊断方法
----------
  QString toString() const
    格式：[CodeName] message Detail: detail Context: key=value, ...
    空段自动省略。

  static QString codeToString(Code)
    返回枚举值标识符字符串。

=================================================================
三、Result<T> —— 统一返回值模板
=================================================================

3.1 主模板 Result<T>
------------------
  私有成员：
    bool m_success
    std::optional<T> m_value
    Error m_error

  默认构造 → 失败状态 + Error::unknown()

  静态工厂：
    Result<T>::success(const T&)    — 拷贝值
    Result<T>::success(T&&)         — 移动值
    Result<T>::failure(const QString&)  — 字符串错误（向后兼容）
    Result<T>::failure(const Error&)    — 结构化错误（无效 Error 会 fallback）

  访问器：
    bool isSuccess()        — m_success
    bool isFailure()        — !m_success
    bool hasValue()         — m_value.has_value()
    const T& value()        — Q_ASSERT(hasValue()) + 解引用
    T& value()              — 可变版本
    T valueOr(const T& def) — hasValue() ? *m_value : def
    QString errorMessage()  — m_error.message()
    Error error()           — m_error 副本

3.2 特化 Result<void>
--------------------
  无 m_value 成员。
  无 hasValue() / value() / valueOr() 方法。

  静态工厂：
    Result<void>::success()      — 无参数
    Result<void>::failure(QString)
    Result<void>::failure(Error)

=================================================================
四、Logger —— 日志单例
=================================================================

4.1 设计模式
-----------
  Meyers Singleton：
    - 私有构造、删除拷贝构造/赋值
    - static Logger& instance() 返回局部静态变量（C++11 线程安全）

4.2 枚举 Logger::Level
---------------------
  Debug (0), Info (1), Warning (2), Error (3)

4.3 成员变量（私有）
------------------
  mutable QMutex m_mutex      — 保护所有读写
  QString m_logFilePath        — 日志文件路径
  Level m_minimumLevel         — 最低记录级别（默认 Debug）
  bool m_consoleEnabled        — 是否输出到 stderr（默认 true）
  bool m_fileEnabled           — 是否输出到文件（默认 false）

4.4 配置方法
----------
  setLogFilePath(path) / logFilePath()
  setMinimumLevel(level) / minimumLevel()
  setConsoleEnabled(bool) / isConsoleEnabled()
  setFileEnabled(bool) / isFileEnabled()

4.5 日志方法
----------
  debug(message, category) / info(...) / warning(...) / error(...)
    → 均委托到 log(Level, message, category)

  log(Level, message, category)：
    1. shouldLog(level) → false 则返回
    2. writeLine(formatMessage(...))

4.6 格式
-------
  formatMessage → [yyyy-MM-dd HH:mm:ss.zzz] [LEVEL] [category] message

4.7 Qt 消息处理器集成
-------------------
  static void installQtMessageHandler()
    → 使用 qInstallMessageHandler 将 Qt 日志路由到 Logger
  static void uninstallQtMessageHandler()
    → 恢复原有处理器

  QtMsgType → Logger::Level 映射：
    QtDebugMsg → Debug, QtInfoMsg → Info,
    QtWarningMsg → Warning, QtCriticalMsg/QtFatalMsg → Error
    QtFatalMsg 后调用 abort()

4.8 线程安全
----------
  所有配置读写和 writeLine 均使用 QMutexLocker 保护 m_mutex。

=================================================================
五、GitCommandExecutor —— Git 命令执行器
=================================================================

5.1 嵌套结构体 CommandResult
----------------------------
  int exitCode           — 进程退出码
  QString standardOutput — stdout（QString::fromLocal8Bit 解码）
  QString standardError  — stderr（QString::fromLocal8Bit 解码）

  bool isSuccess()       — exitCode == 0
  QString message()      — stderr 非空则返回 stderr，否则返回 stdout

5.2 成员变量（私有）
------------------
  QString m_gitExecutablePath — git 可执行文件路径（默认 "git"）
  int m_timeoutMs             — 命令超时 ms（默认 30000）

5.3 核心方法 run()
-----------------
  Result<CommandResult> run(arguments, workingDirectory = "")
    1. 创建 QProcess
    2. 设置工作目录（QDir::cleanPath）
    3. 启动 m_gitExecutablePath + arguments
    4. waitForStarted(timeout) — 失败 → ProcessFailed Error
    5. waitForFinished(timeout) — 失败 → Timeout Error（kill 进程）
    6. 成功 → 构造 CommandResult 并返回

  Error 携带 context：executable, arguments, workingDirectory

5.4 公开高层 Git 方法
--------------------
  配置方法：
    gitExecutablePath() / setGitExecutablePath()
    timeoutMs() / setTimeoutMs()

  读取操作：
    checkGitAvailable()           → git --version → Result<void>
    isRepository(path)            → git rev-parse --is-inside-work-tree → Result<bool>
    currentBranch(path)           → git branch --show-current → Result<QString>
    repositoryRoot(path)          → git rev-parse --show-toplevel → Result<QString>
    remoteUrl(path, remote="origin") → git remote get-url → Result<QString>
    statusPorcelain(path)         → git status --porcelain → Result<QString>
    diff(path, filePath="")       → git diff → Result<QString>
    log(path, maxCount=100)       → git log（自定义分隔符格式）→ Result<QString>

  写入操作：
    stageFile(path, file)         → git add -- <file>
    unstageFile(path, file)       → git restore --staged -- <file>
    commit(path, msg)             → git commit -m <msg>（msg 空时提前返回错误）

=================================================================
六、依赖关系图
=================================================================

  Error  ← 无内部依赖（仅 Qt: QMap, QString）
    ↑
  Result<T>  ← #include "error.h"
    ↑
  GitCommandExecutor  ← #include "result.h"
                          + QProcess

  Logger  ← 无内部依赖（独立单例，仅 Qt: QMutex, QFile, QTextStream）

  外部依赖方向（由上到下）：
    services → infrastructure（单向，无循环）

=================================================================
七、设计模式汇总
=================================================================

| 模式 | 位置 |
|------|------|
| Result Monad（Either 模式） | Result<T>, Result<void> |
| 工厂方法 | Error::gitError() 等 5 个；Result::success/failure |
| 模板完全特化 | Result<void> |
| Meyers Singleton | Logger::instance() |
| Builder / 流式接口 | Error::withContextValue() |
| RAII 加锁 | Logger 中 QMutexLocker |
| 匿名命名空间辅助函数 | commandLineText, cleanWorkingDirectory, processError, gitCommandError |
| 第三方系统包装 | GitCommandExecutor 包装 QProcess |
