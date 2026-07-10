# TEST 层

## 模块作用

测试层。提供 10 个测试类覆盖从底层 Git 命令执行到上层 Model 行为的全链路测试。
无测试框架依赖，纯 C++ 实现：每个测试类有 `runAll(QString* errorMessage)` 入口，
各测试方法返回 `bool`，失败通过 `errorMessage` 输出错误信息。

**文件（10 个测试头）：** `TestUtils.h`（共享工具）、`gitcommandexecutortest.h`、
`diffparsetest.h`、`branchservicetest.h`、`repositoryservicetest.h`、
`settingservicetest.h`、`syncservicetest.h`、`filechangemodeltest.h`、
`commithistorymodeltest.h`、`branchlistmodeltest.h`

---

## 暴露和调用的接口

### 通用测试接口（所有 9 个测试类统一模式）

```cpp
class XxxTest {
public:
    XxxTest();
    bool runAll(QString* errorMessage = nullptr);  // 顺序执行所有测试，遇错即停
    // N 个测试方法，每个返回 bool
    bool testMethodName(QString* errorMessage = nullptr) const;
private:
    bool fail(QString* errorMessage, const QString& message) const;  // → 改用 TestUtils::fail
};
```

### TestUtils（`TestUtils.h`，inline 函数）

```cpp
namespace TestUtils {
    inline bool fail(QString* errorMessage, const QString& message) {
        if (errorMessage) *errorMessage = message;
        return false;
    }
}
```

### 测试类清单

| 测试类 | 测试目标 | 测试数 | 测试类型 |
|---|---|---|---|
| **GitCommandExecutorTest** | `GitCommandExecutor::run()` | 4 | 单元+集成 |
| **DiffParseTest** | domain 数据结构（FileChange/Commit/Branch/DiffLine/GitTypes） | 11 | 单元 |
| **BranchServiceTest** | `BranchService`（含 GitService 真机集成） | 12 | 空指针+集成 |
| **RepositoryServiceTest** | `RepositoryService` + SettingsService 委托 | 18 | 空指针+状态+集成 |
| **SettingServiceTest** | `SettingsService`（QSettings 读写） | 37 | 单元 |
| **SyncServiceTest** | `SyncService`（含真机集成） | 10 | 空指针+集成 |
| **FileChangeModelTest** | `FileChangeModel` + `DiffLineModel` | 17 | 单元 |
| **CommitHistoryModelTest** | `CommitHistoryModel` | 17 | 单元 |
| **BranchListModelTest** | `BranchListModel` + `RepositoryListModel` | 19 | 单元 |

**总计 145 个测试方法。**

### 调用方

- **main.cpp** — 通过 `--run-xxx` 命令行参数触发对应测试类
  - 单测：`runSingleTest<XxxTest>(name)` → 构造 + `runAll`
  - 全测：`runAllTests()` → 9 次 `runAndReport`（汇总 PASS/FAIL 计数）
  - 正常模式：`Application::run()` 启动 GUI

---

## 主要函数

### 测试入口模式（`main.cpp`）

```
detectRunMode(argv):
  --help              → printHelp()
  --run-all-tests     → runAllTests() → 9 个 runAndReport → 输出汇总
  --run-xxx           → runSingleTest<XxxTest>(name) → 输出 PASS 或 FAIL
  无参数              → QApplication + Application::run()
```

### GitCommandExecutorTest 关键测试

| 测试 | git 命令 | 验证点 |
|---|---|---|
| `gitVersionCanExecute` | `git --version` | stdout 以 `"git version"` 开头 |
| `invalidGitCommandReturnsError` | `git repomind-invalid` | exitCode ≠ 0 + error 非空 |
| `gitStatusFailsInNormalDirectory` | `git status --porcelain`（非 git 目录） | exitCode ≠ 0 |
| `gitStatusWorksInTestRepository` | `git init` → `git status --porcelain` | exitCode = 0 + stderr 为空 |

### DiffParseTest 关键测试

| 类别 | 测试方法 | 验证示例 |
|---|---|---|
| FileChange status | `fileChangeStatusFromPorcelain` | 19 个 porcelain 码（`M`/`A`/`D`/`R`/`??`/`UU`/`AA`/`DD` 等） |
| Commit info | `commitBasicInfoPersistence` | hash/shortHash/summary/body/message/parentHashes/isMergeCommit |
| Commit parsing | `commitMessageParsing` | `setMessage("title\n\nbody")` → summary="title"/body="body" |
| Branch | `branchCurrentFlagCorrectness` | 默认/命名/远程/ref 全名构造函数 + `setCurrent/setFullName` |
| DiffLine | `diffLineTypeFromLine` | 9 行输入（`+added`/`-removed`/` context`/`@@`/`---`/`+++` 等） |

### Service 集成测试共用模式

```
1. 创建 QTemporaryDir（自动清理）
2. initTempRepo(path)：
     git init → git -c user.name=Test commit --allow-empty -m "init"
3. 构造 GitService + XxxService(gitService)
4. 调用 Service 方法 → 验证 Result
5. 验证副作用（如分支列表是否更新）
```

### Model 单元测试共用模式

```
1. 构造 Model 实例
2. 构造 domain 对象 → 调用 Model::setXxx(vector)
3. 验证 rowCount/columnCount
4. 逐角色调用 model->data(index, role) 验证返回值
5. 调用 model->setData(index, value, role) 验证修改
6. 验证 headerData/roleNames/flags/clear/count
```

### 空指针保护测试（4 个 Service 测试类各有）

所有方法在注入 `nullptr` 时都必须返回失败 `Result` 而不是崩溃：
```cpp
SyncService service(nullptr);
auto result = service.fetch("/some/repo");
// 验证: result.isSuccess() == false
```
