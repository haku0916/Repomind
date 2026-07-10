#include "MergeToolService.h"

#include "services/gitservice.h"

MergeToolService::MergeToolService(GitService* gitService)
    : gitService_(gitService)
{
}

Result<MergeFileContent> MergeToolService::loadThreeWayContent(
    const QString& repoPath, const QString& filePath) const
{
    if (!gitService_)
        return Result<MergeFileContent>::failure(
            QStringLiteral("GitService not initialized"));

    MergeFileContent content;
    content.filePath = filePath;

    const Result<QString> baseResult = gitService_->readBaseFile(repoPath, filePath);
    if (baseResult.isSuccess()) content.baseContent = baseResult.value();

    const Result<QString> oursResult = gitService_->readOursFile(repoPath, filePath);
    if (oursResult.isSuccess()) content.oursContent = oursResult.value();

    const Result<QString> theirsResult = gitService_->readTheirsFile(repoPath, filePath);
    if (theirsResult.isSuccess()) content.theirsContent = theirsResult.value();

    return Result<MergeFileContent>::success(content);
}

Result<void> MergeToolService::saveResolvedContent(
    const QString& repoPath, const QString& filePath, const QString& content) const
{
    if (!gitService_)
        return Result<void>::failure(QStringLiteral("GitService not initialized"));
    return gitService_->writeResolvedFile(repoPath, filePath, content);
}
