=================================================================
TEST 层技术文档
=================================================================

目录：E:/RepoMind/src/test/
定位：测试层——手动执行的黑盒/灰盒测试。不依赖任何测试框架，
      使用纯 C++ bool 返回值 + 可选 errorMessage 字符串。

=================================================================
一、设计思路
=================================================================

1.1 测试架构
-----------
  - 无测试框架（无 Google Test、无 QtTest）
  - 每个测试类包含一个 runAll() 入口 + 多个独立测试方法
  - 测试方法返回 bool（true=通过），通过 QString* errorMessage 输出错误信息
  - runAll() 顺序执行所有测试方法，遇第一处失败即返回
  - 服务集成测试使用 QTemporaryDir 创建临时 git 仓库

1.2 通用模式
-----------
  fail(errorMessage, message) — 每个测试类的私有方法：
    if (errorMessage) *errorMessage = message;
    return false;
  所有测试方法通过此方法统一报错。

1.3 测试调用方式
--------------
  main.cpp 可能提供 --run-<name> 命令行参数触发对应测试类。

1.4 文件清单（13 个文件）
--------------------------
  gitcommandexecutortest.h / .cpp   — 4 个测试
  diffparsetest.h / .cpp            — 11 个测试
  BranchServiceTest.h / .cpp        — 12 个测试
  RepositoryServiceTest.h / .cpp    — 18 个测试
  SettingServiceTest.h / .cpp       — 37 个测试
  SyncServiceTest.h / .cpp          — 10 个测试
  diffparsetest.cpp_agent.txt       — diffparsetest 变更记录

  总计 92 个测试方法。

=================================================================
二、GitCommandExecutorTest
=================================================================

  测试对象：GitCommandExecutor

  测试方法（4 个）：
    gitVersionCanExecute
      → git --version 能否执行并返回 "git version" 开头的输出
    invalidGitCommandReturnsError
      → 无效命令返回非零退出码且含错误输出
    gitStatusFailsInNormalDirectory
      → 在非 git 目录执行 git status 应报错
    gitStatusWorksInTestRepository
      → 在 git init 的临时仓库中 git status 应成功

  辅助方法：
    initializeRepository — git init + QDir 验证
    commandOutput — 格式化 CommandResult 为错误信息
    fail

  超时设置：10000ms

=================================================================
三、DiffParseTest
=================================================================

  测试对象：domain 数据结构（FileChange, Commit, Branch, DiffLine, GitTypes）

  测试分类（4 类 11 个测试）：

  FileChange 状态测试（3 个）：
    fileChangeStatusFromPorcelain
      → 19 个 porcelain 码（M/A/D/R/C/T/??/!!/UU/AA/DD/AU/UA/DU/UD）
        解析为正确的 FileStatus
    fileChangeStatusGettersAndSetters
      → 7 个子测试：默认构造、路径+状态构造、setter/getter、
        便捷方法(isStaged/isDeleted/isConflict)、displayPath/statusText、
        isPartiallyStaged、isConflict via StageState
    fileChangeEquality
      → operator==/!= 基于 path + status + stageState

  Commit 信息保存测试（3 个）：
    commitBasicInfoPersistence
      → hash/shortHash/valid/summary/body/message/parentHashes/
        isMergeCommit/changedFiles/displayTitle/operator==
    commitMessageParsing
      → setMessage 拆分 summary/body / 空消息 / 纯 summary / 仅 body
    commitAuthorInfoPersistence
      → author/committer 的 name/email/date / displayAuthor 回退链 /
        displayDate 格式化

  Branch 当前分支标记测试（2 个）：
    branchCurrentFlagCorrectness
      → 6 个子测试：默认/命名/远程/ref 全名/refTypeFromName/setFullName
    branchDefaultNotCurrent
      → 默认 not current / ahead/behind/hash 独立性 /
        upstream/diverged/syncStatusText/displayName/shortHeadCommitHash/
        负数 ahead/behind 截断 / operator==

  DiffLine 类型表示测试（3 个）：
    diffLineTypeRepresentation
      → 8 个子测试：所有 Type 值的构造和 getter
    diffLineTypeFromLine
      → 9 个输入字符串的 GitTypes::diffLineTypeFromLine 解析
    diffLineDisplayPrefix
      → 6 个 Type 值的 displayPrefix 返回值

=================================================================
四、BranchServiceTest
=================================================================

  测试对象：BranchService（含 GitService + GitCommandExecutor）

  空指针保护测试（7 个）：
    listBranchesNullGitService / currentBranchNullGitService /
    createBranchNullGitService / checkoutBranchNullGitService /
    deleteBranchNullGitService / mergeBranchNullGitService /
    renameBranchNullGitService
    → 全部注入 nullptr GitService，验证返回失败（不崩溃）

  集成测试（5 个）：
    listBranchesWithTempRepo
      → 临时仓库中列出分支（至少 1 个本地分支）
    currentBranchWithTempRepo
      → 当前分支名非空
    createAndDeleteBranch
      → 创建 → 确认存在 → 强制删除 → 确认不存在
    checkoutBranch
      → 创建 → 切换 → 验证 currentBranch() 返回新分支名
    renameBranch
      → 创建 → 重命名 → 验证旧名消失、新名出现

  辅助函数（匿名命名空间）：
    initTempRepo — git init + git commit --allow-empty

=================================================================
五、RepositoryServiceTest
=================================================================

  测试对象：RepositoryService（含 GitService + SettingsService）

  空指针保护测试（5 个）：
    openRepositoryNullGitService / initRepositoryNullGitService /
    cloneRepositoryNullGitService / currentBranchNullGitService /
    isGitRepositoryNullGitService

  状态管理测试（3 个）：
    currentRepositoryWhenNoneOpen
      → 无已打开仓库时 currentRepository() 应失败
    closeRepositoryMatchingPath
      → 打开 → 匹配关闭 → currentRepository() 应失败
    closeRepositoryNonMatchingPath
      → 不匹配路径的关闭不应影响 currentRepository

  集成测试（4 个）：
    openRepositoryWithTempRepo      → 打开有效仓库 + 验证
    initRepositoryThroughService    → initRepository → 验证
    currentBranchWithTempRepo       → 分支名非空
    isGitRepositoryWithTempRepo     → repo=true, normalDir=false

  SettingsService 委托测试（6 个）：
    recentRepositoriesNullSettingsService  → nullptr 安全
    recentRepositoryPathsNullSettingsService → nullptr 安全
    addRecentRepositoryNullSettingsService → nullptr 安全
    removeRecentRepositoryNullSettingsService → nullptr 安全
    recentRepositoriesDelegation     → 完整增删查委托
    recentRepositoryPathsDelegation  → 路径提取委托

=================================================================
六、SettingServiceTest
=================================================================

  测试对象：SettingsService（QSettings 包装）

  基本信息（2 个）：
    organizationNameMatchesConstructor
    applicationNameMatchesConstructor

  maxRecentRepositories（3 个）：
    默认值 20 / set+get / 非正值截断

  lastOpenedRepositoryPath（2 个）：
    默认空 / set+get

  defaultClonePath（2 个）：
    非空回退 / set+get

  gitExecutablePath（3 个）：
    非空默认 / set+get / 空字符串回退到 "git"

  Theme（2 个）：
    默认 System / 设置+读取

  themeToString（3 个）：System→"system", Light→"light", Dark→"dark"

  themeFromString（4 个）：
    正常/不区分大小写/空白trim/未知→System

  mainWindowGeometry（2 个）：默认空 / set+get

  mainWindowState（2 个）：默认空 / set+get

  通用键值（3 个）：默认回退 / 字符串set+get / int set+get

  contains（2 个）：存在key→true, 不存在→false

  remove（1 个）：remove后contains=false

  最近仓库管理（9 个）：
    初始空 / add / 去重 / 空路径忽略 / remove / 不存在的remove /
    setRepositories替换 / clear / maxCount限制

=================================================================
七、SyncServiceTest
=================================================================

  测试对象：SyncService（含 GitService）

  空指针保护测试（7 个）：
    fetchNullGitService / pullNullGitService / pushNullGitService /
    pushWithRemoteNullGitService / listRemotesNullGitService /
    addRemoteNullGitService / removeRemoteNullGitService

  集成测试（3 个）：
    fetchWithoutRemote
      → 无 remote 的仓库执行 fetch 应报错（不崩溃）
    listRemotesWithTempRepo
      → 默认无 remote
    addAndRemoveRemote
      → add → 确认存在 → remove → 确认不存在
