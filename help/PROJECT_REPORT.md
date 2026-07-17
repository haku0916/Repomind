# RepoMind 项目详细报告

## 一、项目概述

**RepoMind** 是一个基于 **Qt6 C++** 的 AI 辅助 Git 图形化客户端，采用 DDD 分层架构，在提供完整 Git 日常操作界面的基础上，集成大语言模型能力实现自动生成 Conventional Commits 规范提交信息和提交前智能代码审查。

- **语言**: C++17
- **UI 框架**: Qt 6.5+ (Widgets)
- **构建系统**: CMake 3.19+
- **平台**: Windows / Linux / macOS
- **Git 交互**: 通过 QProcess 调用系统 git CLI

---

## 二、架构设计

### 2.1 分层架构

```
┌─────────────────────────────────────────────────────┐
│               UI 层 (src/ui/)                        │
│   MainWindow, 各 Page 组件, 对话框, 复用组件         │
└──────────────────────┬──────────────────────────────┘
                       │ 信号/槽
┌──────────────────────▼──────────────────────────────┐
│             Controllers (src/controllers/)           │
│   MainController 统筹调度 17 个子控制器               │
└──────────────────────┬──────────────────────────────┘
                       │ 业务编排
┌──────────────────────▼──────────────────────────────┐
│              Services (src/services/)                │
│   GitService 核心 + 15 个领域 Service + GitTaskRunner │
└──────────────────────┬──────────────────────────────┘
                       │ 命令执行
┌──────────────────────▼──────────────────────────────┐
│          Infrastructure (src/infrastructure/)        │
│   GitCommandExecutor, Result<T>, Error, Logger, HTTP │
└──────────────────────┬──────────────────────────────┘
                       │
┌──────────────────────▼──────────────────────────────┐
│            Domain (src/domain/)                      │
│   纯数据结构: Repository, Commit, Branch, Diff, ...  │
└─────────────────────────────────────────────────────┘
```

### 2.2 目录结构

| 目录 | 文件数 | 职责 |
|---|---|---|
| `app/` | 4 | Application 启动器, AppContext 依赖注入容器 |
| `cli/` | 10 | CLI 模式入口、命令解析、AI 命令实现 |
| `controllers/` | 34 | MVC 控制器，桥接 UI 与 Service |
| `domain/` | 30 | 领域实体、值对象、枚举、工具函数 |
| `infrastructure/` | 12 | 基础设施：Git 执行、HTTP、日志、Result/Error |
| `models/` | 24 | Qt Model/View 数据模型 |
| `services/` | 34 | 业务逻辑服务 |
| `services/providers/` | 6 | 代码托管平台 Provider (GitHub/GitLab/Gitee) |
| `ui/` | 46 | Qt Widgets 界面组件 |
| `resources/` | 14 | 图标 SVG、主题 QSS、Qt 资源文件 |
| `test/` | 34 | 单元测试 |
| `theme/` | 4 | 主题管理 |
| `help/` | 15 | 文档、设计稿、Git Hook 模板 |

---

## 三、功能模块详解

### 3.1 仓库管理

| 功能 | 实现状态 | 调用链 |
|---|---|---|
| 打开本地仓库 | ✅ | `RepositorySidebar` → `RepositoryController` → `GitService::openRepository` → `git rev-parse --show-toplevel` + `git branch --show-current` |
| 初始化新仓库 | ✅ | `RepositoryController` → `GitService::init` → `git init <path>` |
| 克隆远程仓库 | ✅ | `CloneDialog` → `RepositoryController` → `GitService::clone` → `git clone <url> <path>` |
| 最近仓库列表 | ✅ | `SettingsService` 通过 QSettings 持久化，`RepositoryListModel` 管理 |
| 关闭仓库 | ✅ | `MainController::closeCurrentRepository` 清空所有 Model |

### 3.2 文件状态管理

| 功能 | 实现状态 | 调用链 |
|---|---|---|
| 查看工作区/暂存区状态 | ✅ | `ChangesController` → `GitService::status` → `git status --porcelain` → 解析 porcelain 码 |
| 区分文件状态 | ✅ | Modified, Added, Deleted, Renamed, Untracked, Conflict |
| 暂存单个文件 | ✅ | `git add -- <file>` |
| 暂存全部文件 | ✅ | 先 `git status` 获取列表，逐文件 `git add` |
| 取消暂存单个文件 | ✅ | `git restore --staged -- <file>` |
| 取消暂存全部文件 | ✅ | 逐文件 `git restore --staged` |
| 放弃变更 | ❌ | 接口预留，`GitService::restoreFile` 未实现 |

### 3.3 Diff 可视化

| 功能 | 实现状态 | 说明 |
|---|---|---|
| 行内 Diff 视图 | ✅ | `Diff::fromUnifiedDiff` 解析 unified diff 文本为结构化 `DiffLine` |
| 语法着色 | ✅ | 新增/删除/上下文行分别着色（绿/红/默认） |
| 暂存区/工作区 Diff | ✅ | `git diff` / `git diff --cached` |
| 提交 Diff | ✅ | `git show <hash>` |
| Stash Diff | ✅ | `git stash show -p stash@{n}` |
| 大文件提示 | ❌ | 未实现 |

### 3.4 提交管理

| 功能 | 实现状态 | 调用链 |
|---|---|---|
| 填写消息提交 | ✅ | `CommitPanel` → `ChangesController::commit` → `git commit -m <msg>` |
| 查看提交历史 | ✅ | `HistoryController` → `GitService::commitHistory` → `git log --date=iso-strict` |
| 提交历史树形图 | ✅ | `HistoryController::loadCommitGraph` → `git log --all --topo-order` → `CommitGraphModel::buildLayout` 构建 DAG |
| 查看提交详情 | ✅ | `CommitHistoryModel` 缓存查询 + `git show <hash>` 获取 diff |
| 搜索/过滤提交 | ✅ | 按作者 `filterByAuthor()`、按关键字 `searchByMessage()` |
| Commit Graph 右键操作 | ✅ | Checkout Commit, Create Branch at Commit, Reset (soft/mixed/hard) |

### 3.5 分支管理

| 功能 | 实现状态 | 调用链 |
|---|---|---|
| 列出分支 | ✅ | `BranchController` → `git for-each-ref refs/heads refs/remotes` → 解析 tab 分隔格式 |
| 创建分支 | ✅ | `git branch <name>` |
| 在指定提交处创建分支 | ✅ | `git branch <name> <hash>` |
| 切换分支 | ✅ | `git checkout <name>` |
| 删除分支 | ✅ | `git branch -d/-D <name>` |
| 重命名分支 | ✅ | `git branch -m <old> <new>` |
| 合并分支（基础） | ✅ | `git merge <name>` |
| 合并分支（增强） | ✅ | `MergeController` → 异步 + 冲突检测 + `MergeDialog` 选择目标分支 |
| 变基（增强） | ✅ | `RebaseController` → 异步 + 冲突检测 + `RebaseDialog` |
| Ahead/Behind 统计 | ✅ | `git rev-list --left-right --count` |

### 3.6 远程仓库管理

| 功能 | 实现状态 | 调用链 |
|---|---|---|
| 列出 Remote | ✅ | `git remote` / `git remote -v` |
| 添加 Remote | ✅ | `git remote add <name> <url>` |
| 删除 Remote | ✅ | `git remote remove <name>` |
| 重命名 Remote | ✅ | `git remote rename <old> <new>` |
| 修改 Remote URL | ✅ | `git remote set-url <name> <url>` |

### 3.7 同步操作

| 功能 | 实现状态 | 调用链 |
|---|---|---|
| Fetch | ✅ | `SyncController` → `git fetch <remote>` |
| Pull | ✅ | `SyncController` → `git pull` |
| Push | ✅ | `SyncController` → `git push <remote> <branch>` |

### 3.8 Stash 管理

| 功能 | 实现状态 | 调用链 |
|---|---|---|
| 列出 Stash | ✅ | `git stash list` → 正则解析 `stash@{n}: <msg>` |
| 保存 Stash | ✅ | `git stash push -m <msg>` |
| 应用 Stash | ✅ | `git stash apply stash@{n}` |
| 删除 Stash | ✅ | `git stash drop stash@{n}` |
| 查看 Stash Diff | ✅ | `git stash show -p stash@{n}` |

### 3.9 冲突检测与合并工具

| 功能 | 实现状态 | 说明 |
|---|---|---|
| 检测冲突 | ✅ | `git diff --name-only --diff-filter=U` + `git status --porcelain` 检测 U/AA/DD 码 |
| 识别冲突类型 | ✅ | 检测 `.git/rebase-merge` 判断 merge vs rebase |
| 解析冲突标记 | ✅ | `ConflictResolver` 解析 `<<<<<<<` / `=======` / `>>>>>>>` 标记 |
| 接受 Ours | ✅ | `git checkout --ours <file>` |
| 接受 Theirs | ✅ | `git checkout --theirs <file>` |
| 手动编辑合并 | ✅ | `ConflictResolver` 编辑器支持直接修改 |
| 标记已解决 | ✅ | `git add <file>` |
| 三方合并视图 | ✅ | `ThreeWayMergeViewer` 显示 BASE/OURS/THEIRS 三栏 |

### 3.10 AI 功能

#### 3.10.1 AI 自动生成 Commit Message

| 特性 | 说明 |
|---|---|
| 输入 | `git diff --cached`（暂存区 diff） |
| 截断 | 8,000 字符 |
| Prompt | System: Conventional Commits 规范要求；User: diff 内容 |
| 输出格式 | JSON `{type, scope, subject, body}` |
| 容错解析 | 4 层回退：直解析 JSON → 去 markdown 包裹 → 提取首尾花括号 → 纯文本推断 |
| 用户交互 | "Generate" 按钮 → 显示建议 → "Use This" 填入消息框 |
| API 超时 | 120 秒 |
| 支持模型 | OpenAI / Anthropic / DeepSeek / Moonshot / Zhipu / Qwen / Ollama |

#### 3.10.2 AI 智能代码审查

| 特性 | 说明 |
|---|---|
| 审查范围 | Staged diff (`git diff --cached`) 或 Working tree diff (`git diff`) |
| 截断 | 15,000 字符 |
| 检测类型 | Bug、安全漏洞、性能问题、代码风格、可维护性问题 |
| 严重度 | critical / high / medium / low / info（5 级，带颜色编码） |
| 输出格式 | JSON 数组 `[{file, line, severity, category, title, message, suggestion}]` |
| 容错解析 | 5 层回退：直解析 → 去包裹 → 提取方括号 → `{"findings":[...]}` 包装 → 单对象回退 |
| 用户交互 | ReviewPanel 左右分栏（发现列表 + 详情 HTML）+ 底部统计栏 |
| Cancel 支持 | ✅ `CodeReviewService::cancel()` |

### 3.11 CLI 模式

| 功能 | 说明 |
|---|---|
| 入口 | `main.cpp` 检测无 `-` 前缀的首个参数即为子命令 |
| 子命令 | `commit-message`（生成提交信息）、`review`（代码审查） |
| 输入 | 标准输入或文件读取 diff |
| 输出 | 标准输出（JSON 格式） |
| 用途 | 脚本集成、CI 流水线、Git Hook |
| 代码位置 | `src/cli/CliMain.cpp`, `CliApplication`, `CliCommandParser` |

### 3.12 Pull Requests

| 功能 | 实现状态 | 说明 |
|---|---|---|
| 平台支持 | ✅ | GitHub, GitLab, Gitee（Strategy 模式） |
| 查看 PR 列表 | ✅ | `PullRequestController::loadPullRequests` |
| 创建 PR | ✅ | `PullRequestController::createPullRequest` |
| 合并 PR | ✅ | `PullRequestController::mergePullRequest` |
| 认证 | ✅ | OAuth Token 方式，`CredentialStore` 持久化 |

### 3.13 认证

| 功能 | 实现状态 | 说明 |
|---|---|---|
| 登录 | ✅ | `LoginDialog` 支持多平台 |
| Token 存储 | ✅ | `CredentialStore` 通过 QSettings 存储 |
| 自动恢复登录 | ✅ | `AuthController::restoreLogin` 启动时自动尝试所有已配置平台 |

### 3.14 终端

| 功能 | 实现状态 | 说明 |
|---|---|---|
| 内嵌命令行终端 | ✅ | `TerminalWidget` 支持直接输入 git 命令 |
| 命令日志 | ✅ | `GitService::setCommandLogCallback` 记录所有 git 命令到终端 |

### 3.15 主题与设置

| 功能 | 实现状态 | 说明 |
|---|---|---|
| Light/Dark 主题 | ✅ | `ThemeManager` + `themes/light/style.qss` / `themes/dark/style.qss` |
| AI 配置 | ✅ | Provider, API Key, Model 可配置 |
| Git 路径配置 | ✅ | 可指定 git 可执行文件路径 |
| 默认克隆路径 | ✅ | 可配置 |

---

## 四、数据流与设计模式

### 4.1 核心数据流

```
用户操作 → UI 信号
  → Controller (协调)
    → Service (业务逻辑)
      → GitService (统一 Git API)
        → GitCommandExecutor::run()
          → QProcess::start("git", args)
            → 返回 CommandResult {exitCode, stdout, stderr}
        ← 解析输出为 Domain 对象
      ← Result<T>
    ← 更新 Model
  ← Model 信号 → UI 自动刷新
```

### 4.2 设计模式

| 模式 | 应用位置 | 说明 |
|---|---|---|
| **MVC** | 全局 | UI(Views) → Controller → Model，Qt 信号/槽解耦 |
| **Strategy** | `ICodeHostingProvider` → GitHub/GitLab/Gitee Provider | 多平台 PR 操作 |
| **Template Method** | `BaseListModel<T>`, `BaseTableModel<T,Cols>`, `BaseKeyedTableModel<T,K,Cols>` | 模型层基类提取通用逻辑 |
| **Observer** | Qt 信号/槽 | UI 绑定 Model，Model 变化自动刷新视图 |
| **Dependency Injection** | `AppContext` | 集中创建并注入所有依赖 |
| **Result Monad** | `Result<T>` + `Error` | 函数式错误处理，链式传播 |
| **Command Pattern** | `CliCommand` | CLI 子命令统一接口 |
| **CRTP** | `EqualityOperators<T>`, `Operators.h` | 自动生成 `operator!=` |

### 4.3 异步执行机制

`GitTaskRunner` 提供 **22 个异步槽函数**，使用统一模式：

```
GitTaskRunner::xxxSlot(params)
  → startTask(name)                                    // 计数器+1, emit busyChanged
  → const GitService service = m_service                // 值拷贝，线程安全
  → QPointer<GitTaskRunner> self(this)                  // 防止 use-after-free
  → QtConcurrent::run([=]() {
      auto result = service.xxxMethod(params);           // 后台线程同步执行 git
      if (!self) return;
      QMetaObject::invokeMethod(self, [=]() {            // QueuedConnection 回主线程
          if (!self) return;
          emit xxxFinished(result.isSuccess(), ...);
          finishTask(name);                              // 计数器-1, emit busyChanged
      });
    })
```

### 4.4 错误传播机制

```
GitCommandExecutor::run() 失败
  → Result<T>::failure(Error{code, message, detail, context})
→ GitService 透传
→ XxxService 透传
→ Controller:
    emit errorOccurred(operation, errorMessage)
    emit xxxFinished(false, errorMessage)
→ MainController::onSubControllerError()
    → emit globalError(title, message)
    → ToastManager::showError() + Logger::error()
```

---

## 五、领域模型

### 5.1 核心实体

| 实体 | 关键字段 | 说明 |
|---|---|---|
| `Repository` | id, name, localPath, currentBranch, defaultBranch, remoteName, remoteUrl, provider, state, lastOpenedAt | 仓库元数据 |
| `Branch` | name, fullName, type(Local/Remote), headCommitHash, lastCommitSummary, upstreamName, aheadCount, behindCount, isCurrent | 分支信息 |
| `Commit` | hash, parentHashes, authorName/Email/Date, committerName/Email/Date, summary, body, changedFiles | 提交记录 |
| `FileChange` | path, oldPath, indexStatus, worktreeStatus, status, stageState | 文件变更状态 |
| `Diff` | files → FileDiff → hunks → DiffHunk → lines → DiffLine | 结构化 diff |
| `Stash` | index, message, branchName, commitHash | Stash 条目 |
| `ConflictFile` | path, conflictType(merge/rebase), exists | 冲突文件 |
| `GitOperationResult` | success, hasConflicts, conflictFiles, message, operationType, targetBranch | Merge/Rebase 结果 |
| `MergeFileContent` | baseContent, oursContent, theirsContent | 三方合并内容 |
| `Tag` | name, targetHash | Git 标签 |
| `Account` | platform, platformDisplayName | 已登录账号 |
| `PullRequest` | number, title, body, state, head, base | Pull Request |
| `CommitMessageSuggestion` | type, scope, subject, body | AI 生成的提交信息建议 |
| `ReviewFinding` | file, line, severity, category, title, message, suggestion, codeSnippet | AI 代码审查发现 |
| `CommandLogEntry` | commandLine, workingDir, exitCode, output | 终端命令日志 |

### 5.2 重要枚举 (GitTypes)

| 枚举 | 值 |
|---|---|
| `BranchType` | Local, Remote |
| `DiffLineType` | Context, Addition, Deletion, Header, HunkHeader |
| `FileStatus` | Untracked, Modified, Added, Deleted, Renamed, Copied, UpdatedButUnmerged, Ignored, Unknown |
| `StageState` | Unstaged, Staged, Partial, Conflict |
| `RepositoryState` | Unknown, Ready, Missing, NotGitRepository |
| `RemoteProvider` | Unknown, GitHub, GitLab, Gitee, Bitbucket |

---

## 六、外部依赖

### 6.1 Qt6 模块

| 模块 | 用途 |
|---|---|
| `Qt::Core` | 事件循环、字符串、QProcess(git 子进程)、QSettings |
| `Qt::Widgets` | 所有 GUI 组件 |
| `Qt6::Concurrent` | `QtConcurrent::run` 异步任务 |
| `Qt6::Network` | `QNetworkAccessManager` HTTP/HTTPS（AI API 调用） |
| `Qt6::Svg` | SVG 图标渲染 |

### 6.2 系统依赖

- **git CLI**: 必须安装，路径可配置（默认 `"git"` 从 PATH 查找）
- 无其他 C/C++ 库依赖

---

## 七、测试覆盖

### 7.1 测试文件

| 测试文件 | 覆盖内容 |
|---|---|
| `gitcommandexecutortest` | Git 命令执行器的基本功能 |
| `diffparsetest` | Unified diff 文本解析 |
| `RepositoryServiceTest` | 仓库打开/初始化流程 |
| `BranchServiceTest` | 分支 CRUD 操作 |
| `SyncServiceTest` | 远程同步操作 |
| `SettingServiceTest` | 设置读写 |
| `FileChangeModelTest` | 文件变更模型 + DiffLineModel |
| `CommitHistoryModelTest` | 提交历史模型 |
| `BranchListModelTest` | 分支列表模型 + RepositoryListModel |
| `StashServiceTest` | Stash 操作 |
| `StashListModelTest` | Stash 列表模型 |
| `RemoteServiceTest` | Remote 操作 |
| `AIServiceTest` | AI 服务配置 |
| `CommitMessageServiceTest` | Commit Message 生成 |
| `CodeReviewServiceTest` | 代码审查 |
| `AuthServiceTest` | 认证服务 |
| `CredentialStoreTest` | 凭据存储 |
| `PullRequestServiceTest` | PR 操作 |
| `PullRequestModelTest` | PR 模型 |
| `ReviewFindingModelTest` | 审查发现模型 |
| `CliCommandParserTest` | CLI 命令解析 |
| `GenerateCommitCommandTest` | CLI commit-message 命令 |
| `ReviewCommandTest` | CLI review 命令 |

### 7.2 运行方式

```bash
RepoMind --run-all-tests              # 运行所有测试
RepoMind --run-<testname>test         # 运行单个测试
```

---

## 八、构建系统

- **CMake 3.19+** with `qt_standard_project_setup()`
- 单一可执行文件 `RepoMind`（GUI + CLI + 测试共用）
- 自动 MOC/UIC/RCC 处理
- `qt_generate_deploy_app_script` 生成部署脚本

---

## 九、文件统计

| 类别 | 文件数 | 代码行数（估计） |
|---|---|---|
| 领域层 (domain) | 30 | ~2,500 |
| 基础设施层 (infrastructure) | 12 | ~1,800 |
| 服务层 (services) | 34 | ~5,000 |
| 模型层 (models) | 24 | ~3,000 |
| 控制器层 (controllers) | 34 | ~3,500 |
| UI 层 (ui) | 46 | ~8,000 |
| 应用/入口 (app, cli, main) | 16 | ~2,500 |
| 测试 (test) | 34 | ~4,000 |
| 资源/主题/文档 | 33 | ~2,000 |
| **总计** | **~263** | **~32,000** |
