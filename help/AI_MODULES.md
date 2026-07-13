# RepoMind AI 模块技术文档

## 一、整体架构

两个 AI 模块共享同一套基础设施，仅在 Service 层的 prompt 构建和响应解析上有差异。

```
┌──────────────────────────────────────────────────────────────┐
│ UI 层                                                        │
│  AICommitPanel (生成按钮)     ReviewPanel (Review/Cancel)     │
│  CommitMessageSuggestionModel  ReviewFindingModel (列表+详情) │
└──────────────┬────────────────────┬──────────────────────────┘
               │ generateClicked    │ reviewStaged/WorkingTree
┌──────────────▼────────────────────▼──────────────────────────┐
│ Controllers                                                  │
│  AICommitController            CodeReviewController          │
│  - generate()                   - reviewStaged()              │
│  - applySuggestion()            - reviewWorkingTree()         │
│  - 50ms 延迟后同步调用           - reviewCommit()              │
│                                - cancelReview()              │
└──────────────┬────────────────────┬──────────────────────────┘
               │                    │
┌──────────────▼────────────────────▼──────────────────────────┐
│ Services                                                     │
│  CommitMessageService           CodeReviewService            │
│  - generateFromStagedDiff()     - reviewStagedDiff()          │
│  - generateFromDiff()           - reviewWorkingTreeDiff()     │
│  - buildSystemPrompt()          - reviewCommit()             │
│  - buildUserPrompt()            - reviewDiff()               │
│  - parseAIResponse()            - buildSystemPrompt()        │
│                                 - buildUserPrompt()          │
│                                 - parseAIResponse()           │
│                                 - cancel() / isReviewing()    │
└──────────────┬────────────────────┬──────────────────────────┘
               │ complete(system, user)
┌──────────────▼───────────────────────────────────────────────┐
│ AIService (共享)                                              │
│  complete(systemPrompt, userPrompt)                           │
│  - reloadConfig() 每次调用前重新加载 AI 配置                   │
│  - isConfigured() 检查 provider/apiKey/model 是否均已设置      │
│  - 支持多 provider 自动匹配 API base URL                       │
└──────────────┬───────────────────────────────────────────────┘
               │ chatComplete(system, user)
┌──────────────▼───────────────────────────────────────────────┐
│ AIClient (共享)                                               │
│  - buildRequestUrl()   baseUrl + "/chat/completions"          │
│  - buildRequestBody()  OpenAI 兼容 Chat Completions 格式       │
│  - QNetworkAccessManager::post() → QEventLoop 同步等待         │
│  - 超时: 120 秒                                               │
│  - content 为空时回退读取 reasoning_content                    │
│  - temperature: 0.3                                           │
└──────────────────────────────────────────────────────────────┘
```

---

## 二、AI Commit Message

### 2.1 文件清单（5 个）

| 层次 | 文件 | 职责 |
|------|------|------|
| Domain | `CommitMessageSuggestion.h/.cpp` | AI 响应的 JSON 解析（type/scope/subject/body），支持 markdown 代码块包裹的回退解析，纯文本回退 |
| Service | `CommitMessageService.h/.cpp` | 获取 `git diff --cached` → 截断(8KB) → 构建 prompt → 调用 AIService → 解析响应 |
| Controller | `AICommitController.h/.cpp` | BaseController 子类，50ms 延迟执行 + 信号驱动(generationStarted/Succeeded/Failed/Finished) |
| Model | `CommitMessageSuggestionModel.h/.cpp` | 单条建议的简单展示模型 |
| UI | `AICommitPanel` | CommitPanel 内嵌面板（Generate 按钮 + 建议选择） |

### 2.2 调用链路

```
用户点击 Generate
  → AICommitPanel 发出 generateRequested
    → AICommitController::generate(repoPath)
      → emit generationStarted()              // UI 显示 loading
      → QTimer::singleShot(50ms)              // 让 UI 有时间刷新
        → CommitMessageService::generateFromStagedDiff(repoPath)
          → GitService::stagedDiffRaw()       // git diff --cached
          → generateFromDiff(diffText)
            → truncate to 8KB
            → AIService::complete(systemPrompt, userPrompt)
              → reloadConfig()                // 每次刷新 AI 配置
              → AIClient::chatComplete()
                → POST /chat/completions
                  { model, messages: [system, user], temperature: 0.3 }
                → 解析 choices[0].message.content (或 reasoning_content)
            → CommitMessageSuggestion::fromJson(response)
              → 尝试直解析 JSON
              → 失败 → 去 markdown 代码块包裹 (```json ... ```)
              → 失败 → 找第一个 { 到最后一个 }
              → 失败 → fromPlainText 回退（type(scope): subject 格式）
        → m_model->addSuggestion(suggestion)
        → emit generationSucceeded(suggestion)

用户点击 Use This
  → AICommitController::applySuggestion()
    → 返回 suggestion.fullMessage()
    → CommitPanel 填入消息框
```

### 2.3 System Prompt

```
You are an expert Git commit message generator.
Analyze the git diff and generate a commit message
following the Conventional Commits specification.

Rules: type(scope): subject + body, max 72 char subject,
imperative mood, respond ONLY with valid JSON:
{"type": "...", "scope": "...", "subject": "...", "body": "..."}
```

### 2.4 关键参数

| 参数 | 值 | 说明 |
|------|-----|------|
| Diff 截断 | 8,000 字符 | 超出后追加 "... (diff truncated)" |
| temperature | 0.3 | 低温度确保一致输出 |
| max_tokens | 无（已移除） | 使用 API 默认值 |
| 超时 | 120 秒 | AIClient 级别 |
| 执行模式 | 同步（50ms 延迟） | 通过 QTimer::singleShot 让 UI 先刷新 |

### 2.5 响应解析的容错层次

1. 直接 JSON 解析 → 成功则提取 type/scope/subject/body
2. 失败 → 去掉 ````json ... ```` 包裹 → 重试 JSON 解析
3. 失败 → 找第一个 `{` 到最后一个 `}` → 重试 JSON 解析
4. 失败 → `fromPlainText()` 回退：从第一行推断 `type(scope): subject` 格式
5. 所有解析结果通过 `buildFullMessage()` 组装成 `feat(auth): add login validation\n\n...` 格式

---

## 三、AI Code Review

### 3.1 文件清单（5 个）

| 层次 | 文件 | 职责 |
|------|------|------|
| Domain | `ReviewFinding.h/.cpp` | 单条发现的数据类（file/line/severity/category/title/message/suggestion/codeSnippet），支持 fromJsonObject/fromJsonArray，按严重度排序 |
| Service | `CodeReviewService.h/.cpp` | 三种 diff 源（staged/workingTree/commit）→ 截断(15KB) → 构建 prompt → 调用 AIService → 解析响应，支持 cancel |
| Controller | `CodeReviewController.h/.cpp` | BaseController 子类，三种审查入口 + cancelReview() |
| Model | `ReviewFindingModel.h/.cpp` | 发现列表展示 + 按严重度统计（critical/high/medium/low/info 计数） |
| UI | `ReviewPanel.h/.cpp` | 左右分栏（发现列表 + 详情 HTML）+ Review Staged / Review Changes / Cancel 按钮 + 底部统计栏 |

### 3.2 调用链路

```
用户点击 Review Staged / Review Changes
  → ReviewPanel 发出 reviewStagedRequested / reviewWorkingTreeRequested
    → CodeReviewController::reviewStaged(repoPath)
      → emit reviewStarted()
      → QTimer::singleShot(50ms)
        → CodeReviewService::reviewStagedDiff(repoPath)
          → GitService::stagedDiffRaw()           // git diff --cached
          或 GitService::rawDiff()                // git diff
          → reviewDiff(diffText)
            → truncate to 15KB
            → AIService::complete(systemPrompt, userPrompt)
              → (同 Commit Message 的 AIClient 调用)
            → ReviewFinding::fromJsonArray(response)
              → 尝试直解析 JSON 数组
              → 失败 → 去 markdown 代码块包裹
              → 失败 → 找第一个 [ 到最后一个 ]
              → 检查 {"findings": [...]} 包装格式（某些模型的输出）
              → 单个 finding 对象回退
              → 按 severity 降序排序 (critical > high > medium > low > info)
        → m_model->setFindings(findings)
        → emit reviewCompleted(findings)

用户点击某个 finding
  → ReviewPanel::handleFindingClicked()
    → 读取 filePath/line/severity/category/message/suggestion
    → 构建 HTML 详情（颜色编码的严重度标签 + 描述 + 建议）
    → emit findingActivated(filePath, lineNumber)
```

### 3.3 System Prompt

```
You are an expert code reviewer. Analyze the git diff and
identify issues in the changed code. Focus on:

1. Potential bugs (null pointers, logic errors, race conditions, ...)
2. Security vulnerabilities (injection risks, insecure data handling, ...)
3. Performance issues (unnecessary copies, inefficient algorithms, ...)
4. Style and best practice violations
5. Maintainability concerns

Severity: critical / high / medium / low / info
Categories: bug / security / performance / style / maintainability / best-practice / typo

Respond ONLY with a valid JSON array:
[{"file":"path","line":N,"severity":"...","category":"...","title":"...","message":"...","suggestion":"..."}]
If no issues, return [].
```

### 3.4 关键参数

| 参数 | 值 | 说明 |
|------|-----|------|
| Diff 截断 | 15,000 字符 | 比 Commit Message 更大（审查需要更多上下文） |
| temperature | 0.3 | 共享 AIClient 设置 |
| 超时 | 120 秒 | 审查通常比生成 commit message 更耗时 |
| 执行模式 | 同步（50ms 延迟） | 与 Commit Message 相同 |
| Cancel 支持 | ✅ | `CodeReviewService::cancel()` 设置 `m_cancelled` 标志 |

### 3.5 响应解析的容错层次

1. 直接 JSON 数组解析 → 成功则逐条 fromJsonObject
2. 失败 → 去掉 ````json ... ```` 包裹 → 重试
3. 失败 → 找第一个 `[` 到最后一个 `]` → 重试
4. 检查 `{"findings": [...]}` 包装（某些模型喜欢包一层对象）
5. 检查单个 finding 对象回退
6. 最终按 `severityWeight` 降序排序

### 3.6 严重度权重

| Severity | Weight | 详情颜色 |
|----------|--------|---------|
| critical | 5 | #d32f2f (深红) |
| high | 4 | #e64a19 (橙红) |
| medium | 3 | #f57c00 (橙色) |
| low | 2 | #388e3c (绿色) |
| info | 1 | #1976d2 (蓝色) |

---

## 四、共享基础设施维护记录

| 时间 | 改动 | 影响范围 |
|------|------|---------|
| 初始 | max_tokens=500, timeoutMs=30000, 仅读 content | 两模块均受 token 上限和 30s 超时限制 |
| 修复 | 删除 max_tokens | 推理模型有足够 token 预算 |
| 修复 | timeoutMs → 120000 | 审查大 diff 不再超时 |
| 修复 | Config::timeoutMs 默认值同步修改 | reloadConfig 不会用回旧值 30000 |
| 修复 | content 为空时回退读取 reasoning_content | 支持 DeepSeek-R1 / OpenAI o1 等推理模型 |
| 修复 | system prompt 新增规则 9（后回退） | 提示词保持原始版本 |

---

## 五、SettingsService 中的 AI 配置项

| 方法 | 说明 | PreferencesDialog 位置 |
|------|------|----------------------|
| `aiProvider()` / `setAiProvider()` | 提供商：openai/anthropic/deepseek/moonshot/zhipu/qwen/ollama | ComboBox |
| `aiApiKey()` / `setAiApiKey()` | API 密钥 | QLineEdit (password) |
| `aiModel()` / `setAiModel()` | 模型名：gpt-4o / deepseek-chat / claude-sonnet-5 等 | QLineEdit |

`AIService::reloadConfig()` 根据 `aiProvider` 自动匹配 API base URL（见 `providerBaseUrls()` 映射表）。

---

## 六、AICommitPanel 在 ChangesPage 中的集成

`AICommitPanel` 嵌入在 `CommitPanel` 中（通过 `setExtraWidget()` 注入），位于 Commit 按钮左侧。点击 "Generate" 后：

1. `AICommitController::generate(repoPath)` 被调用
2. `emit generationStarted()` → AICommitPanel 显示 "Generating..."
3. 成功 → `emit generationSucceeded(suggestion)` → AICommitPanel 显示建议预览和 "Use This" 按钮
4. 失败 → `emit generationFailed(error)` → AICommitPanel 显示错误信息
5. 用户点 "Use This" → `AICommitController::applySuggestion()` 返回 `fullMessage()` → 填入 CommitPanel 的消息框

---

## 七、ReviewPanel 在 ChangesPage 中的集成

`ReviewPanel` 作为 `QStackedWidget` 的第三页（index 2），与 DiffViewer(index 0) 和 ConflictResolver(index 1) 通过 `ChangesPage::showReviewPanel()` 切换。

1. 用户点击 "Review Staged" 或 "Review Changes"
2. `CodeReviewController::reviewStaged / reviewWorkingTree` 被调用
3. 审查期间按钮切换为 Cancel（`ReviewPanel::setReviewing(true)`）
4. 结果写入 `ReviewFindingModel` → QListView 自动刷新
5. 用户点击列表项 → 右侧 QTextEdit 显示 HTML 格式的详情
6. 底部统计栏显示 "X critical, Y high, Z medium ... found"
