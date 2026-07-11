#include "repositorycontroller.h"

#include "models/repositorylistmodel.h"
#include "services/repositoryservice.h"

RepositoryController::RepositoryController(RepositoryService* repositoryService,
                                           RepositoryListModel* repositoryListModel,
                                           QObject* parent)
    : BaseController(parent),
    m_repositoryService(repositoryService),
    m_repositoryListModel(repositoryListModel)
{
}

void RepositoryController::openRepository(const QString& path)
{
    if (!m_repositoryService) {
        emit openFailed(path, QStringLiteral("Repository service is not available."));
        return;
    }

    const Result<Repository> result = m_repositoryService->openRepository(path);

    if (result.isFailure()) {
        emit openFailed(path, result.errorMessage());
        emit errorOccurred(QStringLiteral("openRepository"), result.errorMessage());
        return;
    }

    const Repository& repository = result.value();

    if (m_repositoryListModel) {
        m_repositoryListModel->upsertRepository(repository);
    }

    m_repositoryService->addRecentRepository(repository);

    emit repositoryOpened(repository);
}

void RepositoryController::initRepository(const QString& path)
{
    if (!m_repositoryService) {
        emit errorOccurred(QStringLiteral("initRepository"),
                           QStringLiteral("Repository service is not available."));
        return;
    }

    const Result<Repository> result = m_repositoryService->initRepository(path);

    if (result.isFailure()) {
        emit errorOccurred(QStringLiteral("initRepository"), result.errorMessage());
        return;
    }

    const Repository& repository = result.value();

    if (m_repositoryListModel) {
        m_repositoryListModel->upsertRepository(repository);
    }

    emit repositoryInitialized(repository);
}

void RepositoryController::cloneRepository(const QString& url, const QString& targetPath)
{
    if (!m_repositoryService) {
        emit cloneFailed(url, QStringLiteral("Repository service is not available."));
        return;
    }

    const Result<Repository> result = m_repositoryService->cloneRepository(url, targetPath);

    if (result.isFailure()) {
        emit cloneFailed(url, result.errorMessage());
        emit errorOccurred(QStringLiteral("cloneRepository"), result.errorMessage());
        return;
    }

    const Repository& repository = result.value();

    if (m_repositoryListModel) {
        m_repositoryListModel->addRepository(repository);
    }

    emit repositoryCloned(repository);
}

Result<void> RepositoryController::closeRepository(const QString& path)
{
    if (!m_repositoryService) {
        return Result<void>::failure(QStringLiteral("Repository service is not available."));
    }

    return m_repositoryService->closeRepository(path);
}

void RepositoryController::loadRecentRepositories()
{
    if (!m_repositoryService || !m_repositoryListModel) {
        return;
    }

    const QList<Repository> repositories = m_repositoryService->recentRepositories();
    m_repositoryListModel->setRepositories(repositories);

    emit recentRepositoriesLoaded();
}

void RepositoryController::addRecentRepository(const Repository& repository)
{
    if (m_repositoryService) {
        m_repositoryService->addRecentRepository(repository);
    }

    if (m_repositoryListModel) {
        m_repositoryListModel->upsertRepository(repository);
    }
}

void RepositoryController::removeRecentRepository(const QString& path)
{
    if (m_repositoryService) {
        m_repositoryService->removeRecentRepository(path);
    }

    if (m_repositoryListModel) {
        m_repositoryListModel->removeRepository(path);
    }
}

void RepositoryController::clearRecentRepositories()
{
    if (m_repositoryListModel) {
        m_repositoryListModel->clear();
    }
}

Result<bool> RepositoryController::isGitRepository(const QString& path) const
{
    if (!m_repositoryService) {
        return Result<bool>::failure(QStringLiteral("Repository service is not available."));
    }

    return m_repositoryService->isGitRepository(path);
}

RepositoryListModel* RepositoryController::repositoryListModel() const
{
    return m_repositoryListModel;
}
