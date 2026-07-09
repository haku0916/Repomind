=================================================================
DOMAIN 层技术文档
=================================================================

目录：E:/RepoMind/src/domain/
定位：纯数据结构层——定义 Git 相关实体的数据类型、枚举常量、工具函数。
      不包含任何业务逻辑、不调用任何 Service、不依赖 Qt Widget。
      仅依赖 Qt Core（QString、QDateTime、QStringList、QMetaType）。

=================================================================
一、设计思路
=================================================================

1.1 分层定位
-----------
  domain 位于架构的最底层（仅高于 infrastructure）：
    infrastructure → domain → services → models/controllers → ui

  domain 的职责是"数据类型"，不是"数据操作"：
    - 定义 Branch、Commit、FileChange、Diff 等纯数据类
    - 定义 GitTypes 命名空间下的枚举和工具函数
    - 每个类提供 getter/setter、isValid()、operator== 等基础方法
    - 不做 git 命令调用、不做文件 IO

1.2 设计原则
-----------
  - 值语义（Value Semantics）：所有 domain 类均为可拷贝的值类型，
    通过 Q_DECLARE_METATYPE 注册到 Qt 元类型系统，可在 QVariant 中传递。
  - 自包含验证：每个类提供 isValid() 方法，允许调用方判断数据完整性。
  - 静态工厂/解析方法：提供 fromXxx() 静态方法从原始文本解析数据。
  - 复用 GitTypes：所有枚举统一定义在 GitTypes 命名空间中，
    各 domain 类通过 using 别名或直接引用 GitTypes 枚举，避免重复定义。
  - 无外部依赖：domain 类只 include Qt 头文件和 gittypes.h，
    不依赖 infrastructure/services/models/ui 中任何头文件。

1.3 文件清单
-----------
  gittypes.h              — 基础枚举 + 工具函数（核心文件）
  gittypes.cpp            — 空实现（仅为编译单元存在）
  branch.h / branch.cpp   — 分支数据类
  commit.h / commit.cpp   — 提交数据类
  diff.h / diff.cpp       — Diff 数据类（DiffLine / DiffHunk / FileDiff / Diff）
  filechange.h / filechange.cpp — 文件变更数据类
  repository.h / repository.cpp — 仓库数据类

=================================================================
二、gittypes.h —— GitTypes 命名空间
=================================================================

2.1 概述
-------
  GitTypes 是 domain 层的"基类命名空间"。它定义了整个项目中所有 Git 相关
  枚举类型的唯一来源，以及配套的解析函数和 toString 转换函数。
  其他 domain 类（Branch、FileChange、DiffLine 等）通过 using 别名或
  直接引用方式复用这些枚举，不再在类内部重复定义。

2.2 枚举定义
-----------

  ┌────────────────────────────────────────────────────────────────┐
  │ enum class ObjectType { Unknown, Commit, Tree, Blob, Tag }     │
  │ Git 底层对象类型。                                              │
  └────────────────────────────────────────────────────────────────┘

  ┌────────────────────────────────────────────────────────────────┐
  │ enum class RefType { Unknown, LocalBranch, RemoteBranch,       │
  │                      Tag, Head }                               │
  │ Git 引用类型。用于 refTypeFromName() 的返回值。                 │
  └────────────────────────────────────────────────────────────────┘

  ┌────────────────────────────────────────────────────────────────┐
  │ enum class RepositoryState { Unknown, Ready, Missing,          │
  │     NotGitRepository, BareRepository, DetachedHead, Merging,   │
  │     Rebasing, CherryPicking, Reverting }                       │
  │ 仓库当前状态。值取自 git status 解析结果。                      │
  └────────────────────────────────────────────────────────────────┘

  ┌────────────────────────────────────────────────────────────────┐
  │ enum class RemoteProvider { Unknown, GitHub, GitLab,           │
  │                             Bitbucket, Other }                 │
  │ 远程代码托管平台。从 remote URL 推断。                          │
  └────────────────────────────────────────────────────────────────┘

  ┌────────────────────────────────────────────────────────────────┐
  │ enum class BranchType { Local, Remote }                        │
  │ 分支类型。                                                      │
  │ ▸ Branch 类通过 using Branch::Type = GitTypes::BranchType 复用 │
  └────────────────────────────────────────────────────────────────┘

  ┌────────────────────────────────────────────────────────────────┐
  │ enum class FileStatus { Unknown, Added, Modified, Deleted,     │
  │    Renamed, Copied, TypeChanged, Untracked, Ignored, Conflicted}│
  │ 文件变更类型。取值来自 git status --porcelain 的解析结果。      │
  │ ▸ FileChange 类通过 using Status = GitTypes::FileStatus 复用   │
  └────────────────────────────────────────────────────────────────┘

  ┌────────────────────────────────────────────────────────────────┐
  │ enum class StageState { Unknown, Unstaged, Staged,             │
  │                         PartiallyStaged, Conflict }            │
  │ 文件暂存状态。                                                  │
  │ ▸ FileChange 类通过 using StageState = GitTypes::StageState 复用│
  └────────────────────────────────────────────────────────────────┘

  ┌────────────────────────────────────────────────────────────────┐
  │ enum class DiffLineType { Unknown, Context, Added, Removed,    │
  │                           HunkHeader, NoNewline }              │
  │ Diff 行类型。与 DiffLine::Type 取值一致（待统一）。             │
  └────────────────────────────────────────────────────────────────┘

2.3 常量定义
-----------
  inline constexpr const char* LocalBranchRefPrefix  = "refs/heads/";
  inline constexpr const char* RemoteBranchRefPrefix = "refs/remotes/";
  inline constexpr const char* TagRefPrefix          = "refs/tags/";

2.4 工具函数详解
---------------

  路径处理函数：
  ┌────────────────────────────────────────────────────────────────┐
  │ normalizePath(const QString& path) → QString                   │
  │   将反斜杠替换为正斜杠，去除首尾空白。                          │
  │   用于统一 Windows/Unix 路径格式。                              │
  └────────────────────────────────────────────────────────────────┘

  ┌────────────────────────────────────────────────────────────────┐
  │ cleanDiffPath(const QString& path) → QString                   │
  │   清理 diff 输出中的路径前缀（"a/"、"b/"）。                    │
  │   若路径为 "/dev/null" 则返回空字符串。                         │
  └────────────────────────────────────────────────────────────────┘

  Hash 处理函数：
  ┌────────────────────────────────────────────────────────────────┐
  │ shortHash(const QString& hash, int length = 7) → QString       │
  │   截取 hash 的前 length 位。hash 短于 length 时返回原值。       │
  └────────────────────────────────────────────────────────────────┘

  引用名处理函数：
  ┌────────────────────────────────────────────────────────────────┐
  │ shortRefName(const QString& refName) → QString                 │
  │   从完整 ref 名中提取短名：                                     │
  │     "refs/heads/main"        → "main"                          │
  │     "refs/remotes/origin/main"→ "origin/main"                  │
  │     "refs/tags/v1.0"         → "v1.0"                          │
  └────────────────────────────────────────────────────────────────┘

  ┌────────────────────────────────────────────────────────────────┐
  │ refTypeFromName(const QString& refName) → RefType              │
  │   从 ref 全名判断引用类型：                                     │
  │     "HEAD"              → RefType::Head                        │
  │     "refs/heads/*"      → RefType::LocalBranch                 │
  │     "refs/remotes/*"    → RefType::RemoteBranch                │
  │     "refs/tags/*"       → RefType::Tag                         │
  │     其他               → RefType::Unknown                      │
  └────────────────────────────────────────────────────────────────┘

  ┌────────────────────────────────────────────────────────────────┐
  │ remoteNameFromBranchName(const QString& branchName) → QString   │
  │   从远程分支名中提取 remote 名：                                │
  │     "origin/main"  → "origin"                                  │
  │     "main"         → ""（无 remote）                           │
  └────────────────────────────────────────────────────────────────┘

  ┌────────────────────────────────────────────────────────────────┐
  │ localNameFromRemoteBranchName(const QString& branchName)→QString│
  │   从远程分支名中提取本地分支名：                                │
  │     "origin/main"  → "main"                                    │
  │     "main"         → "main"                                    │
  └────────────────────────────────────────────────────────────────┘

  远程平台识别函数：
  ┌────────────────────────────────────────────────────────────────┐
  │ remoteProviderFromUrl(const QString& remoteUrl)→RemoteProvider  │
  │   从远程 URL 推断托管平台：                                     │
  │     "github.com"    → GitHub                                   │
  │     "gitlab.com"    → GitLab                                   │
  │     "bitbucket.org" → Bitbucket                                │
  │     其他非空 URL    → Other                                    │
  │     空 URL         → Unknown                                   │
  └────────────────────────────────────────────────────────────────┘

  porcelain 解析函数：
  ┌────────────────────────────────────────────────────────────────┐
  │ fileStatusFromPorcelain(const QString& code) → FileStatus      │
  │   从 git status --porcelain 的两字符状态码解析文件变更类型。    │
  │   解析逻辑按优先级：??(Untracked)→!!(Ignored)→U/AA/DD 等       │
  │   (Conflicted)→R(Renamed)→C(Copied)→A(Added)→D(Deleted)       │
  │   →T(TypeChanged)→M(Modified)→Unknown                          │
  └────────────────────────────────────────────────────────────────┘

  ┌────────────────────────────────────────────────────────────────┐
  │ stageStateFromPorcelain(const QString& code) → StageState      │
  │   从 git status --porcelain 的两字符状态码解析暂存状态。        │
  │   解析逻辑：??→Unstaged, U/AA/DD→Conflict,                     │
  │   索引+工作区均有变更→PartiallyStaged,                          │
  │   仅索引变更→Staged, 仅工作区变更→Unstaged                      │
  └────────────────────────────────────────────────────────────────┘

  Diff 行类型解析函数：
  ┌────────────────────────────────────────────────────────────────┐
  │ diffLineTypeFromLine(const QString& line) → DiffLineType       │
  │   从一行 diff 文本判断行类型：                                  │
  │     "@@" 开头 → HunkHeader                                     │
  │     "\ No newline" → NoNewline                                 │
  │     "+" 开头（非 "+++"）→ Added                                │
  │     "-" 开头（非 "---"）→ Removed                              │
  │     " " 开头 → Context                                         │
  └────────────────────────────────────────────────────────────────┘

  toString 函数系列（每个枚举一个重载）：
  ┌────────────────────────────────────────────────────────────────┐
  │ toString(ObjectType)       → "Commit"/"Tree"/"Blob"/"Tag"      │
  │ toString(RefType)          → "LocalBranch"/"RemoteBranch"等    │
  │ toString(RepositoryState)  → "Ready"/"Missing"/"Merging"等     │
  │ toString(RemoteProvider)   → "GitHub"/"GitLab"/"Bitbucket"等   │
  │ toString(BranchType)       → "Local"/"Remote"                  │
  │ toString(FileStatus)       → "Added"/"Modified"/"Deleted"等    │
  │ toString(StageState)       → "Unstaged"/"Staged"等             │
  │ toString(DiffLineType)     → "Context"/"Added"/"Removed"等     │
  └────────────────────────────────────────────────────────────────┘

  元类型注册（文件末尾）：
    Q_DECLARE_METATYPE(GitTypes::ObjectType)
    Q_DECLARE_METATYPE(GitTypes::RefType)
    Q_DECLARE_METATYPE(GitTypes::RepositoryState)
    Q_DECLARE_METATYPE(GitTypes::RemoteProvider)
    Q_DECLARE_METATYPE(GitTypes::BranchType)
    Q_DECLARE_METATYPE(GitTypes::FileStatus)
    Q_DECLARE_METATYPE(GitTypes::StageState)
    Q_DECLARE_METATYPE(GitTypes::DiffLineType)
  所有枚举均注册到 Qt 元类型，可在 QVariant 和信号槽中传递。

=================================================================
三、Branch —— 分支数据类
=================================================================

3.1 文件
-------
  branch.h / branch.cpp

3.2 基类与元类型
---------------
  无基类。Q_DECLARE_METATYPE(Branch) 已注册。

3.3 类型体系
-----------
  使用 GitTypes::BranchType（Local / Remote）替代内部枚举。
  Branch 不再定义自己的 Type 枚举，所有类型引用统一为 GitTypes::BranchType。

3.4 构造函数
-----------
  Branch()
    默认构造：type = Local, current = false, ahead/behind = 0。

  Branch(const QString& name)
    通过 refTypeFromName(name) 自动推断类型：
      传入 "refs/heads/main" → type = Local
      传入 "refs/remotes/origin/main" → type = Remote

  Branch(const QString& name, GitTypes::BranchType type)
    显式指定类型。

3.5 成员变量（私有）
------------------
  QString m_name             — 分支短名（如 "main", "origin/main"）
  QString m_fullName         — 完整 ref 名（如 "refs/heads/main"）
  GitTypes::BranchType m_type— Local / Remote
  bool m_current             — 是否为 HEAD 指向的当前分支
  QString m_remoteName       — 该分支关联的远程名（如 "origin"）
  QString m_upstreamName     — 上游分支名
  int m_aheadCount           — 领先上游的提交数
  int m_behindCount          — 落后上游的提交数
  QString m_headCommitHash   — HEAD 提交的完整 hash
  QString m_lastCommitSummary— 最新提交的概要
  QDateTime m_lastCommitDate — 最新提交的时间

3.6 公开方法
-----------
  名称/路径：
    QString name() const                — 返回短名
    void setName(const QString& name)   — 设置短名（自动解析 remoteName）
    QString fullName() const            — 返回完整 ref 名
    void setFullName(const QString&)    — 设置全名（自动推断类型）

  类型判断：
    GitTypes::BranchType type() const   — 返回分支类型
    void setType(GitTypes::BranchType)  — 设置类型
    bool isLocal() const                — m_type == Local
    bool isRemote() const               — m_type == Remote

  当前分支标记：
    bool isCurrent() const              — 是否为 HEAD
    void setCurrent(bool current)

  远程/上游：
    QString remoteName() const          — 远程名
    void setRemoteName(const QString&)
    QString upstreamName() const        — 上游分支
    void setUpstreamName(const QString&)
    bool hasUpstream() const            — 是否设置了上游

  同步计数：
    int aheadCount() const              — 领先提交数
    void setAheadCount(int)             — 负数自动修正为 0
    int behindCount() const             — 落后提交数
    void setBehindCount(int)            — 负数自动修正为 0
    bool isSynced() const               — ahead == 0 && behind == 0
    bool hasUnpushedCommits() const     — ahead > 0
    bool hasUnpulledCommits() const     — behind > 0
    bool hasDiverged() const            — ahead > 0 && behind > 0

  HEAD 提交：
    QString headCommitHash() const
    void setHeadCommitHash(const QString&)
    QString shortHeadCommitHash(int length = 7) const  — 短 hash

  最新提交信息：
    QString lastCommitSummary() const
    void setLastCommitSummary(const QString&)
    QDateTime lastCommitDate() const
    void setLastCommitDate(const QDateTime&)

  工具方法：
    bool isValid() const                — name 非空
    QString displayName() const         — 显示用名称（空则 "Unnamed branch"）
    QString syncStatusText() const      — 同步状态文本（如 "3 ahead, 1 behind"）

  运算符：
    bool operator==(const Branch&) const
      fullName 均非空 → 比较 fullName + type
      否则 → 比较 type + name
    bool operator!=(const Branch&) const

  静态工具方法（已移除——委托到 GitTypes）：
    原 shortNameFromRef()          → 使用 GitTypes::shortRefName()
    原 remoteNameFromBranchName()  → 使用 GitTypes::remoteNameFromBranchName()
    原 localNameFromRemoteBranchName()→ 使用 GitTypes::localNameFromRemoteBranchName()
    原 typeToString()             → 使用 GitTypes::toString(BranchType)
    原 shortHashFromHash()        → 使用 GitTypes::shortHash()

=================================================================
四、Commit —— 提交数据类
=================================================================

4.1 文件
-------
  commit.h / commit.cpp

4.2 基类与元类型
---------------
  无基类。Q_DECLARE_METATYPE(Commit) 已注册。

4.3 构造函数
-----------
  Commit()                           — 默认空提交
  Commit(const QString& hash)        — 以 hash 构造
  Commit(const QString& hash, const QString& summary)

4.4 成员变量（私有）
------------------
  QString m_hash              — 完整提交哈希
  QString m_summary           — 提交概要（message 首行）
  QString m_body              — 提交正文（message 其余部分）
  QString m_authorName        — 作者名
  QString m_authorEmail       — 作者邮箱
  QDateTime m_authorDate      — 作者时间
  QString m_committerName     — 提交者名
  QString m_committerEmail    — 提交者邮箱
  QDateTime m_committerDate   — 提交者时间
  QStringList m_parentHashes  — 父提交哈希列表
  QStringList m_changedFiles  — 变更文件列表

4.5 公开方法
-----------
  基本属性：
    QString hash() const              — 完整哈希
    void setHash(const QString&)
    QString shortHash(int length = 7) const  — 短哈希

  消息：
    QString summary() const           — 摘要（首行）
    void setSummary(const QString&)
    QString body() const              — 正文
    void setBody(const QString&)
    QString message() const           — 完整消息（summary + "\n\n" + body）
    void setMessage(const QString&)    — 解析为 summary 和 body

  作者信息：
    QString authorName() const
    void setAuthorName(const QString&)
    QString authorEmail() const
    void setAuthorEmail(const QString&)
    QDateTime authorDate() const
    void setAuthorDate(const QDateTime&)

  提交者信息：
    QString committerName() const
    void setCommitterName(const QString&)
    QString committerEmail() const
    void setCommitterEmail(const QString&)
    QDateTime committerDate() const
    void setCommitterDate(const QDateTime&)

  父提交：
    QStringList parentHashes() const
    void setParentHashes(const QStringList&)  — 清空后逐个添加
    void addParentHash(const QString&)        — 去重添加

  变更文件：
    QStringList changedFiles() const
    void setChangedFiles(const QStringList&)  — 清空后逐个添加
    void addChangedFile(const QString&)       — 去重添加

  状态判断：
    bool isValid() const      — hash 非空
    bool isMergeCommit() const— parentHashes.size() > 1
    bool hasBody() const      — body 非空

  显示方法：
    QString displayTitle() const
      summary 非空 → summary，否则 hash 非空 → shortHash，否则 "Untitled commit"
    QString displayAuthor() const
      authorName 非空 → authorName，否则 authorEmail 非空 → email，否则 "Unknown author"
    QString displayDate(const QString& format = "yyyy-MM-dd HH:mm") const

  静态工具方法：
    static QString shortHashFromHash(const QString& hash, int length = 7)
    static QString summaryFromMessage(const QString& message)— 取首行
    static QString bodyFromMessage(const QString& message)   — 取首行之后

  运算符：
    bool operator==(const Commit&) const  — 按 hash 比较
    bool operator!=(const Commit&) const

=================================================================
五、Diff —— Diff 数据类族
=================================================================

5.1 概述
-------
  diff.h / diff.cpp 定义了 4 个类，构成从细到粗的 diff 数据层次：
    DiffLine   — 单行 diff（最细粒度）
    DiffHunk   — 单个 hunk（一组 diff 行）
    FileDiff   — 单个文件的 diff（多个 hunk）
    Diff       — 整个 diff（多个文件的 diff）

5.2 DiffLine —— Diff 单行
-------------------------

  构造函数：
    DiffLine()                              — 空行（Type::Unknown, lineNumber = -1）
    DiffLine(Type type, const QString& text)
    DiffLine(Type type, const QString& text, int oldLineNumber, int newLineNumber)

  内部枚举 Type（待统一为 GitTypes::DiffLineType）：
    Unknown, Context, Added, Removed, HunkHeader, NoNewline

  成员变量：
    Type m_type           — 行类型
    QString m_text        — 行文本
    int m_oldLineNumber   — 旧文件行号，-1 表示无
    int m_newLineNumber   — 新文件行号，-1 表示无

  公开方法：
    Type type() const / void setType(Type)
    QString text() const / void setText(const QString&)
    int oldLineNumber() const / void setOldLineNumber(int)
    int newLineNumber() const / void setNewLineNumber(int)
    bool isAdded() const       — type == Added
    bool isRemoved() const     — type == Removed
    bool isContext() const     — type == Context
    bool isHunkHeader() const  — type == HunkHeader
    QString displayPrefix() const  — 前缀字符（+/-/" "/\）

  静态方法：
    static Type typeFromLine(const QString& line)
      解析逻辑：@@→HunkHeader, \ No newline→NoNewline,
               +→Added, -→Removed, " "→Context
      注：与 GitTypes::diffLineTypeFromLine() 逻辑相同
    static QString typeToString(Type type)

5.3 DiffHunk —— Diff 块
-----------------------

  构造函数：
    DiffHunk()
    DiffHunk(const QString& header)  — 自动调用 parseHeader()

  成员变量：
    QString m_header          — hunk 头部（如 "@@ -1,3 +1,4 @@"）
    int m_oldStart            — 旧文件起始行号
    int m_oldLineCount        — 旧文件影响行数
    int m_newStart            — 新文件起始行号
    int m_newLineCount        — 新文件影响行数
    QList<DiffLine> m_lines   — hunk 内的 diff 行

  公开方法：
    QString header() const / void setHeader(const QString&)
    int oldStart() const / void setOldStart(int)
    int oldLineCount() const / void setOldLineCount(int)
    int newStart() const / void setNewStart(int)
    int newLineCount() const / void setNewLineCount(int)
    QList<DiffLine> lines() const / void setLines(const QList<DiffLine>&)
    void addLine(const DiffLine& line)
    bool isValid() const              — header 非空
    int addedLineCount() const        — 遍历统计 isAdded()
    int removedLineCount() const      — 遍历统计 isRemoved()

  解析方法：
    void parseHeader()
      使用正则表达式 "^@@\\s+-(\\d+)(?:,(\\d+))?\\s+\\+(\\d+)(?:,(\\d+))?\\s+@@"
      解析 hunk 头部中的行号信息。行数缺省时默认为 1。
    static DiffHunk fromHeader(const QString& header)

5.4 FileDiff —— 文件级 Diff
---------------------------

  构造函数：
    FileDiff()
    FileDiff(const QString& path)

  成员变量：
    QString m_oldPath       — 旧文件路径
    QString m_newPath       — 新文件路径
    bool m_binary           — 是否为二进制 diff
    bool m_newFile          — 是否为新文件
    bool m_deletedFile      — 是否为删除文件
    bool m_renamed          — 是否为重命名
    QList<DiffHunk> m_hunks — 文件内的 hunk 列表

  公开方法：
    QString oldPath() const / void setOldPath(const QString&)   — 自动 cleanGitPath
    QString newPath() const / void setNewPath(const QString&)   — 自动 cleanGitPath
    QString displayPath() const
      renamed → "oldPath -> newPath"，否则返回 newPath 或 oldPath
    bool isBinary() const / void setBinary(bool)
    bool isNewFile() const / void setNewFile(bool)
    bool isDeletedFile() const / void setDeletedFile(bool)
    bool isRenamed() const / void setRenamed(bool)
    QList<DiffHunk> hunks() const / void setHunks(const QList<DiffHunk>&)
    void addHunk(const DiffHunk& hunk)
    bool isValid() const            — oldPath 或 newPath 非空
    int addedLineCount() const      — 遍历所有 hunk 统计
    int removedLineCount() const    — 遍历所有 hunk 统计

  静态方法：
    static QString cleanGitPath(const QString& path)
      去除 "a/" "b/" 前缀，将 "\" 转 "/"，"/dev/null" 返回空串

5.5 Diff —— 整体 Diff
---------------------

  构造函数：
    Diff()
    Diff(const QString& rawText)

  成员变量：
    QString m_rawText           — git diff 原始文本
    QList<FileDiff> m_files     — 文件级 diff 列表

  公开方法：
    QString rawText() const / void setRawText(const QString&)
    QList<FileDiff> files() const / void setFiles(const QList<FileDiff>&)
    void addFile(const FileDiff& fileDiff)
    void clear()                        — 清空 rawText 和 files
    bool isEmpty() const                — files 为空且 rawText 为空
    int fileCount() const               — 文件数量
    int addedLineCount() const          — 遍历所有文件统计
    int removedLineCount() const        — 遍历所有文件统计

  静态工厂方法：
    static Diff fromUnifiedDiff(const QString& text)
      完整的 unified diff 文本解析器。逐行解析：
        "diff --git " → 新文件开始
        "new file mode" → 标记新文件
        "deleted file mode" → 标记删除文件
        "similarity index" → 标记重命名
        "Binary files " → 标记二进制
        "--- " → 旧文件路径
        "+++ " → 新文件路径
        "@@" → hunk 头部，触发 DiffHunk::fromHeader()
        其他行 → DiffLine::typeFromLine() 解析并累加行号

=================================================================
六、FileChange —— 文件变更数据类
=================================================================

6.1 文件
-------
  filechange.h / filechange.cpp

6.2 类型体系
-----------
  通过 using 别名复用 GitTypes 枚举：
    using Status     = GitTypes::FileStatus;
    using StageState = GitTypes::StageState;

  这样 FileChange::Status::Added 等写法仍然有效，但实际类型是 GitTypes::FileStatus。

6.3 构造函数
-----------
  FileChange()                                          — Status::Unknown
  FileChange(const QString& path)
  FileChange(const QString& path, Status status)
  FileChange(const QString& path, Status status, StageState stageState)

6.4 成员变量（私有）
------------------
  QString m_path          — 当前文件路径（含 cleanPath 处理）
  QString m_oldPath       — 重命名前的旧路径
  Status m_status         — 文件变更类型（GitTypes::FileStatus）
  StageState m_stageState — 暂存状态（GitTypes::StageState）
  QString m_indexStatus   — Git porcelain 第一列状态码（单字符）
  QString m_worktreeStatus— Git porcelain 第二列状态码（单字符）

6.5 公开方法
-----------
  路径：
    QString path() const / void setPath(const QString&)       — 自动 cleanPath
    QString oldPath() const / void setOldPath(const QString&) — 自动 cleanPath

  状态：
    Status status() const / void setStatus(Status)
    StageState stageState() const / void setStageState(StageState)
    QString indexStatus() const / void setIndexStatus(const QString&)
    QString worktreeStatus() const / void setWorktreeStatus(const QString&)

  布尔判断：
    bool isValid() const          — path 非空
    bool isStaged() const         — stageState == Staged
    bool isUnstaged() const       — stageState == Unstaged
    bool isPartiallyStaged() const— stageState == PartiallyStaged
    bool isConflict() const       — status == Conflicted || stageState == Conflict
    bool isDeleted() const        — status == Deleted
    bool isRenamed() const        — status == Renamed
    bool isUntracked() const      — status == Untracked
    bool hasOldPath() const       — oldPath 非空

  显示方法：
    QString displayPath() const
      renamed → "oldPath -> newPath"，否则返回 path
    QString statusText() const     — 委托 GitTypes::toString(status)
    QString stageStateText() const — 委托 GitTypes::toString(stageState)
    QString porcelainCode() const  — indexStatus + worktreeStatus

  静态方法：
    static Status statusFromPorcelain(const QString& code)
      → 委托 GitTypes::fileStatusFromPorcelain()
    static StageState stageStateFromPorcelain(const QString& code)
      → 委托 GitTypes::stageStateFromPorcelain()
    static QString statusToString(Status status)
      → 委托 GitTypes::toString(FileStatus)
    static QString stageStateToString(StageState stageState)
      → 委托 GitTypes::toString(StageState)
    static QString cleanPath(const QString& path)
      → 委托 GitTypes::normalizePath()

  运算符：
    bool operator==(const FileChange&) const — 比较 path + oldPath + status + stageState
    bool operator!=(const FileChange&) const

=================================================================
七、Repository —— 仓库数据类
=================================================================

7.1 文件
-------
  repository.h / repository.cpp

7.2 类型体系
-----------
  内部枚举（与 GitTypes 对应，待统一）：
    enum class Provider { Unknown, GitHub, GitLab, Bitbucket, Other }
      ← 对应 GitTypes::RemoteProvider
    enum class State { Unknown, Ready, Missing, NotGitRepository }
      ← 对应 GitTypes::RepositoryState 的子集

7.3 构造函数
-----------
  Repository()                                  — Provider::Unknown, State::Unknown
  Repository(const QString& localPath)          — 自动推断 name
  Repository(const QString& localPath, const QString& name)

7.4 成员变量（私有）
------------------
  QString m_id             — 仓库唯一标识（默认取 localPath）
  QString m_name           — 仓库名称（默认取路径最后一段）
  QString m_localPath      — 本地绝对路径（经 QDir::cleanPath 规范化）
  QString m_currentBranch  — 当前分支名
  QString m_defaultBranch  — 默认分支
  QString m_remoteName     — 默认远程名（如 "origin"）
  QString m_remoteUrl      — 远程地址
  Provider m_provider      — 托管平台
  State m_state            — 仓库状态
  QDateTime m_lastOpenedAt — 最近打开时间
  bool m_favorite          — 是否已收藏

7.5 公开方法
-----------
  基本信息：
    QString id() const / void setId(const QString&)
    QString name() const / void setName(const QString&)
    QString localPath() const / void setLocalPath(const QString&) — 自动生成 id/name

  分支：
    QString currentBranch() const / void setCurrentBranch(const QString&)
    QString defaultBranch() const / void setDefaultBranch(const QString&)

  远程：
    QString remoteName() const / void setRemoteName(const QString&)
    QString remoteUrl() const / void setRemoteUrl(const QString&) — 自动推断 provider

  平台与状态：
    Provider provider() const / void setProvider(Provider)
    State state() const / void setState(State)

  时间与标记：
    QDateTime lastOpenedAt() const / void setLastOpenedAt(const QDateTime&)
    bool isFavorite() const / void setFavorite(bool)

  判断方法：
    bool isValid() const        — localPath 非空 && state == Ready
    bool hasRemote() const       — remoteUrl 非空
    bool isMissing() const       — state == Missing
    bool isGitHubRepository() const — provider == GitHub

  显示：
    QString displayName() const  — name 非空 → name，否则 → nameFromPath

  静态方法：
    static QString normalizePath(const QString& path)
      将相对路径转为 QDir::cleanPath 规范化后的绝对路径
    static QString nameFromPath(const QString& path)
      取路径最后一段（QFileInfo::fileName）
    static Provider providerFromRemoteUrl(const QString& remoteUrl)
      与 GitTypes::remoteProviderFromUrl 逻辑相同
    static QString providerToString(Provider provider)
    static QString stateToString(State state)

  运算符：
    bool operator==(const Repository&) const  — 按 id 比较
    bool operator!=(const Repository&) const

=================================================================
八、依赖关系图
=================================================================

  gittypes.h （最底层，无 domain 内依赖）
      ↑
      ├── branch.h       → 使用 GitTypes::BranchType, RefType, shortRefName 等
      ├── commit.h       → 无直接依赖（独立）
      ├── diff.h         → 无直接依赖（DiffLine::Type 待统一）
      ├── filechange.h   → 使用 GitTypes::FileStatus, StageState, normalizePath 等
      └── repository.h   → 无直接依赖（内部 Provider/State 待统一）

  所有 domain .cpp 文件仅 include 自己的 .h 和 Qt 头文件
  （filechange.cpp 的静态方法委托到 GitTypes 函数）

  外部依赖：
    仅 Qt Core：
      QDateTime, QString, QStringList, QList, QMetaType,
      QRegularExpression (仅 diff.cpp 用于解析 hunk header)

=================================================================
九、之前重构的变更摘要
=================================================================

  1. Branch::Type 枚举删除 → 统一使用 GitTypes::BranchType
  2. Branch 的 5 个静态工具函数删除 → 委托到 GitTypes:: 对应函数
  3. Branch::setFullName/构造函数 → 新增 refTypeFromName() 自动类型推断
  4. Branch::operator== → 新增 m_type 比较
  5. FileChange::Status/StageState 枚举删除 → using 别名指向 GitTypes
  6. FileChange 的 5 个静态工具函数删除 → 委托到 GitTypes::
  7. FileChange::setPath/setOldPath → 使用 GitTypes::normalizePath()

  待完成：
  - DiffLine::Type → GitTypes::DiffLineType 统一（diff.h 尚未重构）
  - Repository::Provider → GitTypes::RemoteProvider 统一
  - Repository::State → GitTypes::RepositoryState 统一（需补充状态值）
