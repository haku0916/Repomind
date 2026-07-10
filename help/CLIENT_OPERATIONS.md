# RepoMind 客户端操作调用路径

本文档记录每个用户操作的完整调用链路：
`UI 信号 → Controller → Service → GitService → GitCommandExecutor → git CLI`
以及 `Model → UI` 的数据刷新路径。

---

## 1. 应用启动

```
main(argc, argv)
  → detectRunMode(argv)                              // 解析 --run-xxx 参数
  → RunMode::Normal:
    → QApplication qtApp(argc, argv)
    → Application application(qtApp)
      → Application::run()
        → Application::showMainWindow()
          → Application::initialize()
            → configureApplicationMetadata()         // 设置 org/app 名/版本
            → initializeLogger()                      // Logger 单例，控制台+文件
            → initializeServices()                    // SettingsService + GitService + GitTaskRunner
            → initializeMainWindow()                  // 创建 MainWindow + restoreGeometry
            → connectApplicationSignals()             // aboutToQuit → saveMainWindowState
          → m_mainWindow->show()
        → m_qtApplication.exec()                     // 进入事件循环
```

---

## 2. 打开仓库

```
[用户点击 Open / 菜单 File→Open]
MainWindow::openRepositoryRequested()
  → MainController::openRepository(path)
    → RepositoryController::openRepository(path)
      → RepositoryService::openRepository(path)
        → GitService::openRepository(path)
          → Repository::normalizePath(path)
          → m_executor.isRepository(path)            // git rev-parse --is-inside-work-tree
          → m_executor.repositoryRoot(path)          // git rev-parse --show-toplevel
          → m_executor.currentBranch(path)           // git branch --show-current (best-effort)
          → readDefaultBranch(path)                  // git symbolic-ref refs/remotes/origin/HEAD
          → m_executor.remoteUrl(path, "origin")     // git remote get-url origin (best-effort)
          → 构造 Repository 对象
        → SettingsService::addRecentRepository(repo)  // 记入最近列表
        → RepositoryListModel::upsertRepository(repo)
          → beginResetModel/endResetModel → UI 自动刷新
        → emit repositoryOpened(repo)
    → MainController::switchToRepository(path)
      → ChangesController::refreshChanges(path)       // 见"查看文件变更"
      → HistoryController::loadHistory(path)          // 见"查看提交历史"
      → BranchController::loadBranches(path)          // 见"查看分支列表"
      → emit repositorySwitched(path)
```

## 3. 克隆仓库

```
[用户点击 Clone / 菜单 File→Clone]
MainWindow::cloneRepositoryRequested()
  → 弹出 CloneDialog
    → 用户填写 URL + 目标路径 → 点击 OK
    → CloneDialog::cloneRequested(url, targetPath)
      → MainController → RepositoryController::cloneRepository(url, targetPath)
        → RepositoryService::cloneRepository(url, targetPath)
          → GitService::clone(url, targetPath)
            → m_executor.run(["clone", url, targetPath])  // git clone <url> <path>
          → GitService::openRepository(targetPath)         // 打开新克隆的仓库
        → RepositoryListModel::addRepository(repo)
        → emit repositoryCloned(repo)
    → MainController::switchToRepository(targetPath)
```

## 4. 查看文件变更

```
[用户点击 Refresh / 仓库切换 / 暂存/提交后自动刷新]
MainWindow::refreshRequested()
  → MainController::refreshAll()
    → ChangesController::refreshChanges(repoPath)
      → GitService::status(repoPath)
        → m_executor.statusPorcelain(repoPath)        // git status --porcelain
        → parseStatusOutput(raw)                      // 逐行解析 2 字符 porcelain 码
          → GitTypes::fileStatusFromPorcelain(code)   // → FileStatus
          → GitTypes::stageStateFromPorcelain(code)   // → StageState
          → 检测 " -> " 分隔符识别重命名
        → 返回 QList<FileChange>
      → QList → std::vector<FileChange> 转换
      → FileChangeModel::setFileChanges(changes)
        → beginResetModel/endResetModel               // Qt 自动刷新 ChangesPage 列表
      → emit changesRefreshed(true, "")
```

## 5. 点击文件查看 Diff

```
[用户在 ChangesPage 点击文件列表项]
ChangesPage::fileActivated(index)
  → MainWindow::fileChangeActivated(index)
    → ChangesController::loadDiff(repoPath, filePath)
      → GitService::diff(repoPath, filePath)
        → m_executor.diff(repoPath, filePath)          // git diff [-- <file>]
        → Diff::fromUnifiedDiff(rawText)               // 解析 unified diff 文本
          → 逐行解析：diff --git / --- / +++ / @@ / +/-/ 行
          → 构造 DiffLine → DiffHunk → FileDiff → Diff
      → DiffLineModel::setDiff(diff)
        → 遍历 Diff.files → FileDiff.hunks → DiffHunk.lines
        → 展开为 std::vector<DiffLine>
        → beginResetModel/endResetModel               // Qt 自动刷新 DiffViewer
      → emit diffLoaded(true, filePath, "")
```

## 6. 暂存文件

```
[用户右键 Stage / 点击暂存按钮]
ChangesPage::stageRequested(index)
  → ChangesController::stageFile(repoPath, filePath)
    → GitService::stageFile(repoPath, filePath)
      → m_executor.stageFile(repoPath, filePath)       // git add -- <file>
    → 成功 → ChangesController::refreshChanges(repoPath) // 自动刷新状态
    → emit fileStaged(true, filePath, "")
```

## 7. 暂存全部文件

```
[用户点击 Stage All]
ChangesPage::stageAllRequested()
  → ChangesController::stageAllFiles(repoPath)
    → GitService::status(repoPath)                     // 先获取所有未暂存文件
    → 遍历每个未暂存且无冲突的文件：
        GitService::stageFile(repoPath, filePath)      // git add -- <file>
    → 任一失败则提前返回
    → 成功后 refreshChanges(repoPath)
```

## 8. 取消暂存文件

```
[用户右键 Unstage]
ChangesPage::unstageRequested(index)
  → ChangesController::unstageFile(repoPath, filePath)
    → GitService::unstageFile(repoPath, filePath)
      → m_executor.unstageFile(repoPath, filePath)     // git restore --staged -- <file>
    → 成功 → refreshChanges(repoPath)
    → emit fileUnstaged(true, filePath, "")
```

## 9. 取消暂存全部文件

```
[用户点击 Unstage All]
ChangesPage::unstageAllRequested()
  → ChangesController::unstageAllFiles(repoPath)
    → GitService::status(repoPath)                     // 获取所有已暂存文件
    → 遍历每个已暂存文件：
        GitService::unstageFile(repoPath, filePath)    // git restore --staged -- <file>
    → 成功后 refreshChanges(repoPath)
```

## 10. 提交

```
[用户在 CommitPanel 输入消息 → 点击 Commit]
CommitPanel::commitRequested(message)
  → MainWindow::commitRequested(message)
    → ChangesController::commit(repoPath, message)
      → GitService::commit(repoPath, message)
        → m_executor.commit(repoPath, message)          // git commit -m <message>
      → 成功 → refreshChanges(repoPath)                 // 自动刷新文件列表
      → CommitPanel::clear()                            // 清空提交消息
      → emit commitFinished(true, "")
```

## 11. 查看提交历史

```
[用户切换到 History 标签 / 仓库切换]
MainWindow → pageChanged(History)
  → HistoryController::loadHistory(repoPath, maxCount=100)
    → GitService::commitHistory(repoPath, maxCount)
      → m_executor.log(repoPath, maxCount)              // git log --date=iso-strict
                                                        // 自定义格式：0x1F 字段分隔，0x1E 记录分隔
      → parseLogOutput(raw)                             // 解析分隔符格式
        → 字段：hash | parents | authorName/Email/Date
                | committerName/Email/Date | summary | body
        → 剩余行 → commit.addChangedFile()
      → 返回 QList<Commit>
    → QList → std::vector<Commit> 转换
    → CommitHistoryModel::setCommits(commits)
      → beginResetModel/endResetModel
    → emit historyLoaded(true, "")
```

## 12. 点击提交查看详情

```
[用户在 HistoryPage 点击提交列表项]
HistoryPage::commitSelected(index)
  → MainWindow::commitActivated(index)
    → HistoryController::getCommitDetail(repoPath, hash)
      → 先查 CommitHistoryModel::commitForHash(hash)     // 从缓存获取完整 Commit
      → 若缓存命中 → 返回 Commit
      → 若缓存未命中 → GitService::rawDiff(repoPath, hash) // 从 git show 推算
      → HistoryPage::setCommitDetail(detailText)
```

## 13. 点击提交查看 Diff

```
[用户选择提交后自动触发 / 双击提交]
HistoryController::loadCommitDiff(repoPath, hash)
  → GitService::rawDiff(repoPath, hash)                 // git show <hash>
  → Diff::fromUnifiedDiff(rawText)                      // 解析 unified diff
  → DiffLineModel::setDiff(diff)                        // 共享 DiffLineModel
    → 覆盖 ChangesPage 的 DiffViewer 内容（模型被共享）
  → emit commitDiffLoaded(true, hash, "")
```

## 14. 搜索/过滤提交

```
[用户在 HistoryPage 输入搜索关键字]
HistoryController::searchByMessage(keyword)
  → CommitHistoryModel::commits()                       // 获取所有提交
  → 遍历过滤：commit.message().contains(keyword, Qt::CaseInsensitive)
  → 返回 QList<Commit>

HistoryController::filterByAuthor(author)
  → CommitHistoryModel::commits()
  → 遍历过滤：commit.authorName().contains(author, Qt::CaseInsensitive)
  → 返回 QList<Commit>
```

## 15. 查看分支列表

```
[用户切换到 Branches 标签 / 仓库切换 / 分支操作后自动刷新]
BranchController::loadBranches(repoPath)
  → BranchService::listBranches(repoPath)
    → GitService::branches(repoPath)
      → m_executor.currentBranch(path)                  // git branch --show-current
      → m_executor.run(["for-each-ref", "--sort=-committerdate",
                        "refs/heads", "refs/remotes"])    // 格式：tab 分隔
      → parseBranchOutput(raw, currentName, executor)
        → 逐行解析 tab 分隔字段
        → 字段：refname | shortname | hash | subject | date | upstream
        → fillAheadBehind(executor, repoPath, branch)   // git rev-list --left-right --count
        → 设置 type (Local/Remote) + current 标记
      → 返回 QList<Branch>
    → QList → std::vector<Branch> 转换
    → BranchListModel::setBranches(branches)
      → beginResetModel/endResetModel
    → emit branchesLoaded(true, "")
```

## 16. 创建分支

```
[用户输入分支名 → 点击 Create Branch]
BranchesPage::createBranchRequested(name)
  → MainWindow::createBranchRequested(name)
    → BranchController::createBranch(repoPath, name)
      → BranchService::createBranch(repoPath, name)
        → GitService::createBranch(repoPath, name)
          → m_executor.run(["branch", name], repoPath)   // git branch <name>
      → 成功 → loadBranches(repoPath)                    // 自动刷新分支列表
      → emit operationFinished("createBranch", true, "")
```

## 17. 切换分支

```
[用户右键 Checkout / 双击分支]
BranchesPage::checkoutRequested(name)
  → MainWindow::checkoutRequested(name)
    → BranchController::checkoutBranch(repoPath, name)
      → BranchService::checkoutBranch(repoPath, name)
        → GitService::checkoutBranch(repoPath, name)
          → m_executor.run(["checkout", name], repoPath)  // git checkout <name>
      → 成功 → loadBranches(repoPath)                     // 自动刷新
      → MainController::refreshAll()                      // 刷新变更+历史+分支
      → emit operationFinished("checkoutBranch", true, "")
```

## 18. 删除分支

```
[用户右键 Delete]
BranchesPage::deleteBranchRequested(name)
  → MainWindow::deleteBranchRequested(name)
    → BranchController::deleteBranch(repoPath, name, force)
      → BranchService::deleteBranch(repoPath, name, force)
        → GitService::deleteBranch(repoPath, name, force)
          → args = force ? ["branch", "-D", name] : ["branch", "-d", name]
          → m_executor.run(args, repoPath)
      → 成功 → loadBranches(repoPath)
      → emit operationFinished("deleteBranch", true, "")
```

## 19. 合并分支

```
[用户右键 Merge into current]
BranchesPage::mergeRequested(name)
  → MainWindow::mergeRequested(name)
    → BranchController::mergeBranch(repoPath, name)
      → BranchService::mergeBranch(repoPath, name)
        → GitService::merge(repoPath, name)
          → m_executor.run(["merge", name], repoPath)     // git merge <name>
      → (不自动刷新，需手动 refresh)
      → emit operationFinished("mergeBranch", true, "")
```

## 20. 重命名分支

```
[用户通过 UI 触发的重命名操作]
BranchController::renameBranch(repoPath, oldName, newName)
  → BranchService::renameBranch(repoPath, oldName, newName)
    → GitService::renameBranch(repoPath, oldName, newName)
      → m_executor.run(["branch", "-m", oldName, newName], repoPath)
  → 成功 → loadBranches(repoPath)
```

## 21. Fetch

```
[用户点击 Fetch 按钮 / 菜单 Repository→Fetch]
MainWindow::fetchRequested()
  → SyncController::fetch(repoPath, "origin")
    → SyncService::fetch(repoPath)
      → GitService::fetch(repoPath, "origin")
        → m_executor.run(["fetch", "origin"], repoPath)   // git fetch origin
        → toVoidResult(result)                            // CommandResult → Result<void>
    → emit fetchFinished(true, "")
  → 成功后 MainController::refreshAll()                   // 刷新所有数据
```

## 22. Pull

```
[用户点击 Pull 按钮 / 菜单 Repository→Pull]
MainWindow::pullRequested()
  → SyncController::pull(repoPath)
    → SyncService::pull(repoPath)
      → GitService::pull(repoPath)
        → m_executor.run(["pull"], repoPath)              // git pull
        → toVoidResult(result)
    → emit pullFinished(true, "")
  → 成功后 MainController::refreshAll()
```

## 23. Push

```
[用户点击 Push 按钮 / 菜单 Repository→Push]
MainWindow::pushRequested()
  → SyncController::push(repoPath, remote, branch)
    → SyncService::push(repoPath, remote, branch)
      → GitService::push(repoPath, remote, branch)
        → m_executor.run(["push", remote, branch], repoPath) // git push <remote> <branch>
        → toVoidResult(result)
    → emit pushFinished(true, "")
```

## 24. 查看 Remote 列表

```
SyncController::listRemotes(repoPath)
  → SyncService::listRemotes(repoPath)
    → GitService::listRemotes(repoPath)
      → m_executor.run(["remote"], repoPath)              // git remote
      → 按 \n 分割 stdout，trim 后返回 QStringList
  → 返回 Result<QStringList>
```

## 25. 添加 Remote

```
SyncController::addRemote(repoPath, name, url)
  → SyncService::addRemote(repoPath, name, url)
    → GitService::addRemote(repoPath, name, url)
      → m_executor.run(["remote", "add", name, url], repoPath)
      → toVoidResult(result)
  → emit remoteOperationFinished("addRemote", true, "")
```

## 26. 删除 Remote

```
SyncController::removeRemote(repoPath, name)
  → SyncService::removeRemote(repoPath, name)
    → GitService::removeRemote(repoPath, name)
      → m_executor.run(["remote", "remove", name], repoPath)
      → toVoidResult(result)
  → emit remoteOperationFinished("removeRemote", true, "")
```

## 27. 打开设置

```
[用户点击菜单 File→Preferences]
  → 弹出 PreferencesDialog
  → 外部 Controller 预填当前值：
      dialog.setDefaultRepositoryPath(settings->defaultClonePath())
      dialog.setGitUserName(settings->gitExecutablePath())     // 或用 git config
      dialog.setGitUserEmail(...)
  → 用户编辑 → 点击 OK
  → PreferencesDialog::settingsChanged()
    → Controller::saveSettings()
      → SettingsService::setDefaultClonePath(dialog.defaultRepositoryPath())
      → SettingsService::setGitExecutablePath(...)
      → SettingsService::sync()
```

## 28. 保存设置

```
SettingsService::setDefaultClonePath(path)
  → m_settings.setValue("repositories/defaultClonePath", QDir::cleanPath(path))
  → m_settings.sync()

SettingsService::setGitExecutablePath(path)
  → trimmed.isEmpty() ? "git" : trimmed
  → m_settings.setValue("git/executablePath", path)
  → m_settings.sync()
  → Application::updateGitExecutablePath(path)
    → m_settingsService->setGitExecutablePath(path)
    → m_gitService->setGitExecutablePath(path)
    → m_gitTaskRunner->setGitExecutablePath(path)
```

## 29. 仓库列表管理

```
[添加仓库到最近列表 — 打开仓库时自动触发]
RepositoryController::addRecentRepository(repo)
  → RepositoryService::addRecentRepository(repo)
    → SettingsService::addRecentRepository(repo)
      → 加载现有列表 → 规范化路径去重 → 前置到最前 → 截断到 maxCount → 保存
  → RepositoryListModel::upsertRepository(repo)

[移除仓库]
RepositorySidebar::removeRepositoryRequested(index)
  → MainWindow::removeRepositoryRequested(index)
    → RepositoryController::removeRecentRepository(path)
      → RepositoryService::removeRecentRepository(path)
        → SettingsService::removeRecentRepository(path)
      → RepositoryListModel::removeRepository(path)

[收藏仓库]
RepositorySidebar::favoriteRepositoryRequested(index, favorite)
  → MainWindow::favoriteRepositoryRequested(index, favorite)
    → RepositoryListModel::setFavorite(path, favorite)
      → 查找路径 → 设置 favorite 标记 → emit dataChanged + repositoryUpdated
```

## 30. 关闭仓库

```
[用户关闭仓库标签 / 打开不同仓库]
MainController::closeCurrentRepository()
  → m_currentRepoPath.clear()
  → ChangesController::clear()
    → FileChangeModel::clear() + DiffLineModel::clear()
  → HistoryController::clear()
    → CommitHistoryModel::clear() + DiffLineModel::clear()
  → BranchController::clear()
    → BranchListModel::clear()
  → emit repositoryClosed()
```

## 31. 退出应用

```
[用户关闭窗口 / Cmd+Q]
QApplication::aboutToQuit
  → Application::shutdown()
    → saveMainWindowState()                     // 保存窗口几何到 QSettings
    → 断开 aboutToQuit 连接
    → m_mainWindow.reset()                      // 销毁 MainWindow
    → m_gitTaskRunner.reset()                   // 销毁 GitTaskRunner
    → m_gitService.reset()                      // 销毁 GitService
    → m_settingsService->sync()                 // 刷新 QSettings
    → m_settingsService.reset()
    → Logger::uninstallQtMessageHandler()       // 恢复 Qt 默认日志处理器
    → m_initialized = false
```

---

## 错误传播路径

所有层使用统一的错误处理通道：

```
GitCommandExecutor::run() 失败
  → Result<T>::failure(Error)                    // ProcessFailed / Timeout / GitError
→ GitService 透传失败
→ XxxService 透传失败
→ Controller 检测 isFailure():
    → emit errorOccurred(operation, errorMessage)  // 层面信号
    → emit xxxFinished(false, errorMessage)        // 操作完成信号
    → (写操作失败不刷新 Model)

MainController::onSubControllerError(operation, errorMessage)
  → emit globalError(operation, errorMessage)     // 汇总全局错误
  → MainWindow::setStatusMessage(title + ": " + msg)
  → ToastManager::showError(parent, msg)           // 红色 Toast 通知
```

## 通用异步模式（GitTaskRunner）

```
[异步调用 — 14 个槽函数共用此模式]
GitTaskRunner::xxxSlot(params)                     // 在主线程被调用
  → startTask(taskName)                            // m_activeTaskCount++, emit busyChanged
  → const GitService service = m_service           // 值拷贝（线程安全）
  → QPointer<GitTaskRunner> self(this)             // 防止销毁后回调
  → QtConcurrent::run([=]() {
      auto result = service.xxxMethod(params);     // 在工作线程同步执行
      if (!self) return;
      QMetaObject::invokeMethod(self, [=]() {      // QueuedConnection 回到主线程
          if (!self) return;
          emit xxxFinished(result.isSuccess(), ...);
          finishTask(taskName);                    // m_activeTaskCount--, emit busyChanged
      });
    })
```
