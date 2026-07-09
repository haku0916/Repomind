#include "historycontroller.h"

#include "domain/diff.h"
#include "models/commithistorymodel.h"
#include "models/difflinemodel.h"
#include "services/gitservice.h"

#include <QList>
#include <vector>

HistoryController::HistoryController(GitService* gitService,
                                     CommitHistoryModel* commitHistoryModel,
                                     DiffLineModel* diffLineModel,
                                     QObject* parent)
    : QObject(parent),
    m_gitService(gitService),
    m_commitHistoryModel(commitHistoryModel),
    m_diffLineModel(diffLineModel)
{
}

void HistoryController::loadHistory(const QString& repoPath, int maxCount)
{
    if (!m_gitService) {
        emit historyLoaded(false, QStringLiteral("Git service is not available."));
        return;
    }

    const Result<QList<Commit>> result = m_gitService->commitHistory(repoPath, maxCount);

    if (result.isFailure()) {
        emit historyLoaded(false, result.errorMessage());
        emit errorOccurred(QStringLiteral("loadHistory"), result.errorMessage());
        return;
    }

    if (m_commitHistoryModel) {
        const QList<Commit>& commits = result.value();
        const std::vector<Commit> commitVector(commits.begin(), commits.end());
        m_commitHistoryModel->setCommits(commitVector);
    }

    emit historyLoaded(true, QString());
}

Result<Commit> HistoryController::getCommitDetail(const QString& repoPath, const QString& commitHash)
{
    if (!m_gitService) {
        return Result<Commit>::failure(QStringLiteral("Git service is not available."));
    }

    // 通过 git show 获取单个提交详情
    const Result<QString> showResult = m_gitService->rawDiff(repoPath, commitHash);

    if (showResult.isFailure()) {
        return Result<Commit>::failure(showResult.errorMessage());
    }

    // 尝试从模型中查找已加载的提交
    if (m_commitHistoryModel) {
        const Commit cached = m_commitHistoryModel->commitForHash(commitHash);
        if (cached.isValid()) {
            return Result<Commit>::success(cached);
        }
    }

    return Result<Commit>::failure(
        QStringLiteral("Commit %1 not found in loaded history.").arg(commitHash));
}

void HistoryController::loadCommitDiff(const QString& repoPath, const QString& commitHash)
{
    if (!m_gitService) {
        emit commitDiffLoaded(false, commitHash, QStringLiteral("Git service is not available."));
        return;
    }

    // 获取指定提交的原始 diff 文本
    const Result<QString> rawDiffResult = m_gitService->rawDiff(repoPath, commitHash);

    if (rawDiffResult.isFailure()) {
        emit commitDiffLoaded(false, commitHash, rawDiffResult.errorMessage());
        emit errorOccurred(QStringLiteral("loadCommitDiff"), rawDiffResult.errorMessage());
        return;
    }

    // 解析为结构化 Diff 对象
    const Diff diff = Diff::fromUnifiedDiff(rawDiffResult.value());

    if (m_diffLineModel) {
        m_diffLineModel->setDiff(diff);
    }

    emit commitDiffLoaded(true, commitHash, QString());
}

QList<Commit> HistoryController::filterByAuthor(const QString& author) const
{
    if (!m_commitHistoryModel) {
        return QList<Commit>();
    }

    const std::vector<Commit>& commits = m_commitHistoryModel->commits();
    QList<Commit> filtered;

    for (const Commit& commit : commits) {
        if (commit.authorName().contains(author, Qt::CaseInsensitive)) {
            filtered.append(commit);
        }
    }

    return filtered;
}

QList<Commit> HistoryController::searchByMessage(const QString& keyword) const
{
    if (!m_commitHistoryModel) {
        return QList<Commit>();
    }

    const std::vector<Commit>& commits = m_commitHistoryModel->commits();
    QList<Commit> matched;

    for (const Commit& commit : commits) {
        if (commit.message().contains(keyword, Qt::CaseInsensitive)) {
            matched.append(commit);
        }
    }

    return matched;
}

CommitHistoryModel* HistoryController::commitHistoryModel() const
{
    return m_commitHistoryModel;
}

DiffLineModel* HistoryController::diffLineModel() const
{
    return m_diffLineModel;
}

void HistoryController::clear()
{
    if (m_commitHistoryModel) {
        m_commitHistoryModel->clear();
    }

    if (m_diffLineModel) {
        m_diffLineModel->clear();
    }
}
