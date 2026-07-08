#include "repositoryservice.h"

#include "services/gitservice.h"
#include "services/settingsservice.h"

#include <QDateTime>
#include <QDir>

RepositoryService::RepositoryService(GitService* gitService,
                                     SettingsService* settingsService)
    : gitService_(gitService)
    , settingsService_(settingsService)
    , currentRepository_(std::nullopt)
{
}

Result<Repository> RepositoryService::openRepository(const QString& path)
{
    if (gitService_ == nullptr) {
        return Result<Repository>::failure(QStringLiteral("GitService is not initialized."));
    }

    const Result<Repository> result = gitService_->openRepository(path);

    if (result.isFailure()) {
        return result;
    }

    Repository repository = result.value();
    currentRepository_ = repository;

    // 将仓库添加到最近使用列表
    if (settingsService_ != nullptr) {
        settingsService_->addRecentRepository(repository);
    }

    return Result<Repository>::success(repository);
}

Result<Repository> RepositoryService::initRepository(const QString& path)
{
    if (gitService_ == nullptr) {
        return Result<Repository>::failure(QStringLiteral("GitService is not initialized."));
    }

    const Result<void> initResult = gitService_->init(path);

    if (initResult.isFailure()) {
        return Result<Repository>::failure(initResult.errorMessage());
    }

    // init 成功后打开仓库以获取完整信息
    return openRepository(path);
}

Result<Repository> RepositoryService::cloneRepository(const QString& url,
                                                      const QString& targetPath)
{
    if (gitService_ == nullptr) {
        return Result<Repository>::failure(QStringLiteral("GitService is not initialized."));
    }

    const Result<void> cloneResult = gitService_->clone(url, targetPath);

    if (cloneResult.isFailure()) {
        return Result<Repository>::failure(cloneResult.errorMessage());
    }

    // clone 成功后打开仓库以获取完整信息
    return openRepository(targetPath);
}

Result<void> RepositoryService::closeRepository(const QString& path)
{
    if (currentRepository_.has_value()
        && Repository::normalizePath(currentRepository_->localPath())
           == Repository::normalizePath(path)) {
        currentRepository_.reset();
    }

    return Result<void>::success();
}

Result<Repository> RepositoryService::currentRepository() const
{
    if (!currentRepository_.has_value()) {
        return Result<Repository>::failure(QStringLiteral("No repository is currently open."));
    }

    return Result<Repository>::success(currentRepository_.value());
}

Result<QString> RepositoryService::currentBranch(const QString& repoPath) const
{
    if (gitService_ == nullptr) {
        return Result<QString>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->currentBranch(repoPath);
}

Result<bool> RepositoryService::isGitRepository(const QString& path) const
{
    if (gitService_ == nullptr) {
        return Result<bool>::failure(QStringLiteral("GitService is not initialized."));
    }

    return gitService_->isGitRepository(path);
}

QStringList RepositoryService::recentRepositoryPaths() const
{
    if (settingsService_ == nullptr) {
        return QStringList();
    }

    QStringList paths;
    const QList<Repository> recent = settingsService_->recentRepositories();

    for (const Repository& repo : recent) {
        paths.append(repo.localPath());
    }

    return paths;
}

QList<Repository> RepositoryService::recentRepositories() const
{
    if (settingsService_ == nullptr) {
        return QList<Repository>();
    }

    return settingsService_->recentRepositories();
}

void RepositoryService::addRecentRepository(const Repository& repository)
{
    if (settingsService_ != nullptr) {
        settingsService_->addRecentRepository(repository);
    }
}

void RepositoryService::removeRecentRepository(const QString& path)
{
    if (settingsService_ != nullptr) {
        settingsService_->removeRecentRepository(path);
    }
}
