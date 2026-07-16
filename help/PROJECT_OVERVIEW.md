# RepoMind 项目简介

## 一句话概述

**RepoMind** 是一个基于 Qt6 C++ 的 AI 辅助 Git 图形化客户端，在提供完整 Git 操作界面的同时集成大语言模型，实现自动生成提交信息和智能代码审查。

---

## 技术栈

| 项目 | 选型 |
|---|---|
| 语言 | C++17 |
| UI 框架 | Qt 6.5+ (Widgets) |
| 构建系统 | CMake 3.19+ |
| 平台 | Windows / Linux / macOS |
| Git 交互 | 系统 git CLI（通过 QProcess） |
| AI 支持 | OpenAI / Anthropic / DeepSeek / Moonshot / Zhipu / Qwen / Ollama |

---

## 核心功能

### 基础 Git 操作

- **仓库管理**: 打开、初始化、克隆、最近列表
- **文件状态**: 暂存区/工作区文件变更查看，支持 Stage/Unstage（单个及批量）
- **Diff 可视化**: 结构化 diff 展示，新增/删除行着色
- **提交管理**: 提交历史列表、树形图（DAG）、提交详情与 diff
- **分支管理**: 创建/切换/删除/重命名/合并/变基，支持 ahead/behind 统计
- **远程仓库**: Fetch/Pull/Push，多 Remote 配置
- **Stash**: 保存/应用/删除/查看 diff
- **冲突处理**: 冲突检测、三方合并视图、接受 ours/theirs、手动编辑、标记已解决

### AI 辅助能力

- **自动生成 Commit Message**: 分析暂存区 diff，生成符合 Conventional Commits 规范的提交信息（type/scope/subject/body），支持编辑后提交
- **智能代码审查**: 提交前对 diff 进行 Bug/安全/性能/风格分析，分级输出（critical/high/medium/low/info），给出修改建议

### 其他功能

- **CLI 模式**: 命令行接口，支持脚本、CI、Git Hook 集成
- **Pull Requests**: 支持 GitHub/GitLab/Gitee 的 PR 查看/创建/合并
- **内嵌终端**: 直接执行任意 git 命令
- **主题**: Light/Dark 双主题
- **多平台认证**: OAuth Token 方式登录，凭据本地加密存储

---

## 架构特点

- **DDD 分层架构**: UI → Controllers → Services → Infrastructure → Git CLI
- **异步任务**: `GitTaskRunner` 封装 22 个异步槽函数，基于 `QtConcurrent::run` 防止 UI 阻塞
- **函数式错误处理**: `Result<T>` 统一错误传播，结构化 `Error` 携带上下文
- **模板化模型层**: `BaseListModel<T>` / `BaseTableModel<T,Cols>` / `BaseKeyedTableModel<T,K,Cols>` 消除重复代码
- **依赖注入**: `AppContext` 集中管理所有依赖创建与生命周期

---

## 代码规模

| 类别 | 文件数 | 说明 |
|---|---|---|
| 领域层 | 30 | Repository, Commit, Branch, Diff, Stash 等纯数据结构 |
| 服务层 | 34 | GitService 核心 + 15 个领域 Service + GitTaskRunner |
| 控制器层 | 34 | 17 个控制器，MainController 统筹调度 |
| 模型层 | 24 | Qt Model/View 数据模型 |
| UI 层 | 46 | 页面组件、对话框、复用组件 |
| 测试 | 34 | 23 个测试套件 |
| 其他 | 61 | CLI、基础设施、资源、主题、文档 |
| **总计** | **~263** | 估计 ~32,000 行代码 |

---

## 目录结构

```
RepoMind/
├── CMakeLists.txt
├── src/
│   ├── main.cpp                 # 程序入口（GUI / CLI / 测试模式）
│   ├── app/                     # Application 启动器 + AppContext 依赖注入
│   ├── cli/                     # CLI 模式入口
│   ├── controllers/             # MVC 控制器层
│   ├── domain/                  # 领域实体与枚举
│   ├── infrastructure/          # Git 执行器、HTTP、日志、Result/Error
│   ├── models/                  # Qt Model 层
│   ├── services/                # 业务服务层
│   │   └── providers/           # GitHub/GitLab/Gitee Provider
│   ├── ui/                      # Qt Widgets 界面
│   ├── resources/               # 图标、主题 QSS、资源文件
│   ├── test/                    # 单元测试
│   ├── theme/                   # 主题管理
│   └── help/                    # 文档与设计稿
```

---

## 运行方式

```bash
# 正常启动 GUI
RepoMind

# CLI 模式 - 生成提交信息
RepoMind commit-message [--file <path>]

# CLI 模式 - 代码审查
RepoMind review [--file <path> --type staged|working]

# 运行测试
RepoMind --run-all-tests
RepoMind --run-<testname>test
```
