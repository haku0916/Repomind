#include "appcontext.h"

#include "models/commithistorymodel.h"
#include "models/filechangemodel.h"
#include "models/repositorylistmodel.h"
#include "services/gitservice.h"
#include "services/gittaskrunner.h"
#include "services/settingsservice.h"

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
        && !m_repositoryListModel
        && !m_fileChangeModel
        && !m_commitHistoryModel) {
        return;
    }

    emit shutdownRequested();

    saveRecentRepositories();
    clearRepositoryData();

    m_commitHistoryModel.reset();
    m_fileChangeModel.reset();
    m_repositoryListModel.reset();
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

RepositoryListModel* AppContext::repositoryListModel() const
{
    return m_repositoryListModel.get();
}

FileChangeModel* AppContext::fileChangeModel() const
{
    return m_fileChangeModel.get();
}

CommitHistoryModel* AppContext::commitHistoryModel() const
{
    return m_commitHistoryModel.get();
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

    if (m_commitHistoryModel) {
        m_commitHistoryModel->clear();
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

    if (!m_repositoryListModel) {
        m_repositoryListModel = std::make_unique<RepositoryListModel>(this);
    }

    if (!m_fileChangeModel) {
        m_fileChangeModel = std::make_unique<FileChangeModel>(this);
    }

    if (!m_commitHistoryModel) {
        m_commitHistoryModel = std::make_unique<CommitHistoryModel>(this);
    }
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
