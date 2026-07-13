#ifndef APPCONTEXT_H
#define APPCONTEXT_H

#include "domain/repository.h"

#include <QObject>
#include <QString>

#include <memory>

class AIClient;
class AICommitController;
class AIService;
class BranchController;
class BranchListModel;
class BranchService;
class ChangesController;
class CodeReviewController;
class CodeReviewService;
class RemoteController;
class RemoteListModel;
class RemoteService;
<<<<<<< HEAD
class AuthController;
class AuthService;
class CredentialStore;
class GitHubApiClient;
class HttpClient;
class PullRequestController;
class PullRequestModel;
class PullRequestService;
=======
class ReviewFindingModel;
>>>>>>> 7d381e9066f13394fb21e2a8971e2aa555dd6a54
class StashController;
class StashListModel;
class StashService;
class TerminalController;
class TerminalOutputModel;
class TerminalService;
class CommitHistoryModel;
class CommitMessageService;
class CommitMessageSuggestionModel;
class ConflictController;
class ConflictFileModel;
class ConflictService;
class DiffLineModel;
class FileChangeModel;
class GitService;
class GitTaskRunner;
class HistoryController;
class MainController;
class MainWindow;
class MergeController;
class MergeLineModel;
class MergeService;
class MergeToolController;
class MergeToolService;
class RebaseController;
class RebaseService;
class RepositoryController;
class RepositoryListModel;
class RepositoryService;
class SettingsService;
class SyncController;
class SyncService;

class AppContext : public QObject
{
    Q_OBJECT

public:
    // 创建应用上下文，并可选择指定父对象
    explicit AppContext(QObject* parent = nullptr);

    // 释放上下文持有的服务和模型
    ~AppContext() override;

    // 禁止拷贝，避免重复持有同一批共享对象
    AppContext(const AppContext&) = delete;

    // 禁止赋值，避免重复持有同一批共享对象
    AppContext& operator=(const AppContext&) = delete;

    // 创建默认服务和模型
    void initialize();

    // 判断上下文是否已经完成初始化
    bool isInitialized() const;

    // 释放上下文资源
    void shutdown();

    // 返回配置服务；初始化前可能为空
    SettingsService* settingsService() const;

    // 返回同步 Git 服务；初始化前可能为空
    GitService* gitService() const;

    // 返回异步 Git 任务执行器；初始化前可能为空
    GitTaskRunner* gitTaskRunner() const;
    RepositoryService* repositoryService() const;
    BranchService* branchService() const;
    StashService* stashService() const;
    RemoteService* remoteService() const;
    SyncService* syncService() const;
    AuthService* authService() const;
    PullRequestService* pullRequestService() const;
    CredentialStore* credentialStore() const;

    // 返回仓库列表模型；初始化前可能为空
    RepositoryListModel* repositoryListModel() const;

    // 返回文件变更模型；初始化前可能为空
    FileChangeModel* fileChangeModel() const;
    DiffLineModel* diffLineModel() const;

    // 返回提交历史模型；初始化前可能为空
    CommitHistoryModel* commitHistoryModel() const;
    BranchListModel* branchListModel() const;
    StashListModel* stashListModel() const;
    RemoteListModel* remoteListModel() const;
    PullRequestModel* pullRequestModel() const;

    MainController* mainController() const;
    RepositoryController* repositoryController() const;
    ChangesController* changesController() const;
    HistoryController* historyController() const;
    BranchController* branchController() const;
    StashController* stashController() const;
    RemoteController* remoteController() const;
    AuthController* authController() const;
    PullRequestController* pullRequestController() const;
    SyncController* syncController() const;
    MergeController* mergeController() const;
    RebaseController* rebaseController() const;
    MergeService* mergeService() const;
    RebaseService* rebaseService() const;
    ConflictService* conflictService() const;
    MergeToolService* mergeToolService() const;
    ConflictController* conflictController() const;
    MergeToolController* mergeToolController() const;
    ConflictFileModel* conflictFileModel() const;
    MergeLineModel* mergeLineModel() const;

    // AI Commit Message（Phase 5）
    AIClient* aiClient() const;
    AIService* aiService() const;
    CommitMessageService* commitMessageService() const;
    AICommitController* aiCommitController() const;
    CommitMessageSuggestionModel* commitMessageSuggestionModel() const;

<<<<<<< HEAD
    // 命令行终端
    TerminalService* terminalService() const;
    TerminalController* terminalController() const;
    TerminalOutputModel* terminalOutputModel() const;
=======
    // AI Code Review（Phase 6）
    CodeReviewService* codeReviewService() const;
    CodeReviewController* codeReviewController() const;
    ReviewFindingModel* reviewFindingModel() const;
>>>>>>> 7d381e9066f13394fb21e2a8971e2aa555dd6a54

    // 返回当前主窗口；未设置时为空
    MainWindow* mainWindow() const;

    // 设置当前主窗口指针，上下文不拥有该对象
    void setMainWindow(MainWindow* mainWindow);

    // 返回当前打开的仓库
    Repository currentRepository() const;

    // 设置当前打开的仓库，并同步最近仓库列表
    void setCurrentRepository(const Repository& repository);

    // 清空当前仓库和仓库相关模型数据
    void clearCurrentRepository();

    // 判断当前是否存在可用仓库
    bool hasCurrentRepository() const;

    // 返回当前仓库路径；没有当前仓库时返回空字符串
    QString currentRepositoryPath() const;

    // 从配置中加载最近仓库到仓库列表模型
    void loadRecentRepositories();

    // 将仓库列表模型中的最近仓库保存到配置
    void saveRecentRepositories();

    // 添加或更新最近仓库，并保存配置
    void addRecentRepository(const Repository& repository);

    // 从最近仓库中移除指定路径，并保存配置
    void removeRecentRepository(const QString& localPath);

    // 清空仓库相关模型，包括文件变更和提交历史
    void clearRepositoryData();

    // 更新 Git 可执行文件路径，并同步到配置和 Git 服务
    void updateGitExecutablePath(const QString& gitExecutablePath);

signals:
    // 上下文初始化完成时发出
    void initialized();

    // 上下文关闭时发出
    void shutdownRequested();

    // 当前主窗口变化时发出
    void mainWindowChanged(MainWindow* mainWindow);

    // 当前仓库变化时发出
    void currentRepositoryChanged(const Repository& repository);

    // 当前仓库被清空时发出
    void currentRepositoryCleared();

private:
    // 创建配置服务、Git 服务、任务执行器和模型对象
    void createDefaultObjects();

    // 将配置中的 Git 路径应用到 Git 服务
    void applyGitExecutablePath();

private:
    // 用户配置读写服务
    std::unique_ptr<SettingsService> m_settingsService;

    // 同步 Git 业务服务
    std::unique_ptr<GitService> m_gitService;

    // 异步 Git 任务执行器
    std::unique_ptr<GitTaskRunner> m_gitTaskRunner;
    std::unique_ptr<RepositoryService> m_repositoryService;
    std::unique_ptr<BranchService> m_branchService;
    std::unique_ptr<StashService> m_stashService;
    std::unique_ptr<RemoteService> m_remoteService;
    std::unique_ptr<SyncService> m_syncService;
    std::unique_ptr<HttpClient> m_httpClient;
    std::unique_ptr<GitHubApiClient> m_githubClient;
    std::unique_ptr<CredentialStore> m_credentialStore;
    std::unique_ptr<AuthService> m_authService;
    std::unique_ptr<PullRequestService> m_pullRequestService;

    // 最近仓库列表模型
    std::unique_ptr<RepositoryListModel> m_repositoryListModel;

    // 当前仓库文件变更模型
    std::unique_ptr<FileChangeModel> m_fileChangeModel;
    std::unique_ptr<DiffLineModel> m_diffLineModel;

    // 当前仓库提交历史模型
    std::unique_ptr<CommitHistoryModel> m_commitHistoryModel;
    std::unique_ptr<BranchListModel> m_branchListModel;
    std::unique_ptr<StashListModel> m_stashListModel;
    std::unique_ptr<RemoteListModel> m_remoteListModel;
    std::unique_ptr<PullRequestModel> m_pullRequestModel;

    std::unique_ptr<MainController> m_mainController;
    std::unique_ptr<RepositoryController> m_repositoryController;
    std::unique_ptr<ChangesController> m_changesController;
    std::unique_ptr<HistoryController> m_historyController;
    std::unique_ptr<BranchController> m_branchController;
    std::unique_ptr<StashController> m_stashController;
    std::unique_ptr<RemoteController> m_remoteController;
    std::unique_ptr<AuthController> m_authController;
    std::unique_ptr<PullRequestController> m_pullRequestController;
    std::unique_ptr<SyncController> m_syncController;
    std::unique_ptr<MergeService> m_mergeService;
    std::unique_ptr<RebaseService> m_rebaseService;
    std::unique_ptr<MergeController> m_mergeController;
    std::unique_ptr<RebaseController> m_rebaseController;
    std::unique_ptr<ConflictService> m_conflictService;
    std::unique_ptr<MergeToolService> m_mergeToolService;
    std::unique_ptr<ConflictFileModel> m_conflictFileModel;
    std::unique_ptr<MergeLineModel> m_mergeLineModel;
    std::unique_ptr<ConflictController> m_conflictCtrl;
    std::unique_ptr<MergeToolController> m_mergeToolController;

    // AI Commit Message（Phase 5）
    std::unique_ptr<AIClient> m_aiClient;
    std::unique_ptr<AIService> m_aiService;
    std::unique_ptr<CommitMessageService> m_commitMessageService;
    std::unique_ptr<CommitMessageSuggestionModel> m_commitMessageSuggestionModel;
    std::unique_ptr<AICommitController> m_aiCommitController;

<<<<<<< HEAD
    // 命令行终端
    std::unique_ptr<TerminalService> m_terminalService;
    std::unique_ptr<TerminalOutputModel> m_terminalOutputModel;
    std::unique_ptr<TerminalController> m_terminalController;
=======
    // AI Code Review（Phase 6）
    std::unique_ptr<CodeReviewService> m_codeReviewService;
    std::unique_ptr<ReviewFindingModel> m_reviewFindingModel;
    std::unique_ptr<CodeReviewController> m_codeReviewController;
>>>>>>> 7d381e9066f13394fb21e2a8971e2aa555dd6a54

    // 当前主窗口指针，上下文不负责释放
    MainWindow* m_mainWindow;

    // 当前打开的仓库
    Repository m_currentRepository;

    // 是否已经完成初始化
    bool m_initialized;
};

#endif // APPCONTEXT_H
