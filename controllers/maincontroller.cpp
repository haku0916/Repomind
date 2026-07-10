#include "maincontroller.h"

#include "branchcontroller.h"
#include "changescontroller.h"
#include "historycontroller.h"
#include "repositorycontroller.h"
#include "RemoteController.h"
#include "StashController.h"
#include "synccontroller.h"
#include "services/gitservice.h"
#include "services/settingsservice.h"

MainController::MainController(QObject* parent)
    : QObject(parent),
    m_repositoryController(nullptr),
    m_changesController(nullptr),
    m_historyController(nullptr),
    m_branchController(nullptr),
    m_stashController(nullptr),
    m_remoteController(nullptr),
    m_syncController(nullptr),
    m_gitService(nullptr),
    m_settingsService(nullptr)
{
}

// -- 依赖注入 --

void MainController::setRepositoryController(RepositoryController* controller)
{
    if (m_repositoryController) {
        QObject::disconnect(m_repositoryController, &RepositoryController::errorOccurred,
                            this, &MainController::onSubControllerError);
    }

    m_repositoryController = controller;
    connectErrorSignals();
}

void MainController::setChangesController(ChangesController* controller)
{
    if (m_changesController) {
        QObject::disconnect(m_changesController, &ChangesController::errorOccurred,
                            this, &MainController::onSubControllerError);
    }

    m_changesController = controller;
    connectErrorSignals();
}

void MainController::setHistoryController(HistoryController* controller)
{
    if (m_historyController) {
        QObject::disconnect(m_historyController, &HistoryController::errorOccurred,
                            this, &MainController::onSubControllerError);
    }

    m_historyController = controller;
    connectErrorSignals();
}

void MainController::setBranchController(BranchController* controller)
{
    if (m_branchController) {
        QObject::disconnect(m_branchController, &BranchController::errorOccurred,
                            this, &MainController::onSubControllerError);
    }

    m_branchController = controller;
    connectErrorSignals();
}

void MainController::setStashController(StashController* controller)
{
    if (m_stashController) {
        QObject::disconnect(m_stashController, &StashController::errorOccurred,
                            this, &MainController::onSubControllerError);
    }

    m_stashController = controller;
    connectErrorSignals();
}

void MainController::setRemoteController(RemoteController* controller)
{
    if (m_remoteController) {
        QObject::disconnect(m_remoteController, &RemoteController::errorOccurred,
                            this, &MainController::onSubControllerError);
    }

    m_remoteController = controller;
    connectErrorSignals();
}

void MainController::setSyncController(SyncController* controller)
{
    if (m_syncController) {
        QObject::disconnect(m_syncController, &SyncController::errorOccurred,
                            this, &MainController::onSubControllerError);
    }

    m_syncController = controller;
    connectErrorSignals();
}

void MainController::setGitService(GitService* gitService)
{
    m_gitService = gitService;
}

void MainController::setSettingsService(SettingsService* settingsService)
{
    m_settingsService = settingsService;
}

// -- 操作 --

void MainController::openRepository(const QString& path)
{
    if (!m_repositoryController) {
        emit globalError(QStringLiteral("打开仓库失败"),
                         QStringLiteral("Repository controller is not available."));
        return;
    }

    m_repositoryController->openRepository(path);
}

void MainController::switchToRepository(const QString& repoPath)
{
    m_currentRepoPath = repoPath;

    // 刷新当前仓库的全部数据
    if (m_changesController) {
        m_changesController->refreshChanges(repoPath);
    }

    if (m_historyController) {
        m_historyController->loadHistory(repoPath);
    }

    if (m_branchController) {
        m_branchController->loadBranches(repoPath);
    }

    if (m_stashController) {
        m_stashController->loadStashes(repoPath);
    }

    if (m_remoteController) {
        m_remoteController->loadRemotes(repoPath);
    }

    emit repositorySwitched(repoPath);
}

void MainController::closeCurrentRepository()
{
    m_currentRepoPath.clear();

    if (m_changesController) {
        m_changesController->clear();
    }

    if (m_historyController) {
        m_historyController->clear();
    }

    if (m_branchController) {
        m_branchController->clear();
    }

    if (m_stashController) {
        m_stashController->clear();
    }

    if (m_remoteController) {
        m_remoteController->clear();
    }

    emit repositoryClosed();
}

void MainController::refreshAll()
{
    if (m_currentRepoPath.isEmpty()) {
        return;
    }

    if (m_changesController) {
        m_changesController->refreshChanges(m_currentRepoPath);
    }

    if (m_historyController) {
        m_historyController->loadHistory(m_currentRepoPath);
    }

    if (m_branchController) {
        m_branchController->loadBranches(m_currentRepoPath);
    }

    if (m_stashController) {
        m_stashController->loadStashes(m_currentRepoPath);
    }

    if (m_remoteController) {
        m_remoteController->loadRemotes(m_currentRepoPath);
    }

    emit refreshCompleted();
}

// -- 查询 --

QString MainController::currentRepositoryPath() const
{
    return m_currentRepoPath;
}

RepositoryController* MainController::repositoryController() const
{
    return m_repositoryController;
}

ChangesController* MainController::changesController() const
{
    return m_changesController;
}

HistoryController* MainController::historyController() const
{
    return m_historyController;
}

BranchController* MainController::branchController() const
{
    return m_branchController;
}

StashController* MainController::stashController() const
{
    return m_stashController;
}

RemoteController* MainController::remoteController() const
{
    return m_remoteController;
}

SyncController* MainController::syncController() const
{
    return m_syncController;
}

// -- 私有方法 --

void MainController::onSubControllerError(const QString& operation, const QString& errorMessage)
{
    emit globalError(operation, errorMessage);
}

void MainController::connectErrorSignals()
{
    // 连接各子控制器的 errorOccurred 信号到全局错误转发槽
    if (m_repositoryController) {
        // 避免重复连接
        QObject::disconnect(m_repositoryController, &RepositoryController::errorOccurred,
                            this, &MainController::onSubControllerError);
        QObject::connect(m_repositoryController, &RepositoryController::errorOccurred,
                         this, &MainController::onSubControllerError);
    }

    if (m_changesController) {
        QObject::disconnect(m_changesController, &ChangesController::errorOccurred,
                            this, &MainController::onSubControllerError);
        QObject::connect(m_changesController, &ChangesController::errorOccurred,
                         this, &MainController::onSubControllerError);
    }

    if (m_historyController) {
        QObject::disconnect(m_historyController, &HistoryController::errorOccurred,
                            this, &MainController::onSubControllerError);
        QObject::connect(m_historyController, &HistoryController::errorOccurred,
                         this, &MainController::onSubControllerError);
    }

    if (m_branchController) {
        QObject::disconnect(m_branchController, &BranchController::errorOccurred,
                            this, &MainController::onSubControllerError);
        QObject::connect(m_branchController, &BranchController::errorOccurred,
                         this, &MainController::onSubControllerError);
    }

    if (m_stashController) {
        QObject::disconnect(m_stashController, &StashController::errorOccurred,
                            this, &MainController::onSubControllerError);
        QObject::connect(m_stashController, &StashController::errorOccurred,
                         this, &MainController::onSubControllerError);
    }

    if (m_remoteController) {
        QObject::disconnect(m_remoteController, &RemoteController::errorOccurred,
                            this, &MainController::onSubControllerError);
        QObject::connect(m_remoteController, &RemoteController::errorOccurred,
                         this, &MainController::onSubControllerError);
    }

    if (m_syncController) {
        QObject::disconnect(m_syncController, &SyncController::errorOccurred,
                            this, &MainController::onSubControllerError);
        QObject::connect(m_syncController, &SyncController::errorOccurred,
                         this, &MainController::onSubControllerError);
    }
}
