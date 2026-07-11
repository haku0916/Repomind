#include "historycontroller.h"

#include "domain/Tag.h"
#include "domain/diff.h"
#include "models/CommitGraphModel.h"
#include "models/commithistorymodel.h"
#include "models/difflinemodel.h"
#include "services/gitservice.h"

#include <QList>
#include <vector>

HistoryController::HistoryController(GitService* gitService,
                                     CommitHistoryModel* commitHistoryModel,
                                     CommitGraphModel* commitGraphModel,
                                     DiffLineModel* diffLineModel,
                                     QObject* parent)
    : BaseController(parent),
    m_gitService(gitService),
    m_commitHistoryModel(commitHistoryModel),
    m_commitGraphModel(commitGraphModel),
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

void HistoryController::loadCommitGraph(const QString& repoPath)
{
    if (!m_gitService) {
        emit commitGraphLoaded(false, QStringLiteral("Git service is not available."));
        return;
    }

    // 1. 获取全部分支的拓扑顺序提交
    const auto commitsResult = m_gitService->commitGraph(repoPath, 500);
    if (commitsResult.isFailure()) {
        emit commitGraphLoaded(false, commitsResult.errorMessage());
        emit errorOccurred(QStringLiteral("loadCommitGraph"), commitsResult.errorMessage());
        return;
    }

    // 2. 获取分支列表
    const auto branchesResult = m_gitService->branches(repoPath);
    std::vector<Branch> branches;
    if (branchesResult.isSuccess()) {
        const QList<Branch>& blist = branchesResult.value();
        branches.assign(blist.begin(), blist.end());
    }

    // 3. 获取 tag 列表
    const auto tagsResult = m_gitService->tags(repoPath);
    std::vector<Tag> tags;
    if (tagsResult.isSuccess()) {
        const QList<Tag>& tlist = tagsResult.value();
        tags.assign(tlist.begin(), tlist.end());
    }

    // 4. 获取 HEAD 哈希
    QString headHash;
    const auto headResult = m_gitService->currentHEAD(repoPath);
    if (headResult.isSuccess()) {
        headHash = headResult.value();
    }

    // 5. QList<Commit> → std::vector<Commit>
    const QList<Commit>& qCommits = commitsResult.value();
    std::vector<Commit> commitVector(qCommits.begin(), qCommits.end());

    // 6. 构建图形布局
    if (m_commitGraphModel) {
        m_commitGraphModel->buildLayout(commitVector, branches, tags, headHash);
    }

    emit commitGraphLoaded(true, QString());
}

Result<Commit> HistoryController::getCommitDetail(const QString& repoPath, const QString& commitHash)
{
    if (!m_gitService) {
        return Result<Commit>::failure(QStringLiteral("Git service is not available."));
    }

    Q_UNUSED(repoPath);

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

    const Result<QString> rawDiffResult = m_gitService->rawCommitDiff(repoPath, commitHash);

    if (rawDiffResult.isFailure()) {
        emit commitDiffLoaded(false, commitHash, rawDiffResult.errorMessage());
        emit errorOccurred(QStringLiteral("loadCommitDiff"), rawDiffResult.errorMessage());
        return;
    }

    const Diff diff = Diff::fromUnifiedDiff(rawDiffResult.value());

    if (m_diffLineModel) {
        m_diffLineModel->setDiff(diff);
    }

    emit commitDiffLoaded(true, commitHash, QString());
}

QList<Commit> HistoryController::filterByAuthor(const QString& author) const
{
    if (!m_commitHistoryModel) return QList<Commit>();

    const std::vector<Commit>& commits = m_commitHistoryModel->commits();
    QList<Commit> filtered;
    for (const Commit& commit : commits) {
        if (commit.authorName().contains(author, Qt::CaseInsensitive))
            filtered.append(commit);
    }
    return filtered;
}

QList<Commit> HistoryController::searchByMessage(const QString& keyword) const
{
    if (!m_commitHistoryModel) return QList<Commit>();

    const std::vector<Commit>& commits = m_commitHistoryModel->commits();
    QList<Commit> matched;
    for (const Commit& commit : commits) {
        if (commit.message().contains(keyword, Qt::CaseInsensitive))
            matched.append(commit);
    }
    return matched;
}

CommitHistoryModel* HistoryController::commitHistoryModel() const
{
    return m_commitHistoryModel;
}

CommitGraphModel* HistoryController::commitGraphModel() const
{
    return m_commitGraphModel;
}

DiffLineModel* HistoryController::diffLineModel() const
{
    return m_diffLineModel;
}

void HistoryController::clear()
{
    if (m_commitHistoryModel) m_commitHistoryModel->clear();
    if (m_commitGraphModel)   m_commitGraphModel->clear();
    if (m_diffLineModel)      m_diffLineModel->clear();
}
