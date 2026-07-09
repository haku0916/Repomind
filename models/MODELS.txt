=================================================================
MODELS 层技术文档
=================================================================

目录：E:/RepoMind/src/models/
定位：Qt Model/View 架构中的 Model 层——将 domain 数据对象包装为
      QAbstractTableModel / QAbstractListModel，供 UI 组件直接绑定。
      Model 不调用任何 Service、不持有 Controller 引用、不做 git 操作。

=================================================================
一、设计思路
=================================================================

1.1 架构定位
-----------
  Model 位于 Service 与 UI 之间：
    Service → domain 对象 → Controller → Model::setXxx(std::vector<T>) → UI 自动刷新

  Model 的唯一上游数据来源是 Controller（由 Controller 调用 setter）。
  Model 的唯一下游消费者是 Qt View（通过 QAbstractItemModel 接口自动绑定）。

1.2 设计原则
-----------
  - 纯数据容器：Model 只负责存储和索引数据，不执行业务逻辑。
  - Qt 标准接口：所有 Model 继承 QAbstractTableModel 或 QAbstractListModel。
  - 自定义 Role：每个 Model 定义 Role 枚举，规范 Role 前置（Qt::UserRole+1 起）。
  - std::vector 存储：统一使用 std::vector<T> 存储数据，与 Service 返回类型一致。
  - 信号通知：结构变更时调用 beginResetModel/endResetModel 或 beginInsertRows 等。
  - 不依赖外部：Model 只 include domain 头文件和 Qt 头文件。

1.3 文件清单
-----------
  filechangemodel.h / .cpp     — 文件变更列表模型（QAbstractTableModel, 3 列）
  difflinemodel.h / .cpp       — Diff 行展示模型（QAbstractTableModel, 4 列）
  commithistorymodel.h / .cpp  — 提交历史列表模型（QAbstractTableModel, 4 列）
  branchlistmodel.h / .cpp     — 分支列表模型（QAbstractListModel）
  repositorylistmodel.h / .cpp — 仓库列表模型（QAbstractListModel）

=================================================================
二、FileChangeModel —— 文件变更列表模型
=================================================================

2.1 基类
-------
  QAbstractTableModel — 支持三列表格展示（FilePath | Status | Staged）。

2.2 Role 枚举
------------
  规范 Role（Qt::UserRole + 1 起）：
    FilePathRole  — 文件路径 (QString)
    StatusRole    — 文件变更状态枚举值 (int, GitTypes::FileStatus)
    StagedRole    — 是否已暂存 (bool)

  扩展 Role（保持向后兼容，共 20 个）：
    FileChangeRole      — 完整 FileChange 对象
    OldPathRole         — 重命名前的旧路径
    DisplayPathRole     — 用于界面展示的路径（含重命名箭头）
    StatusTextRole      — 文件变更状态文本
    StageStateRole      — 暂存状态枚举值 (int)
    StageStateTextRole  — 暂存状态文本
    IndexStatusRole     — Git porcelain 第一列状态码
    WorktreeStatusRole  — Git porcelain 第二列状态码
    PorcelainCodeRole   — Git porcelain 两字符状态码
    UnstagedRole        — 是否未暂存 (bool)
    PartiallyStagedRole — 是否部分暂存 (bool)
    ConflictRole        — 是否冲突 (bool)
    DeletedRole         — 是否已删除 (bool)
    RenamedRole         — 是否已重命名 (bool)
    UntrackedRole       — 是否未追踪 (bool)
    HasOldPathRole      — 是否有旧路径 (bool)
    ValidRole           — 是否为有效变更项 (bool)

2.3 Column 枚举
--------------
  FilePathColumn = 0 — 文件路径列
  StatusColumn = 1   — 状态列
  StagedColumn = 2   — 暂存列
  ColumnCount = 3     — 总列数

2.4 成员变量
-----------
  std::vector<FileChange> m_fileChanges  — 当前持有的文件变更列表

2.5 Qt 接口重写
--------------
  int rowCount(parent) const        — 返回 m_fileChanges.size()
  int columnCount(parent) const     — 返回 ColumnCount (3)
  QVariant data(index, role) const  — 按 role 返回数据；DisplayRole 按列返回
  bool setData(index, value, role)  — 支持 EditRole/FilePathRole/OldPathRole 等写入
  QVariant headerData(...) const    — "File" / "Status" / "Staged"
  Qt::ItemFlags flags(index) const  — ItemIsEnabled | ItemIsSelectable | ItemIsEditable
  QHash<int,QByteArray> roleNames() — 20 个角色名映射

2.6 数据操作方法
--------------
  void setChanges(const std::vector<FileChange>& changes)  — 规范方法，委托 setFileChanges
  FileChange changeAt(int row) const                      — 规范方法，委托 fileChangeAt
  QString filePathAt(int row) const                       — 规范方法
  void clear()                                             — 规范方法

  void setFileChanges(vector)     — 整体替换（含去重逻辑）
  void addFileChange(FileChange)  — 添加（重复则更新）
  bool updateFileChange(FileChange)— 按路径更新
  bool upsertFileChange(FileChange)— 新增或更新
  bool removeFileChangeAt(int row) — 按行号移除
  bool removeFileChange(path)     — 按路径移除

  查询方法：
    std::vector<FileChange> fileChanges() const
    bool isEmpty() const / int count() const
    FileChange fileChangeAt(row) / fileChangeForPath(path)
    QModelIndex indexForPath(path) / int indexOfPath(path) / bool containsPath(path)

  筛选方法：
    std::vector<FileChange> stagedChanges() const
    std::vector<FileChange> unstagedChanges() const
    std::vector<FileChange> conflictedChanges() const
    int stagedCount() / unstagedCount() / conflictedCount()

2.7 信号
-------
  void fileChangesChanged()                            — 列表结构或内容变化
  void fileChangeAdded(const FileChange&)              — 新变更添加
  void fileChangeUpdated(const FileChange&)            — 变更内容更新
  void fileChangeRemoved(const QString& path)          — 变更移除

2.8 私有方法
-----------
  bool isValidRow(int row) const       — 行号是否在有效范围内
  void emitFileChangeChanged(int row)  — 发射 dataChanged + fileChangeUpdated + fileChangesChanged

2.9 data() DisplayRole 按列分配
-----------------------------
  FilePathColumn → fileChange.displayPath()
  StatusColumn   → fileChange.statusText()
  StagedColumn   → fileChange.stageStateText()

=================================================================
三、DiffLineModel —— Diff 行展示模型
=================================================================

3.1 基类
-------
  QAbstractTableModel — 支持四列表格展示（OldLine# | NewLine# | Content）。

3.2 Role 枚举
------------
  OldLineNumberRole = Qt::UserRole + 1  — 旧文件行号 (int)
  NewLineNumberRole                      — 新文件行号 (int)
  ContentRole                            — 行文本内容 (QString)
  LineTypeRole                           — 行类型枚举值 (int)
  LineTypeTextRole                       — 行类型文本 (QString), 使用 GitTypes::toString()

3.3 Column 枚举
--------------
  OldLineNumberColumn = 0 — 旧文件行号列
  NewLineNumberColumn = 1 — 新文件行号列
  ContentColumn = 2       — diff 内容列
  ColumnCount = 3         — 总列数

3.4 成员变量
-----------
  std::vector<DiffLine> lines_  — 当前持有的 diff 行列表

3.5 Qt 接口重写
--------------
  int rowCount(parent) const        — 返回 lines_.size()
  int columnCount(parent) const     — 返回 ColumnCount (3)
  QVariant data(index, role) const  — 按 role 返回数据，支持行号/内容/类型/前景色/背景色
  QVariant headerData(...) const    — "Old #" / "New #" / "Diff Content"
  QHash<int,QByteArray> roleNames() — 5 个角色名映射

3.6 数据操作方法
--------------
  void setDiff(const Diff& diff)                          — 从 Diff 对象提取所有行
  void setLines(const std::vector<DiffLine>& lines)        — 直接设置行列表
  DiffLine lineAt(int row) const                          — 获取指定行
  void clear()                                            — 清空

3.7 setDiff 处理流程
-------------------
  1. 遍历 diff.files() 获取每个 FileDiff
  2. 文件间插入空行分隔 + 文件路径提示行（── filename ──）
  3. 遍历每个文件的 hunks，插入 hunk 头部行 + 内容行
  4. 调用 setLines() 整体替换

3.8 视觉增强
-----------
  Qt::ForegroundRole:
    新增行 → QColor(#1A7F37) GitHub green
    删除行 → QColor(#CF222E) GitHub red
  Qt::BackgroundRole:
    新增行 → QColor(#DAFBE1) light green
    删除行 → QColor(#FFDBDE) light red
  Qt::ToolTipRole:
    Context 行 → 直接显示行文本
    Added/Removed → "[Added] text" / "[Removed] text"
    类型文本通过 GitTypes::toString(DiffLineType) 获取

=================================================================
四、CommitHistoryModel —— 提交历史列表模型
=================================================================

4.1 基类
-------
  QAbstractTableModel — 支持四列表格展示（Hash | Message | Author | Date）。

4.2 Role 枚举
------------
  规范 Role（Qt::UserRole + 1 起）：
    HashRole      — 完整提交哈希 (QString)
    ShortHashRole — 短提交哈希 (QString, 默认 7 位)
    MessageRole   — 完整提交消息 (QString)
    AuthorRole    — 作者显示文本 (QString)
    DateRole      — 日期显示文本 (QString)

  扩展 Role（共 23 个）：
    CommitRole           — 完整 Commit 对象
    SummaryRole          — 提交摘要
    BodyRole             — 提交正文
    DisplayTitleRole     — 界面展示标题
    AuthorNameRole       — 作者名称
    AuthorEmailRole      — 作者邮箱
    AuthorDateRole       — 作者时间 (QDateTime)
    AuthorDisplayRole    — 界面展示的作者
    AuthorDateTextRole   — 界面展示的作者时间
    CommitterNameRole    — 提交者名称
    CommitterEmailRole   — 提交者邮箱
    CommitterDateRole    — 提交者时间
    ParentHashesRole     — 父提交哈希列表 (QStringList)
    ParentCountRole      — 父提交数量 (int)
    ChangedFilesRole     — 变更文件列表 (QStringList)
    ChangedFileCountRole — 变更文件数量 (int)
    MergeCommitRole      — 是否为合并提交 (bool)
    HasBodyRole          — 是否包含正文 (bool)
    ValidRole            — 是否为有效提交 (bool)

4.3 Column 枚举
--------------
  HashColumn = 0    — 哈希列
  MessageColumn = 1 — 提交消息列
  AuthorColumn = 2  — 作者列
  DateColumn = 3    — 日期列
  ColumnCount = 4   — 总列数

4.4 成员变量
-----------
  std::vector<Commit> m_commits  — 当前持有的提交列表

4.5 Qt 接口重写
--------------
  int rowCount(parent) const        — 返回 m_commits.size()
  int columnCount(parent) const     — 返回 ColumnCount (4)
  QVariant data(index, role) const  — 按 role 返回数据；DisplayRole 按列返回
  bool setData(index, value, role)  — 支持各类角色写入
  QVariant headerData(...) const    — "Hash" / "Message" / "Author" / "Date"
  Qt::ItemFlags flags(index) const  — ItemIsEnabled | ItemIsSelectable | ItemIsEditable
  QHash<int,QByteArray> roleNames() — 23 个角色名映射

4.6 数据操作方法
--------------
  void setCommits(const std::vector<Commit>& commits)      — 整体替换
  void appendCommits(const std::vector<Commit>& commits)   — 批量追加（高效插入）
  Commit commitAt(int row) const                           — 获取指定行
  void clear()                                            — 清空

  查询方法：
    std::vector<Commit> commits() const
    bool isEmpty() const / int count() const
    Commit commitForHash(hash) const  — 按哈希查找（支持完整/短哈希双向匹配）
    QModelIndex indexForHash(hash) / int indexOfHash(hash) / bool containsHash(hash)

  修改方法：
    void addCommit(commit) / bool updateCommit(commit) / bool upsertCommit(commit)
    bool removeCommitAt(row) / bool removeCommit(hash)

  高级查询：
    std::vector<Commit> mergeCommits() const          — 所有合并提交
    std::vector<Commit> commitsTouchingFile(path) const — 涉及指定文件
    int mergeCommitCount() const                      — 合并提交计数
    Commit latestCommit() const                       — 最近一条提交

4.7 哈希匹配算法
--------------
  hashMatches(commitHash, queryHash):
    1. 双方规范化（trim + toLower）
    2. commitHash == queryHash 直接相等
    3. commitHash.startsWith(queryHash) 短查询匹配长哈希
    4. queryHash.startsWith(commitHash) 长查询匹配短哈希

4.8 信号
-------
  void commitsChanged()                    — 列表结构或内容变化
  void commitAdded(const Commit&)          — 新提交添加
  void commitUpdated(const Commit&)        — 提交内容更新
  void commitRemoved(const QString& hash)  — 提交移除

=================================================================
五、BranchListModel —— 分支列表模型
=================================================================

5.1 基类
-------
  QAbstractListModel — 单列列表展示。

5.2 Role 枚举
------------
  NameRole       = Qt::UserRole + 1  — 分支名称（DisplayRole 同）
  IsCurrentRole                       — 是否为当前分支 (bool)
  IsRemoteRole                        — 是否为远程分支 (bool)

5.3 成员变量
-----------
  std::vector<Branch> branches_  — 当前持有的分支列表

5.4 Qt 接口重写
--------------
  int rowCount(parent) const        — 返回 branches_.size()
  QVariant data(index, role) const  — DisplayRole → displayName(), ToolTip → fullName()
  QHash<int,QByteArray> roleNames() — 3 个角色名映射

5.5 数据操作方法
--------------
  void setBranches(const std::vector<Branch>& branches) — 整体替换
  Branch branchAt(int row) const                      — 获取指定行
  QString branchNameAt(int row) const                 — 获取指定行分支名
  void clear()                                         — 清空

=================================================================
六、RepositoryListModel —— 仓库列表模型
=================================================================

6.1 基类
-------
  QAbstractListModel — 单列列表展示。

6.2 Role 枚举
------------
  规范 Role（Qt::UserRole + 1 起）：
    NameRole          — 仓库名称
    PathRole          — 本地仓库路径
    CurrentBranchRole — 当前分支名

  扩展 Role（共 17 个）：
    RepositoryRole   — 完整 Repository 对象
    IdRole           — 仓库唯一标识
    DisplayNameRole  — 界面展示名称
    DefaultBranchRole— 默认分支
    RemoteNameRole   — 远程名
    RemoteUrlRole    — 远程地址
    ProviderRole     — 托管平台枚举 (int)
    ProviderTextRole — 托管平台文本
    StateRole        — 仓库状态枚举 (int)
    StateTextRole    — 仓库状态文本
    LastOpenedAtRole — 最近打开时间 (QDateTime)
    FavoriteRole     — 是否收藏 (bool)
    ValidRole        — 是否可用 (bool)
    MissingRole      — 是否路径缺失 (bool)
    HasRemoteRole    — 是否配置远程 (bool)

6.3 成员变量
-----------
  std::vector<Repository> m_repositories  — 当前持有的仓库列表

6.4 Qt 接口重写
--------------
  int rowCount(parent) const        — 返回 m_repositories.size()
  QVariant data(index, role) const  — DisplayRole → displayName(), CheckStateRole → 收藏状态
  bool setData(index, value, role)  — 支持收藏/名称/分支/远程等写入
  Qt::ItemFlags flags(index) const  — ItemIsEnabled | ItemIsSelectable | ItemIsEditable | ItemIsUserCheckable
  QHash<int,QByteArray> roleNames() — 17 个角色名映射

6.5 数据操作方法
--------------
  void setRepositories(const std::vector<Repository>&) — 整体替换
  void addRepository(const Repository&)               — 添加（重复则更新）
  void removeRepository(const QString& path)          — 按路径移除
  Repository repositoryAt(int row) const              — 获取指定行
  void clear()                                        — 清空

  查询方法：
    std::vector<Repository> repositories() const
    bool isEmpty() / int count()
    Repository repositoryForPath(path) / QModelIndex indexForPath(path)
    int indexOfPath(path) / bool containsPath(path)

  修改方法：
    bool updateRepository(repo) / bool upsertRepository(repo)
    bool removeRepositoryAt(row)
    bool setFavorite(path, bool) — 设置收藏状态

6.6 信号
-------
  void repositoriesChanged()                              — 列表结构或内容变化
  void repositoryAdded(const Repository&)                — 新仓库添加
  void repositoryUpdated(const Repository&)              — 仓库内容更新
  void repositoryRemoved(const QString& localPath)       — 仓库移除

6.7 Provider/State 文本转换
-------------------------
  data() 中使用 GitTypes::toString(repository.provider()) 获取 ProviderTextRole
  data() 中使用 GitTypes::toString(repository.state()) 获取 StateTextRole

=================================================================
七、依赖关系
=================================================================

  Model 仅依赖：
    - domain/ 下的对应头文件（gittypes.h, branch.h, commit.h, diff.h, filechange.h, repository.h）
    - Qt 头文件（QAbstractTableModel, QAbstractListModel, QVariant, QModelIndex 等）

  Model 不依赖：
    - infrastructure/ 中的任何文件
    - services/ 中的任何文件
    - controllers/ 中的任何文件
    - ui/ 中的任何文件
    - app/ 中的任何文件

  依赖方向：
    models/ → domain/ → Qt Core
    （单向，无循环）

=================================================================
八、重构历史
=================================================================

  1. 基类对齐：FileChangeModel/CommitHistoryModel 从 QAbstractListModel → QAbstractTableModel
  2. 存储统一：全部从 QList<T> → std::vector<T>
  3. Role 重构：规范 Role 前置（Qt::UserRole+1 起），扩展 Role 后置
  4. 列支持：新增 columnCount() 和 headerData() 实现
  5. 规范方法补齐：setChanges/changeAt/filePathAt/appendCommits 等
  6. 命名对齐：LocalPathRole → PathRole（RepositoryListModel）
