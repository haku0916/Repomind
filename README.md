# SakiGit

An AI-assisted graphical Git client built with Qt6 C++.

---

## Overview

SakiGit provides a full-featured graphical interface for Git operations, integrating large language models to automatically generate Conventional Commits-compliant commit messages and perform intelligent pre-commit code review.

**Key capabilities:**
- Complete Git GUI — repository management, file status, diff visualization, commit history, branch management, remote operations, stash, and conflict resolution
- AI Commit Message — analyzes staged diffs and generates structured commit messages (type/scope/subject/body)
- AI Code Review — scans diffs for bugs, security issues, performance problems, and style violations before committing
- CLI mode — command-line interface for AI features, suitable for scripts, CI pipelines, and Git hooks
- Multi-platform PR support — GitHub, GitLab, and Gitee integration

---

## Architecture

SakiGit follows a six-layer DDD (Domain-Driven Design) architecture:

```
UI Layer (src/ui/)
  ├─ MainWindow, pages (Changes/History/Branches/Stash/Conflicts/PRs)
  └─ Dialogs, editors, reusable components

Controller Layer (src/controllers/)
  ├─ MainController (orchestration hub)
  └─ 11 sub-controllers (Repository, Changes, History, Branch, Stash,
      Remote, Sync, Conflict, Merge, Rebase, AI)

Service Layer (src/services/)
  ├─ GitService (80+ unified Git operations)
  ├─ GitTaskRunner (22 async slot functions via QtConcurrent::run)
  └─ 15 domain services + AI services + authentication

Infrastructure Layer (src/infrastructure/)
  ├─ GitCommandExecutor (QProcess-based git CLI wrapper)
  ├─ Result<T>/Error (functional error handling)
  ├─ Logger, HttpClient, AIClient
  └─ ICodeHostingProvider (multi-platform strategy)

Domain Layer (src/domain/)
  └─ 15 pure data entities: Repository, Commit, Branch, FileChange,
     Diff, Stash, Remote, Tag, ConflictFile, etc.

Model Layer (src/models/)
  └─ Qt Model/View models binding domain objects to UI views
```

Data flow is strictly unidirectional: UI signals → Controllers → Services → GitCommandExecutor → git CLI . Domain objects flow back up through the Model layer.

---

## Prerequisites

- **Qt 6.5+** with modules: Core, Widgets, Concurrent, Network, Svg
- **CMake 3.19+**
- **C++17** compiler (MSVC 2022, GCC 11+, or Clang 14+)
- **Git** installed and available on PATH

---

## Build

```bash
# Configure
cmake -B build -G "Ninja" -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x.x/gcc_64

# Build
cmake --build build -j$(nproc)

# The executable is build/SakiGit (or SakiGit.exe on Windows)
```

---

## Usage

### GUI Mode (default)

```bash
./SakiGit
```

The main window includes:
- **Repository sidebar** — open, clone, manage recent repositories
- **Changes page** — staged/unstaged file list, diff viewer, commit panel
- **History page** — commit list, commit graph visualization (DAG), commit details
- **Branches page** — local/remote branch list, create/checkout/delete/merge/rebase
- **Stash page** — stash list, save/apply/drop/show diff
- **Conflicts page** — conflict file list, three-way merge viewer, ours/theirs resolution
- **Pull Requests page** — PR list, create/merge across GitHub/GitLab/Gitee
- **Terminal widget** — embedded command-line for arbitrary git commands

### CLI Mode

```bash
# Generate AI commit message
./SakiGit commit-message --repo <path>

# AI code review
./SakiGit review --repo <path> --staged
./SakiGit review --repo <path>           # working tree
./SakiGit review --repo <path> --strict  # fail on critical/high issues
```

### Run Tests

```bash
# All tests
./SakiGit --run-all-tests

# Specific test suite
./SakiGit --run-gitcommandexecutortest
./SakiGit --run-branchservicetest

# Parallel test execution
./test_all_parallel.sh   # Linux/macOS
test_all_parallel.bat     # Windows
```

---

## AI Configuration

Configure in **Preferences** (File → Preferences):

| Setting | Description |
|---------|-------------|
| Provider | openai / anthropic / deepseek / moonshot / zhipu / qwen / ollama |
| API Key | Your API key |
| Model | gpt-4o / claude-sonnet-4-5 / deepseek-chat / ... |

---

## Features

### Git Operations
- Repository open/init/clone with recent list persistence
- File status (staged/unstaged/untracked/conflict) with porcelain parsing
- Structured diff visualization (additions/deletions/context highlighting)
- Commit with message input and AI generation
- Commit history with tree graph (DAG visualization)
- Branch CRUD with ahead/behind tracking
- Remote management (fetch/pull/push, multi-remote)
- Stash save/apply/drop/show diff
- Conflict detection and three-way merge resolution
- Merge and rebase with async execution

### AI Features
- **Commit Message Generation**: Analyzes `git diff --cached`, generates Conventional Commits format (type/scope/subject/body), supports 4-layer JSON response fallback parsing
- **Code Review**: Scans staged or working tree diffs, identifies bugs/security/performance/style issues with 5 severity levels (critical/high/medium/low/info), supports cancellation

### Multi-Platform Integration
- GitHub/GitLab/Gitee OAuth token authentication
- Pull request list, create, and merge operations
- Credential persistence via QSettings

### Technical Highlights
- 22 async Git operations via GitTaskRunner (QtConcurrent::run + QPointer safety)
- Functional error handling with Result<T>/Error types
- Template-based generic model bases (BaseListModel/BaseTableModel/BaseKeyedTableModel)
- Custom QPainter-based commit graph renderer with branch coloring and interactive navigation
- Parallel test framework with 23 test suites across 3 independent flows

---

## Project Structure

```
SakiGit/
├── CMakeLists.txt
├── src/
│   ├── main.cpp                 # Entry point (GUI / CLI / test mode)
│   ├── app/                     # Application launcher + DI container
│   ├── cli/                     # CLI mode (commit-message, review)
│   ├── controllers/             # 12 MVC controllers
│   ├── domain/                  # 15 domain entities + enums + utilities
│   ├── infrastructure/          # Git executor, HTTP, AIClient, Logger, Result/Error
│   ├── models/                  # 10 Qt Model/View models
│   ├── services/                # 16 business services
│   │   └── providers/           # GitHub/GitLab/Gitee providers
│   ├── ui/                      # Qt Widgets pages, dialogs, components
│   ├── test/                    # 23 test suites
│   ├── resources/               # SVG icons, QSS themes, resource files
│   ├── theme/                   # Theme manager
│   └── help/                    # Documentation, design docs, git hook templates
├── test_flow1.bat / .sh         # Parallel test — Flow 1 (8 suites)
├── test_flow2.bat / .sh         # Parallel test — Flow 2 (8 suites)
├── test_flow3.bat / .sh         # Parallel test — Flow 3 (9 suites)
└── test_all_parallel.bat / .sh  # Master parallel test runner
```

---

## Dependencies

- **Qt6** (Core, Widgets, Concurrent, Network, Svg) — UI framework and async operations
- **Git CLI** — all git operations via subprocess (no libgit2 dependency)
- **AI API** — OpenAI-compatible Chat Completions endpoint
- No other third-party C/C++ libraries

---

## License

Educational project developed as part of DevOps training coursework.
