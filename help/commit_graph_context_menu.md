# 提交树形图右键菜单 —— 技术可行性分析

## 一、功能需求

在 History 页面的树形图（CommitGraphView）中，右键点击某个提交节点时弹出上下文菜单，支持：

1. 回退至该提交（git reset --hard / --soft）
2. 在该提交处新建分支（git branch）
3. 将该提交所在分支合并到当前分支
4. 将该提交所在分支变基到当前分支
5. 复制该提交的完整 hash
6. 查看该提交的详细 diff（已有功能，改为右键也能触发）
7. 对该提交执行 cherry-pick

---

## 二、现有基础设施（可直接复用）

### 2.1 已有的信号
- `CommitGraphView::commitNodeClicked(hash)` — 左键点击节点时发出，目前连接到下方列表的跳转
- `MainWindow` 有 `commitRequested`, `checkoutRequested`, `mergeRequested`, `rebaseRequested` 等信号

### 2.2 已有的 Controller
| Controller | 可复用方法 |
|---|---|
| BranchController | `createBranch(repo, name)` `checkoutBranch(repo, name)` `mergeBranch(repo, name)` |
| HistoryController | `loadCommitDiff(repo, hash)` `getCommitDetail(repo, hash)` |
| 相关的 Merge/Rebase Controller | 已有的 merge/rebase 逻辑 |
| MainController | `currentRepositoryPath()` 获取当前仓库路径 |

### 2.3 已有的 GitService 方法
- `createBranch(repo, name)`
- `checkoutBranch(repo, name)`
- `reset(repo, hash, mode)` — 需确认是否存在，或新增
- `cherryPick(repo, hash)` — 需确认是否存在，或新增

### 2.4 参考实现
BranchesPage 已有完整的右键菜单实现模式：
```cpp
// ui/branchespage.cpp
void BranchesPage::handleContextMenu(const QPoint& pos) {
    QMenu menu(this);
    QAction* checkoutAction = menu.addAction(tr("Checkout"));
    QAction* mergeAction = menu.addAction(tr("Merge into current"));
    QAction* rebaseAction = menu.addAction(tr("Rebase current onto..."));
    QAction* deleteAction = menu.addAction(tr("Delete"));
    // ... emit signals
}
```

---

## 三、实现方案

### 3.1 修改 CommitGraphView（新增右键支持）

```cpp
// CommitGraphView.h — 新增信号和槽
signals:
    void commitNodeRightClicked(const QString& hash, QPoint globalPos);

// CommitGraphView.cpp — 修改 mousePressEvent
void CommitGraphView::mousePressEvent(QMouseEvent* e) {
    // ... 现有逻辑保留 ...
    if (e->button() == Qt::RightButton) {
        int row = rowAt(e->pos());
        const CommitGraphNode* nd = m_model->nodeAt(row);
        if (nd) emit commitNodeRightClicked(nd->hash, e->globalPos());
    }
}
```

### 3.2 修改 HistoryPage（接入右键菜单）

在 `historypage.cpp` 的 `setupUi()` 中新增连接：

```cpp
connect(m_graphView, &CommitGraphView::commitNodeRightClicked,
        this, &HistoryPage::handleGraphContextMenu);
```

新增槽函数：

```cpp
void HistoryPage::handleGraphContextMenu(const QString& hash, QPoint globalPos) {
    const CommitGraphNode* nd = m_graphView->model()->nodeAt(hash); // 需新增: nodeForHash
    if (!nd) return;

    QMenu menu(this);
    
    QAction* copyAction = menu.addAction(tr("Copy Hash"));
    menu.addSeparator();
    
    QAction* checkoutAction = menu.addAction(tr("Checkout this commit"));
    QAction* branchAction  = menu.addAction(tr("Create branch here..."));
    menu.addSeparator();
    
    QAction* mergeAction = nullptr;
    QAction* rebaseAction = nullptr;
    if (!nd->branchLabels.isEmpty()) {
        QString brName = nd->branchLabels.first();
        mergeAction  = menu.addAction(tr("Merge '%1' into current").arg(brName));
        rebaseAction = menu.addAction(tr("Rebase current onto '%1'").arg(brName));
    }
    menu.addSeparator();
    
    QAction* resetSoftAction = menu.addAction(tr("Reset --soft to here"));
    QAction* resetHardAction = menu.addAction(tr("Reset --hard to here"));
    QAction* cherryPickAction = menu.addAction(tr("Cherry-pick this commit"));
    
    QAction* chosen = menu.exec(globalPos);
    
    if (chosen == copyAction)       emit copyHashRequested(hash);
    else if (chosen == checkoutAction) emit checkoutCommitRequested(hash);
    else if (chosen == branchAction)  emit createBranchAtCommitRequested(hash);
    else if (chosen == mergeAction)   emit mergeBranchRequested(nd->branchLabels.first());
    else if (chosen == rebaseAction)  emit rebaseOntoBranchRequested(nd->branchLabels.first());
    else if (chosen == resetSoftAction) emit resetToCommitRequested(hash, "soft");
    else if (chosen == resetHardAction) emit resetToCommitRequested(hash, "hard");
    else if (chosen == cherryPickAction) emit cherryPickRequested(hash);
}
```

### 3.3 信号传递链

```
CommitGraphView::commitNodeRightClicked(hash, pos)
  → HistoryPage::handleGraphContextMenu(hash, pos)
    → HistoryPage 信号（如 checkoutCommitRequested, resetToCommitRequested 等）
      → MainWindow 转发信号
        → MainController / BranchController / HistoryController
          → Service 调用
```

### 3.4 需要新增的 GitService 方法

| 方法 | Git 命令 | 难度 |
|---|---|---|
| `reset(repo, hash, mode)` | `git reset --{mode} {hash}` | 简单，已有 `m_executor.run()` 模板 |
| `cherryPick(repo, hash)` | `git cherry-pick {hash}` | 简单 |
| `checkoutCommit(repo, hash)` | `git checkout {hash}` (detached HEAD) | 简单 |

---

## 四、涉及文件

| 文件 | 变更类型 | 说明 |
|---|---|---|
| `ui/CommitGraphView.h/cpp` | 修改 | 新增 `commitNodeRightClicked` 信号 + 右键事件 |
| `ui/historypage.h/cpp` | 修改 | 新增 `handleGraphContextMenu` 槽 + 6 个新信号 |
| `ui/mainwindow.h/cpp` | 修改 | 转发 HistoryPage 的新信号 |
| `controllers/historycontroller.h/cpp` | 修改 | 新增 reset/cherryPick/checkoutCommit 方法 |
| `services/gitservice.h/cpp` | 修改 | 新增 `reset()` `cherryPick()` `checkoutCommit()` 方法 |
| `controllers/maincontroller.cpp` | 修改 | 接入新的操作信号 |

---

## 五、风险与注意事项

1. **reset --hard 危险操作**：需要在菜单中增加确认对话框
2. **detached HEAD**：`git checkout <commit>` 会导致 detached HEAD 状态，需要在 UI 上提示
3. **merge/rebase 可能冲突**：已有 MergeController/RebaseController 处理冲突逻辑，可直接复用
4. **cherry-pick 可能冲突**：与 merge 同理，可复用冲突处理

---

## 六、分阶段建议

**Phase 1（基础，约 4h）：**
- 右键菜单弹出 + Copy Hash
- Checkout commit + Create branch
- 对应的 GitService 方法

**Phase 2（进阶，约 3h）：**
- Merge/Rebase 右键操作
- Reset --soft/--hard + 确认对话框
- 信号连接到现有 Controller

**Phase 3（增强，约 2h）：**
- Cherry-pick
- 冲突处理对接
- detached HEAD 状态提示

---

## 七、可行性结论

全部可实施。现有的 BranchesPage 右键菜单模式可直接套用，GitService 缺少的方法只需 3-4 行模板代码。最大风险是 reset --hard 的用户误操作，用确认对话框即可规避。
