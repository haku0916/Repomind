#include "appcontext.h"

#include "controllers/branchcontroller.h"
#include "controllers/changescontroller.h"
#include "controllers/historycontroller.h"
#include "controllers/maincontroller.h"
#include "controllers/repositorycontroller.h"
#include "controllers/RemoteController.h"
#include "controllers/StashController.h"
#include "controllers/synccontroller.h"
#include "models/branchlistmodel.h"
#include "models/commithistorymodel.h"
#include "models/difflinemodel.h"
#include "models/filechangemodel.h"
#include "models/RemoteListModel.h"
#include "models/repositorylistmodel.h"
#include "models/StashListModel.h"
#include "services/branchservice.h"
#include "services/gitservice.h"
#include "services/gittaskrunner.h"
#include "services/RemoteService.h"
#include "services/repositoryservice.h"
#include "services/settingsservice.h"
#include "services/StashService.h"
#include "services/syncservice.h"

#include <QCoreApplication>

AppContext::AppContext(QObject* parent)
    : QObject(parent),
    m_mainWindow(nullptr),
    m_initialized(false)
{
}

AppContext::~AppContext()
{
    shutdown();
}

void AppContext::initialize()
{
    if (m_initialized) {
        return;
    }

    createDefaultObjects();
    applyGitExecutablePath();
    loadRecentRepositories();

    m_initialized = true;
    emit initialized();
}

bool AppContext::isInitialized() const
{
    return m_initialized;
}

void AppContext::shutdown()
{
    if (!m_initialized
        && !m_settingsService
        && !m_gitService
        && !m_gitTaskRunner
        && !m_repositoryService
        && !m_branchService
        && !m_remoteService
        && !m_syncService
        && !m_repositoryListModel
        && !m_fileChangeModel
        && !m_diffLineModel
        && !m_commitHistoryModel
        && !m_branchListModel
        && !m_remoteListModel
        && !m_mainController
        && !m_repositoryController
        && !m_changesController
        && !m_historyController
        && !m_branchController
        && !m_remoteController
        && !m_syncController) {
        return;
    }

    emit shutdownRequested();

    saveRecentRepositories();
    clearRepositoryData();

    m_mainController.reset();
    m_syncController.reset();
    m_remoteController.reset();
    m_stashController.reset();
    m_branchController.reset();
    m_historyController.reset();
    m_changesController.reset();
    m_repositoryController.reset();

    m_remoteListModel.reset();
    m_stashListModel.reset();
    m_branchListModel.reset();
    m_commitHistoryModel.reset();
    m_diffLineModel.reset();
    m_fileChangeModel.reset();
    m_repositoryListModel.reset();

    m_syncService.reset();
    m_remoteService.reset();
    m_stashService.reset();
    m_branchService.reset();
    m_repositoryService.reset();
    m_gitTaskRunner.reset();
    m_gitService.reset();

    if (m_settingsService) {
        m_settingsService->sync();
        m_settingsService.reset();
    }

    m_currentRepository = Repository();
    m_mainWindow = nullptr;
    m_initialized = false;
}

SettingsService* AppContext::settingsService() const
{
    return m_settingsService.get();
}

GitService* AppContext::gitService() const
{
    return m_gitService.get();
}

GitTaskRunner* AppContext::gitTaskRunner() const
{
    return m_gitTaskRunner.get();
}

RepositoryService* AppContext::repositoryService() const
{
    return m_repositoryService.get();
}

BranchService* AppContext::branchService() const
{
    return m_branchService.get();
}

StashService* AppContext::stashService() const
{
    return m_stashService.get();
}

RemoteService* AppContext::remoteService() const
{
    return m_remoteService.get();
}

SyncService* AppContext::syncService() const
{
    return m_syncService.get();
}

RepositoryListModel* AppContext::repositoryListModel() const
{
    return m_repositoryListModel.get();
}

FileChangeModel* AppContext::fileChangeModel() const
{
    return m_fileChangeModel.get();
}

DiffLineModel* AppContext::diffLineModel() const
{
    return m_diffLineModel.get();
}

CommitHistoryModel* AppContext::commitHistoryModel() const
{
    return m_commitHistoryModel.get();
}

BranchListModel* AppContext::branchListModel() const
{
    return m_branchListModel.get();
}

StashListModel* AppContext::stashListModel() const
{
    return m_stashListModel.get();
}

RemoteListModel* AppContext::remoteListModel() const
{
    return m_remoteListModel.get();
}

MainController* AppContext::mainController() const
{
    return m_mainController.get();
}

RepositoryController* AppContext::repositoryController() const
{
    return m_repositoryController.get();
}

ChangesController* AppContext::changesController() const
{
    return m_changesController.get();
}

HistoryController* AppContext::historyController() const
{
    return m_historyController.get();
}

BranchController* AppContext::branchController() const
{
    return m_branchController.get();
}

StashController* AppContext::stashController() const
{
    return m_stashController.get();
}

RemoteController* AppContext::remoteController() const
{
    return m_remoteController.get();
}

SyncController* AppContext::syncController() const
{
    return m_syncController.get();
}

MainWindow* AppContext::mainWindow() const
{
    return m_mainWindow;
}

void AppContext::setMainWindow(MainWindow* mainWindow)
{
    if (m_mainWindow == mainWindow) {
        return;
    }

    m_mainWindow = mainWindow;
    emit mainWindowChanged(m_mainWindow);
}

Repository AppContext::currentRepository() const
{
    return m_currentRepository;
}

void AppContext::setCurrentRepository(const Repository& repository)
{
    m_currentRepository = repository;

    if (m_currentRepository.isValid() || !m_currentRepository.localPath().isEmpty()) {
        addRecentRepository(m_currentRepository);
    }

    emit currentRepositoryChanged(m_currentRepository);
}

void AppContext::clearCurrentRepository()
{
    if (!hasCurrentRepository() && m_currentRepository.localPath().isEmpty()) {
        clearRepositoryData();
        return;
    }

    m_currentRepository = Repository();
    clearRepositoryData();
    emit currentRepositoryCleared();
    emit currentRepositoryChanged(m_currentRepository);
}

bool AppContext::hasCurrentRepository() const
{
    return m_currentRepository.isValid();
}

QString AppContext::currentRepositoryPath() const
{
    return m_currentRepository.localPath();
}

void AppContext::loadRecentRepositories()
{
    if (!m_settingsService || !m_repositoryListModel) {
        return;
    }

    m_repositoryListModel->setRepositories(m_settingsService->recentRepositories());
}

void AppContext::saveRecentRepositories()
{
    if (!m_settingsService || !m_repositoryListModel) {
        return;
    }

    m_settingsService->setRecentRepositories(m_repositoryListModel->repositories());
}

void AppContext::addRecentRepository(const Repository& repository)
{
    if (repository.localPath().isEmpty()) {
        return;
    }

    if (m_repositoryListModel) {
        m_repositoryListModel->upsertRepository(repository);
    }

    if (m_settingsService) {
        m_settingsService->addRecentRepository(repository);
    }
}

void AppContext::removeRecentRepository(const QString& localPath)
{
    if (m_repositoryListModel) {
        m_repositoryListModel->removeRepository(localPath);
    }

    if (m_settingsService) {
        m_settingsService->removeRecentRepository(localPath);
    }

    if (Repository::normalizePath(m_currentRepository.localPath())
        == Repository::normalizePath(localPath)) {
        clearCurrentRepository();
    }
}

void AppContext::clearRepositoryData()
{
    if (m_fileChangeModel) {
        m_fileChangeModel->clear();
    }

    if (m_diffLineModel) {
        m_diffLineModel->clear();
    }

    if (m_commitHistoryModel) {
        m_commitHistoryModel->clear();
    }

    if (m_branchListModel) {
        m_branchListModel->clear();
    }

    if (m_stashListModel) {
        m_stashListModel->clear();
    }

    if (m_remoteListModel) {
        m_remoteListModel->clear();
    }
}

void AppContext::updateGitExecutablePath(const QString& gitExecutablePath)
{
    const QString cleanPath = gitExecutablePath.trimmed();

    if (m_settingsService) {
        m_settingsService->setGitExecutablePath(cleanPath);
    }

    if (m_gitService) {
        m_gitService->setGitExecutablePath(cleanPath);
    }

    if (m_gitTaskRunner) {
        m_gitTaskRunner->setGitExecutablePath(cleanPath);
    }
}

void AppContext::createDefaultObjects()
{
    if (!m_settingsService) {
        m_settingsService = std::make_unique<SettingsService>(
            QCoreApplication::organizationName(),
            QCoreApplication::applicationName());
    }

    if (!m_gitService) {
        m_gitService = std::make_unique<GitService>();
    }

    if (!m_gitTaskRunner) {
        m_gitTaskRunner = std::make_unique<GitTaskRunner>(this);
    }

    if (!m_repositoryService) {
        m_repositoryService = std::make_unique<RepositoryService>(
            m_gitService.get(),
            m_settingsService.get());
    }

    if (!m_branchService) {
        m_branchService = std::make_unique<BranchService>(m_gitService.get());
    }

    if (!m_stashService) {
        m_stashService = std::make_unique<StashService>(m_gitService.get());
    }

    if (!m_remoteService) {
        m_remoteService = std::make_unique<RemoteService>(m_gitService.get());
    }

    if (!m_syncService) {
        m_syncService = std::make_unique<SyncService>(m_gitService.get());
    }

    if (!m_repositoryListModel) {
        m_repositoryListModel = std::make_unique<RepositoryListModel>(this);
    }

    if (!m_fileChangeModel) {
        m_fileChangeModel = std::make_unique<FileChangeModel>(this);
    }

    if (!m_diffLineModel) {
        m_diffLineModel = std::make_unique<DiffLineModel>(this);
    }

    if (!m_commitHistoryModel) {
        m_commitHistoryModel = std::make_unique<CommitHistoryModel>(this);
    }

    if (!m_branchListModel) {
        m_branchListModel = std::make_unique<BranchListModel>(this);
    }

    if (!m_stashListModel) {
        m_stashListModel = std::make_unique<StashListModel>(this);
    }

    if (!m_remoteListModel) {
        m_remoteListModel = std::make_unique<RemoteListModel>(this);
    }

    if (!m_repositoryController) {
        m_repositoryController = std::make_unique<RepositoryController>(
            m_repositoryService.get(),
            m_repositoryListModel.get(),
            this);
    }

    if (!m_changesController) {
        m_changesController = std::make_unique<ChangesController>(
            m_gitService.get(),
            m_fileChangeModel.get(),
            m_diffLineModel.get(),
            this);
    }

    if (!m_historyController) {
        m_historyController = std::make_unique<HistoryController>(
            m_gitService.get(),
            m_commitHistoryModel.get(),
            m_diffLineModel.get(),
            this);
    }

    if (!m_branchController) {
        m_branchController = std::make_unique<BranchController>(
            m_branchService.get(),
            m_branchListModel.get(),
            this);
    }

    if (!m_stashController) {
        m_stashController = std::make_unique<StashController>(
            m_stashService.get(),
            m_stashListModel.get(),
            m_diffLineModel.get(),
            this);
    }

    if (!m_remoteController) {
        m_remoteController = std::make_unique<RemoteController>(
            m_remoteService.get(),
            m_remoteListModel.get(),
            this);
    }

    if (!m_syncController) {
        m_syncController = std::make_unique<SyncController>(
            m_syncService.get(),
            this);
    }

    if (!m_mainController) {
        m_mainController = std::make_unique<MainController>(this);
    }

    m_mainController->setRepositoryController(m_repositoryController.get());
    m_mainController->setChangesController(m_changesController.get());
    m_mainController->setHistoryController(m_historyController.get());
    m_mainController->setBranchController(m_branchController.get());
    m_mainController->setStashController(m_stashController.get());
    m_mainController->setRemoteController(m_remoteController.get());
    m_mainController->setSyncController(m_syncController.get());
    m_mainController->setGitService(m_gitService.get());
    m_mainController->setSettingsService(m_settingsService.get());
}

void AppContext::applyGitExecutablePath()
{
    if (!m_settingsService) {
        return;
    }

    const QString gitExecutablePath = m_settingsService->gitExecutablePath();

    if (m_gitService) {
        m_gitService->setGitExecutablePath(gitExecutablePath);
    }

    if (m_gitTaskRunner) {
        m_gitTaskRunner->setGitExecutablePath(gitExecutablePath);
    }
}
