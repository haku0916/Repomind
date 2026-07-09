#include "CommitHistoryModelTest.h"
#include "test/TestUtils.h"

#include "domain/commit.h"
#include "models/commithistorymodel.h"

#include <QDateTime>
#include <QModelIndex>

// ============================================================================
// 辅助函数：创建测试用 Commit
// ============================================================================

namespace {

Commit makeCommit(const QString& hash, const QString& summary,
                  const QString& authorName = QString(),
                  const QDateTime& authorDate = QDateTime())
{
    Commit c(hash, summary);
    if (!authorName.isEmpty()) {
        c.setAuthorName(authorName);
    }
    if (authorDate.isValid()) {
        c.setAuthorDate(authorDate);
    }
    return c;
}

} // anonymous namespace

// ============================================================================
// 构造
// ============================================================================

CommitHistoryModelTest::CommitHistoryModelTest() = default;

// ============================================================================
// runAll
// ============================================================================

bool CommitHistoryModelTest::runAll(QString* errorMessage)
{
    if (!commitHistoryModelRowAndColumnCount(errorMessage)) {
        return false;
    }

    if (!commitHistoryModelDisplayRoleData(errorMessage)) {
        return false;
    }

    if (!commitHistoryModelCustomRoleData(errorMessage)) {
        return false;
    }

    if (!commitHistoryModelHeaderData(errorMessage)) {
        return false;
    }

    if (!commitHistoryModelRoleNames(errorMessage)) {
        return false;
    }

    if (!commitHistoryModelSetData(errorMessage)) {
        return false;
    }

    if (!commitHistoryModelFlags(errorMessage)) {
        return false;
    }

    if (!commitHistoryModelClearAndCount(errorMessage)) {
        return false;
    }

    if (!commitHistoryModelCommitAt(errorMessage)) {
        return false;
    }

    if (!commitHistoryModelAppendCommits(errorMessage)) {
        return false;
    }

    if (!commitHistoryModelAddUpdateUpsert(errorMessage)) {
        return false;
    }

    if (!commitHistoryModelRemove(errorMessage)) {
        return false;
    }

    if (!commitHistoryModelHashLookup(errorMessage)) {
        return false;
    }

    if (!commitHistoryModelMergeCommits(errorMessage)) {
        return false;
    }

    if (!commitHistoryModelCommitsTouchingFile(errorMessage)) {
        return false;
    }

    if (!commitHistoryModelLatestCommit(errorMessage)) {
        return false;
    }

    if (!commitHistoryModelSetCommitsFiltersInvalid(errorMessage)) {
        return false;
    }

    if (!commitHistoryModelCommitsGetter(errorMessage)) {
        return false;
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - rowCount / columnCount
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelRowAndColumnCount(QString* errorMessage) const
{
    CommitHistoryModel model;

    // 空模型
    if (model.rowCount() != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("empty model rowCount should be 0"));
    }

    if (model.columnCount() != CommitHistoryModel::ColumnCount) {
        return TestUtils::fail(errorMessage, QStringLiteral("columnCount should be ColumnCount (4)"));
    }

    // 设置数据后
    std::vector<Commit> commits;
    commits.push_back(makeCommit(QStringLiteral("abc123"), QStringLiteral("First commit")));
    commits.push_back(makeCommit(QStringLiteral("def456"), QStringLiteral("Second commit")));
    commits.push_back(makeCommit(QStringLiteral("ghi789"), QStringLiteral("Third commit")));

    model.setCommits(commits);

    if (model.rowCount() != 3) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("rowCount after setCommits should be 3, got %1").arg(model.rowCount()));
    }

    if (model.columnCount() != CommitHistoryModel::ColumnCount) {
        return TestUtils::fail(errorMessage, QStringLiteral("columnCount should stay constant"));
    }

    // 父索引非空时 rowCount 应为 0
    const QModelIndex parent = model.index(0, 0);
    if (model.rowCount(parent) != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("rowCount with valid parent should be 0"));
    }

    if (model.columnCount(parent) != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("columnCount with valid parent should be 0"));
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - DisplayRole data
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelDisplayRoleData(QString* errorMessage) const
{
    CommitHistoryModel model;

    Commit commit(QStringLiteral("a1b2c3d4e5f6a7b8c9d0e1f2a3b4c5d6e7f8a9b0"),
                  QStringLiteral("Fix null pointer dereference"));
    commit.setAuthorName(QStringLiteral("Alice"));
    commit.setAuthorDate(QDateTime(QDate(2025, 6, 15), QTime(10, 30, 0)));

    model.setCommits({commit});

    // HashColumn 返回 shortHash
    {
        const QModelIndex idx = model.index(0, CommitHistoryModel::HashColumn);
        const QVariant value = model.data(idx, Qt::DisplayRole);
        if (value.toString() != QStringLiteral("a1b2c3d")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("HashColumn DisplayRole should be shortHash 'a1b2c3d', got '%1'")
                            .arg(value.toString()));
        }
    }

    // MessageColumn 返回 summary
    {
        const QModelIndex idx = model.index(0, CommitHistoryModel::MessageColumn);
        const QVariant value = model.data(idx, Qt::DisplayRole);
        if (value.toString() != QStringLiteral("Fix null pointer dereference")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("MessageColumn DisplayRole mismatch: '%1'").arg(value.toString()));
        }
    }

    // AuthorColumn 返回 displayAuthor
    {
        const QModelIndex idx = model.index(0, CommitHistoryModel::AuthorColumn);
        const QVariant value = model.data(idx, Qt::DisplayRole);
        if (value.toString() != QStringLiteral("Alice")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("AuthorColumn DisplayRole should be 'Alice', got '%1'")
                            .arg(value.toString()));
        }
    }

    // DateColumn 返回 displayDate
    {
        const QModelIndex idx = model.index(0, CommitHistoryModel::DateColumn);
        const QVariant value = model.data(idx, Qt::DisplayRole);
        if (value.toString() != QStringLiteral("2025-06-15 10:30")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("DateColumn DisplayRole mismatch: '%1'").arg(value.toString()));
        }
    }

    // 无效索引
    {
        const QModelIndex invalidIdx;
        const QVariant value = model.data(invalidIdx, Qt::DisplayRole);
        if (value.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("data() with invalid index should return invalid QVariant"));
        }
    }

    // 越界行号
    {
        const QModelIndex outOfRange = model.index(99, 0);
        const QVariant value = model.data(outOfRange, Qt::DisplayRole);
        if (value.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("data() with out-of-range row should return invalid QVariant"));
        }
    }

    // EditRole 返回 summary
    {
        const QModelIndex idx = model.index(0, CommitHistoryModel::MessageColumn);
        const QVariant value = model.data(idx, Qt::EditRole);
        if (value.toString() != QStringLiteral("Fix null pointer dereference")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("EditRole should return summary, got '%1'").arg(value.toString()));
        }
    }

    // ToolTipRole 返回完整 message
    {
        commit.setBody(QStringLiteral("Detailed description"));
        model.setCommits({commit});
        const QModelIndex idx = model.index(0, 0);
        const QVariant value = model.data(idx, Qt::ToolTipRole);
        if (!value.toString().contains(QStringLiteral("Detailed description"))) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ToolTipRole should contain full message, got '%1'").arg(value.toString()));
        }
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - 自定义角色 data
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelCustomRoleData(QString* errorMessage) const
{
    CommitHistoryModel model;

    Commit commit(QStringLiteral("abc123def456"));
    commit.setSummary(QStringLiteral("Test commit"));
    commit.setBody(QStringLiteral("Body text"));
    commit.setAuthorName(QStringLiteral("Alice"));
    commit.setAuthorEmail(QStringLiteral("alice@example.com"));
    commit.setAuthorDate(QDateTime(QDate(2025, 1, 1), QTime(12, 0, 0)));
    commit.setCommitterName(QStringLiteral("Bob"));
    commit.setCommitterEmail(QStringLiteral("bob@example.com"));
    commit.setCommitterDate(QDateTime(QDate(2025, 1, 1), QTime(12, 5, 0)));
    commit.addParentHash(QStringLiteral("parent1"));
    commit.addParentHash(QStringLiteral("parent2"));
    commit.addChangedFile(QStringLiteral("main.cpp"));
    commit.addChangedFile(QStringLiteral("README.md"));

    model.setCommits({commit});

    const QModelIndex idx = model.index(0, 0);

    // CommitRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::CommitRole);
        if (!v.canConvert<Commit>()) {
            return TestUtils::fail(errorMessage, QStringLiteral("CommitRole should return a Commit"));
        }
        const Commit retrieved = v.value<Commit>();
        if (retrieved.hash() != QStringLiteral("abc123def456")) {
            return TestUtils::fail(errorMessage, QStringLiteral("CommitRole returned wrong commit"));
        }
    }

    // HashRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::HashRole);
        if (v.toString() != QStringLiteral("abc123def456")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("HashRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // ShortHashRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::ShortHashRole);
        if (v.toString() != QStringLiteral("abc123d")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ShortHashRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // MessageRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::MessageRole);
        if (!v.toString().startsWith(QStringLiteral("Test commit"))) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("MessageRole should start with summary"));
        }
    }

    // SummaryRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::SummaryRole);
        if (v.toString() != QStringLiteral("Test commit")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("SummaryRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // BodyRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::BodyRole);
        if (v.toString() != QStringLiteral("Body text")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("BodyRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // DisplayTitleRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::DisplayTitleRole);
        if (v.toString() != QStringLiteral("Test commit")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("DisplayTitleRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // AuthorRole / AuthorDisplayRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::AuthorRole);
        if (v.toString() != QStringLiteral("Alice")) {
            return TestUtils::fail(errorMessage, QStringLiteral("AuthorRole mismatch"));
        }
    }

    // AuthorNameRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::AuthorNameRole);
        if (v.toString() != QStringLiteral("Alice")) {
            return TestUtils::fail(errorMessage, QStringLiteral("AuthorNameRole mismatch"));
        }
    }

    // AuthorEmailRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::AuthorEmailRole);
        if (v.toString() != QStringLiteral("alice@example.com")) {
            return TestUtils::fail(errorMessage, QStringLiteral("AuthorEmailRole mismatch"));
        }
    }

    // AuthorDateRole (QDateTime)
    {
        const QVariant v = model.data(idx, CommitHistoryModel::AuthorDateRole);
        if (!v.canConvert<QDateTime>()) {
            return TestUtils::fail(errorMessage, QStringLiteral("AuthorDateRole should return QDateTime"));
        }
    }

    // AuthorDateTextRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::AuthorDateTextRole);
        if (v.toString() != QStringLiteral("2025-01-01 12:00")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("AuthorDateTextRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // DateRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::DateRole);
        if (v.toString() != QStringLiteral("2025-01-01 12:00")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("DateRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // CommitterNameRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::CommitterNameRole);
        if (v.toString() != QStringLiteral("Bob")) {
            return TestUtils::fail(errorMessage, QStringLiteral("CommitterNameRole mismatch"));
        }
    }

    // CommitterEmailRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::CommitterEmailRole);
        if (v.toString() != QStringLiteral("bob@example.com")) {
            return TestUtils::fail(errorMessage, QStringLiteral("CommitterEmailRole mismatch"));
        }
    }

    // CommitterDateRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::CommitterDateRole);
        if (!v.canConvert<QDateTime>()) {
            return TestUtils::fail(errorMessage, QStringLiteral("CommitterDateRole should return QDateTime"));
        }
    }

    // ParentHashesRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::ParentHashesRole);
        const QStringList parents = v.toStringList();
        if (parents.size() != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ParentHashesRole should have 2 entries, got %1").arg(parents.size()));
        }
    }

    // ParentCountRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::ParentCountRole);
        if (v.toInt() != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ParentCountRole should be 2, got %1").arg(v.toInt()));
        }
    }

    // ChangedFilesRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::ChangedFilesRole);
        const QStringList files = v.toStringList();
        if (files.size() != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ChangedFilesRole should have 2 entries, got %1").arg(files.size()));
        }
    }

    // ChangedFileCountRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::ChangedFileCountRole);
        if (v.toInt() != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ChangedFileCountRole should be 2, got %1").arg(v.toInt()));
        }
    }

    // MergeCommitRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::MergeCommitRole);
        if (v.toBool() != true) {
            return TestUtils::fail(errorMessage, QStringLiteral("MergeCommitRole should be true for 2-parent commit"));
        }
    }

    // HasBodyRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::HasBodyRole);
        if (v.toBool() != true) {
            return TestUtils::fail(errorMessage, QStringLiteral("HasBodyRole should be true when body is set"));
        }
    }

    // ValidRole
    {
        const QVariant v = model.data(idx, CommitHistoryModel::ValidRole);
        if (v.toBool() != true) {
            return TestUtils::fail(errorMessage, QStringLiteral("ValidRole should be true for valid commit"));
        }
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - headerData
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelHeaderData(QString* errorMessage) const
{
    CommitHistoryModel model;

    const QVariant hashHeader = model.headerData(CommitHistoryModel::HashColumn,
                                                  Qt::Horizontal, Qt::DisplayRole);
    if (hashHeader.toString() != QStringLiteral("Hash")) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("HashColumn header should be 'Hash', got '%1'").arg(hashHeader.toString()));
    }

    const QVariant msgHeader = model.headerData(CommitHistoryModel::MessageColumn,
                                                 Qt::Horizontal, Qt::DisplayRole);
    if (msgHeader.toString() != QStringLiteral("Message")) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("MessageColumn header should be 'Message', got '%1'").arg(msgHeader.toString()));
    }

    const QVariant authorHeader = model.headerData(CommitHistoryModel::AuthorColumn,
                                                    Qt::Horizontal, Qt::DisplayRole);
    if (authorHeader.toString() != QStringLiteral("Author")) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("AuthorColumn header should be 'Author', got '%1'").arg(authorHeader.toString()));
    }

    const QVariant dateHeader = model.headerData(CommitHistoryModel::DateColumn,
                                                  Qt::Horizontal, Qt::DisplayRole);
    if (dateHeader.toString() != QStringLiteral("Date")) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("DateColumn header should be 'Date', got '%1'").arg(dateHeader.toString()));
    }

    // 越界列
    {
        const QVariant invalidCol = model.headerData(99, Qt::Horizontal, Qt::DisplayRole);
        if (invalidCol.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("headerData for out-of-range column should be invalid"));
        }
    }

    // 垂直方向
    {
        const QVariant vert = model.headerData(0, Qt::Vertical, Qt::DisplayRole);
        if (vert.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("headerData for vertical should be invalid"));
        }
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - roleNames
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelRoleNames(QString* errorMessage) const
{
    CommitHistoryModel model;

    const QHash<int, QByteArray> roles = model.roleNames();

    if (!roles.contains(CommitHistoryModel::HashRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain HashRole"));
    }

    if (!roles.contains(CommitHistoryModel::ShortHashRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain ShortHashRole"));
    }

    if (!roles.contains(CommitHistoryModel::MessageRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain MessageRole"));
    }

    if (!roles.contains(CommitHistoryModel::AuthorRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain AuthorRole"));
    }

    if (!roles.contains(CommitHistoryModel::DateRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain DateRole"));
    }

    if (!roles.contains(CommitHistoryModel::CommitRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain CommitRole"));
    }

    if (!roles.contains(CommitHistoryModel::MergeCommitRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain MergeCommitRole"));
    }

    if (roles.value(CommitHistoryModel::HashRole) != "hash") {
        return TestUtils::fail(errorMessage, QStringLiteral("HashRole name should be 'hash'"));
    }

    if (roles.value(CommitHistoryModel::AuthorRole) != "author") {
        return TestUtils::fail(errorMessage, QStringLiteral("AuthorRole name should be 'author'"));
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - setData
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelSetData(QString* errorMessage) const
{
    CommitHistoryModel model;

    Commit commit(QStringLiteral("abc123"), QStringLiteral("Initial"));
    model.setCommits({commit});

    const QModelIndex idx = model.index(0, 0);

    // 通过 HashRole 修改哈希
    {
        const bool ok = model.setData(idx, QStringLiteral("def456"), CommitHistoryModel::HashRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with HashRole should succeed"));
        }

        const QVariant hash = model.data(idx, CommitHistoryModel::HashRole);
        if (hash.toString() != QStringLiteral("def456")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("HashRole setData not applied: '%1'").arg(hash.toString()));
        }
    }

    // 通过 SummaryRole 修改摘要
    {
        const bool ok = model.setData(idx, QStringLiteral("Updated summary"),
                                       CommitHistoryModel::SummaryRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with SummaryRole should succeed"));
        }

        const QVariant summary = model.data(idx, CommitHistoryModel::SummaryRole);
        if (summary.toString() != QStringLiteral("Updated summary")) {
            return TestUtils::fail(errorMessage, QStringLiteral("SummaryRole setData not applied"));
        }
    }

    // EditRole 等同于 SummaryRole
    {
        const bool ok = model.setData(idx, QStringLiteral("Edit summary"), Qt::EditRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with EditRole should succeed"));
        }
    }

    // 通过 BodyRole 修改正文
    {
        const bool ok = model.setData(idx, QStringLiteral("New body"), CommitHistoryModel::BodyRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with BodyRole should succeed"));
        }

        const QVariant body = model.data(idx, CommitHistoryModel::BodyRole);
        if (body.toString() != QStringLiteral("New body")) {
            return TestUtils::fail(errorMessage, QStringLiteral("BodyRole setData not applied"));
        }
    }

    // 通过 MessageRole 整体设置
    {
        const bool ok = model.setData(idx, QStringLiteral("New summary\n\nNew body text"),
                                       CommitHistoryModel::MessageRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with MessageRole should succeed"));
        }

        const QVariant summary = model.data(idx, CommitHistoryModel::SummaryRole);
        if (summary.toString() != QStringLiteral("New summary")) {
            return TestUtils::fail(errorMessage, QStringLiteral("MessageRole should split summary"));
        }

        const QVariant body = model.data(idx, CommitHistoryModel::BodyRole);
        if (body.toString() != QStringLiteral("New body text")) {
            return TestUtils::fail(errorMessage, QStringLiteral("MessageRole should split body"));
        }
    }

    // 通过 AuthorNameRole 修改作者名
    {
        const bool ok = model.setData(idx, QStringLiteral("Charlie"),
                                       CommitHistoryModel::AuthorNameRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with AuthorNameRole should succeed"));
        }

        const QVariant name = model.data(idx, CommitHistoryModel::AuthorNameRole);
        if (name.toString() != QStringLiteral("Charlie")) {
            return TestUtils::fail(errorMessage, QStringLiteral("AuthorNameRole setData not applied"));
        }
    }

    // 通过 AuthorEmailRole 修改作者邮箱
    {
        const bool ok = model.setData(idx, QStringLiteral("charlie@test.com"),
                                       CommitHistoryModel::AuthorEmailRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with AuthorEmailRole should succeed"));
        }
    }

    // 通过 AuthorDateRole 修改作者日期
    {
        const QDateTime dt(QDate(2026, 1, 1), QTime(0, 0, 0));
        const bool ok = model.setData(idx, dt, CommitHistoryModel::AuthorDateRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with AuthorDateRole should succeed"));
        }
    }

    // 通过 CommitterNameRole 修改提交者名
    {
        const bool ok = model.setData(idx, QStringLiteral("Dave"),
                                       CommitHistoryModel::CommitterNameRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with CommitterNameRole should succeed"));
        }
    }

    // 通过 CommitterEmailRole 修改提交者邮箱
    {
        const bool ok = model.setData(idx, QStringLiteral("dave@test.com"),
                                       CommitHistoryModel::CommitterEmailRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with CommitterEmailRole should succeed"));
        }
    }

    // 通过 CommitterDateRole 修改提交者日期
    {
        const QDateTime dt(QDate(2026, 6, 1), QTime(12, 0, 0));
        const bool ok = model.setData(idx, dt, CommitHistoryModel::CommitterDateRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with CommitterDateRole should succeed"));
        }
    }

    // 通过 ParentHashesRole 设置父提交列表
    {
        const QStringList parents = {QStringLiteral("p1"), QStringLiteral("p2"), QStringLiteral("p3")};
        const bool ok = model.setData(idx, parents, CommitHistoryModel::ParentHashesRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with ParentHashesRole should succeed"));
        }

        const QVariant v = model.data(idx, CommitHistoryModel::ParentCountRole);
        if (v.toInt() != 3) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ParentHashesRole should set 3 parents, got %1").arg(v.toInt()));
        }
    }

    // 通过 ChangedFilesRole 设置变更文件列表
    {
        const QStringList files = {QStringLiteral("a.cpp"), QStringLiteral("b.cpp")};
        const bool ok = model.setData(idx, files, CommitHistoryModel::ChangedFilesRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with ChangedFilesRole should succeed"));
        }

        const QVariant v = model.data(idx, CommitHistoryModel::ChangedFileCountRole);
        if (v.toInt() != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ChangedFilesRole should set 2 files, got %1").arg(v.toInt()));
        }
    }

    // 通过 CommitRole 整体替换
    {
        Commit replacement(QStringLiteral("replaced_hash"), QStringLiteral("Replaced"));
        replacement.setAuthorName(QStringLiteral("Replacer"));

        const QVariant var = QVariant::fromValue(replacement);
        const bool ok = model.setData(idx, var, CommitHistoryModel::CommitRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with CommitRole should succeed"));
        }

        const QVariant hash = model.data(idx, CommitHistoryModel::HashRole);
        if (hash.toString() != QStringLiteral("replaced_hash")) {
            return TestUtils::fail(errorMessage, QStringLiteral("CommitRole replacement not applied"));
        }
    }

    // 无效索引
    {
        const QModelIndex invalidIdx;
        const bool ok = model.setData(invalidIdx, QStringLiteral("x"), CommitHistoryModel::HashRole);
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with invalid index should fail"));
        }
    }

    // 不支持的 role
    {
        const bool ok = model.setData(idx, QStringLiteral("x"), Qt::UserRole + 9999);
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with unsupported role should fail"));
        }
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - flags
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelFlags(QString* errorMessage) const
{
    CommitHistoryModel model;

    Commit commit(QStringLiteral("abc123"), QStringLiteral("Test"));
    model.setCommits({commit});

    const QModelIndex idx = model.index(0, 0);

    const Qt::ItemFlags f = model.flags(idx);
    if (!(f & Qt::ItemIsEnabled)) {
        return TestUtils::fail(errorMessage, QStringLiteral("flags should include ItemIsEnabled"));
    }

    if (!(f & Qt::ItemIsSelectable)) {
        return TestUtils::fail(errorMessage, QStringLiteral("flags should include ItemIsSelectable"));
    }

    if (!(f & Qt::ItemIsEditable)) {
        return TestUtils::fail(errorMessage, QStringLiteral("flags should include ItemIsEditable"));
    }

    // 无效索引
    {
        const QModelIndex invalidIdx;
        if (model.flags(invalidIdx) != Qt::NoItemFlags) {
            return TestUtils::fail(errorMessage, QStringLiteral("flags for invalid index should be NoItemFlags"));
        }
    }

    // 越界行号
    {
        const QModelIndex outOfRange = model.index(99, 0);
        if (model.flags(outOfRange) != Qt::NoItemFlags) {
            return TestUtils::fail(errorMessage, QStringLiteral("flags for out-of-range row should be NoItemFlags"));
        }
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - clear / isEmpty / count
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelClearAndCount(QString* errorMessage) const
{
    CommitHistoryModel model;

    // 初始状态
    if (!model.isEmpty()) {
        return TestUtils::fail(errorMessage, QStringLiteral("new model should be empty"));
    }

    if (model.count() != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("new model count should be 0"));
    }

    // 添加数据
    model.setCommits({
        makeCommit(QStringLiteral("abc123"), QStringLiteral("First")),
        makeCommit(QStringLiteral("def456"), QStringLiteral("Second")),
    });

    if (model.isEmpty()) {
        return TestUtils::fail(errorMessage, QStringLiteral("model with data should not be empty"));
    }

    if (model.count() != 2) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("count should be 2, got %1").arg(model.count()));
    }

    // clear
    model.clear();

    if (!model.isEmpty()) {
        return TestUtils::fail(errorMessage, QStringLiteral("model should be empty after clear"));
    }

    if (model.count() != 0) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("count should be 0 after clear, got %1").arg(model.count()));
    }

    if (model.rowCount() != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("rowCount should be 0 after clear"));
    }

    // 再次 clear
    model.clear();
    if (model.count() != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("double clear should keep count at 0"));
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - commitAt
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelCommitAt(QString* errorMessage) const
{
    CommitHistoryModel model;

    Commit c1(QStringLiteral("abc123"), QStringLiteral("First"));
    Commit c2(QStringLiteral("def456"), QStringLiteral("Second"));

    model.setCommits({c1, c2});

    // 有效行
    {
        const Commit c = model.commitAt(0);
        if (c.hash() != QStringLiteral("abc123")) {
            return TestUtils::fail(errorMessage, QStringLiteral("commitAt(0) hash mismatch"));
        }

        if (c.summary() != QStringLiteral("First")) {
            return TestUtils::fail(errorMessage, QStringLiteral("commitAt(0) summary mismatch"));
        }
    }

    {
        const Commit c = model.commitAt(1);
        if (c.hash() != QStringLiteral("def456")) {
            return TestUtils::fail(errorMessage, QStringLiteral("commitAt(1) hash mismatch"));
        }
    }

    // 越界访问
    {
        const Commit c = model.commitAt(99);
        if (c.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("commitAt out of range should return invalid Commit"));
        }
    }

    {
        const Commit c = model.commitAt(-1);
        if (c.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("commitAt negative should return invalid Commit"));
        }
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - appendCommits
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelAppendCommits(QString* errorMessage) const
{
    CommitHistoryModel model;

    // 先设置初始数据
    model.setCommits({
        makeCommit(QStringLiteral("abc123"), QStringLiteral("First")),
    });

    if (model.rowCount() != 1) {
        return TestUtils::fail(errorMessage, QStringLiteral("initial rowCount should be 1"));
    }

    // 追加提交
    std::vector<Commit> newCommits;
    newCommits.push_back(makeCommit(QStringLiteral("def456"), QStringLiteral("Second")));
    newCommits.push_back(makeCommit(QStringLiteral("ghi789"), QStringLiteral("Third")));

    model.appendCommits(newCommits);

    if (model.rowCount() != 3) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("rowCount after appendCommits should be 3, got %1").arg(model.rowCount()));
    }

    // 验证顺序：第一保持不变，后面追加
    {
        const Commit c = model.commitAt(0);
        if (c.hash() != QStringLiteral("abc123")) {
            return TestUtils::fail(errorMessage, QStringLiteral("first commit should remain unchanged"));
        }
    }

    {
        const Commit c = model.commitAt(1);
        if (c.hash() != QStringLiteral("def456")) {
            return TestUtils::fail(errorMessage, QStringLiteral("appended commit should be at index 1"));
        }
    }

    {
        const Commit c = model.commitAt(2);
        if (c.hash() != QStringLiteral("ghi789")) {
            return TestUtils::fail(errorMessage, QStringLiteral("second appended commit should be at index 2"));
        }
    }

    // 追加空列表不应改变模型
    {
        const int previousCount = model.count();
        model.appendCommits({});
        if (model.count() != previousCount) {
            return TestUtils::fail(errorMessage, QStringLiteral("appendCommits with empty list should not change count"));
        }
    }

    // 追加含无效 Commit 的列表（只有有效的才会被添加）
    {
        const int previousCount = model.count();
        std::vector<Commit> mixed;
        mixed.push_back(makeCommit(QStringLiteral("valid1"), QStringLiteral("Valid")));
        mixed.push_back(Commit()); // 无效
        mixed.push_back(makeCommit(QStringLiteral("valid2"), QStringLiteral("Also valid")));

        model.appendCommits(mixed);

        if (model.count() != previousCount + 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("appendCommits should skip invalid commits, count should be %1, got %2")
                            .arg(previousCount + 2).arg(model.count()));
        }
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - addCommit / updateCommit / upsertCommit
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelAddUpdateUpsert(QString* errorMessage) const
{
    CommitHistoryModel model;

    model.setCommits({
        makeCommit(QStringLiteral("abc123"), QStringLiteral("First")),
        makeCommit(QStringLiteral("def456"), QStringLiteral("Second")),
    });

    // addCommit 新增
    {
        Commit c(QStringLiteral("ghi789"), QStringLiteral("Third"));
        model.addCommit(c);

        if (model.count() != 3) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("count after addCommit should be 3, got %1").arg(model.count()));
        }
    }

    // addCommit 重复哈希则更新
    {
        Commit c(QStringLiteral("abc123"), QStringLiteral("First - Updated"));
        model.addCommit(c);

        if (model.count() != 3) {
            return TestUtils::fail(errorMessage, QStringLiteral("count should stay 3 after update via addCommit"));
        }

        const Commit retrieved = model.commitAt(0);
        if (retrieved.summary() != QStringLiteral("First - Updated")) {
            return TestUtils::fail(errorMessage, QStringLiteral("addCommit should update existing by hash"));
        }
    }

    // addCommit 无效 Commit 被忽略
    {
        const int previousCount = model.count();
        model.addCommit(Commit()); // 无效
        if (model.count() != previousCount) {
            return TestUtils::fail(errorMessage, QStringLiteral("addCommit with invalid Commit should be ignored"));
        }
    }

    // updateCommit 成功
    {
        Commit c(QStringLiteral("def456"), QStringLiteral("Second - Updated"));
        const bool ok = model.updateCommit(c);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("updateCommit should return true for existing hash"));
        }

        const Commit retrieved = model.commitAt(1);
        if (retrieved.summary() != QStringLiteral("Second - Updated")) {
            return TestUtils::fail(errorMessage, QStringLiteral("updateCommit did not apply changes"));
        }
    }

    // updateCommit 失败（哈希不存在）
    {
        Commit c(QStringLiteral("nonexistent"), QStringLiteral("Nope"));
        const bool ok = model.updateCommit(c);
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("updateCommit should return false for nonexistent hash"));
        }
    }

    // upsertCommit 更新已有哈希
    {
        Commit c(QStringLiteral("ghi789"), QStringLiteral("Third - Upserted"));
        const bool ok = model.upsertCommit(c);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("upsertCommit should return true when updating existing"));
        }
    }

    // upsertCommit 新增不存在的哈希
    {
        Commit c(QStringLiteral("new_one"), QStringLiteral("New One"));
        const int previousCount = model.count();
        const bool ok = model.upsertCommit(c);
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("upsertCommit should return false when inserting new"));
        }

        if (model.count() != previousCount + 1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("upsertCommit should have inserted new: count %1, expected %2")
                            .arg(model.count()).arg(previousCount + 1));
        }
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - removeCommitAt / removeCommit
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelRemove(QString* errorMessage) const
{
    CommitHistoryModel model;

    model.setCommits({
        makeCommit(QStringLiteral("abc123"), QStringLiteral("First")),
        makeCommit(QStringLiteral("def456"), QStringLiteral("Second")),
        makeCommit(QStringLiteral("ghi789"), QStringLiteral("Third")),
    });

    // removeCommitAt 成功
    {
        const bool ok = model.removeCommitAt(1);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("removeCommitAt(1) should succeed"));
        }

        if (model.count() != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("count after remove should be 2, got %1").arg(model.count()));
        }

        // 验证剩余元素顺序
        if (model.commitAt(0).hash() != QStringLiteral("abc123")) {
            return TestUtils::fail(errorMessage, QStringLiteral("first element should remain"));
        }

        if (model.commitAt(1).hash() != QStringLiteral("ghi789")) {
            return TestUtils::fail(errorMessage, QStringLiteral("third element should shift to index 1"));
        }
    }

    // removeCommitAt 失败（越界）
    {
        const bool ok = model.removeCommitAt(99);
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("removeCommitAt out of range should fail"));
        }

        const bool okNeg = model.removeCommitAt(-1);
        if (okNeg) {
            return TestUtils::fail(errorMessage, QStringLiteral("removeCommitAt negative should fail"));
        }
    }

    // removeCommit 成功
    {
        const bool ok = model.removeCommit(QStringLiteral("abc123"));
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("removeCommit for abc123 should succeed"));
        }

        if (model.count() != 1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("count should be 1 after removing abc123, got %1").arg(model.count()));
        }
    }

    // removeCommit 失败（哈希不存在）
    {
        const bool ok = model.removeCommit(QStringLiteral("nonexistent"));
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("removeCommit for nonexistent hash should fail"));
        }
    }

    // removeCommit 支持短哈希匹配
    {
        model.setCommits({
            makeCommit(QStringLiteral("abcdef123456"), QStringLiteral("Test")),
        });

        const bool ok = model.removeCommit(QStringLiteral("abcdef1"));
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("removeCommit by short hash should succeed"));
        }

        if (model.count() != 0) {
            return TestUtils::fail(errorMessage, QStringLiteral("commit should be removed by short hash match"));
        }
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - indexOfHash / containsHash / indexForHash / commitForHash
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelHashLookup(QString* errorMessage) const
{
    CommitHistoryModel model;

    model.setCommits({
        makeCommit(QStringLiteral("abc123def456"), QStringLiteral("First")),
        makeCommit(QStringLiteral("789abc012def"), QStringLiteral("Second")),
        makeCommit(QStringLiteral("fedcba987654"), QStringLiteral("Third")),
    });

    // indexOfHash 完整哈希
    {
        const int row = model.indexOfHash(QStringLiteral("abc123def456"));
        if (row != 0) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("indexOfHash full hash should be 0, got %1").arg(row));
        }
    }

    // indexOfHash 短哈希
    {
        const int row = model.indexOfHash(QStringLiteral("789abc"));
        if (row != 1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("indexOfHash short hash should match: expected 1, got %1").arg(row));
        }
    }

    // indexOfHash 大小写不敏感
    {
        const int row = model.indexOfHash(QStringLiteral("FEDCBA"));
        if (row != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("indexOfHash should be case-insensitive: expected 2, got %1").arg(row));
        }
    }

    // indexOfHash 不存在
    {
        const int row = model.indexOfHash(QStringLiteral("zzzzzz"));
        if (row != -1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("indexOfHash for nonexistent hash should return -1"));
        }
    }

    // indexOfHash 空哈希
    {
        const int row = model.indexOfHash(QString());
        if (row != -1) {
            return TestUtils::fail(errorMessage, QStringLiteral("indexOfHash for empty string should return -1"));
        }
    }

    // containsHash
    {
        if (!model.containsHash(QStringLiteral("abc123"))) {
            return TestUtils::fail(errorMessage, QStringLiteral("containsHash should return true for existing hash"));
        }

        if (model.containsHash(QStringLiteral("zzzzzz"))) {
            return TestUtils::fail(errorMessage, QStringLiteral("containsHash should return false for nonexistent hash"));
        }
    }

    // indexForHash
    {
        const QModelIndex idx = model.indexForHash(QStringLiteral("789abc"));
        if (!idx.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("indexForHash should return valid index"));
        }

        if (idx.row() != 1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("indexForHash wrong row: %1").arg(idx.row()));
        }
    }

    {
        const QModelIndex idx = model.indexForHash(QStringLiteral("nonexistent"));
        if (idx.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("indexForHash for nonexistent hash should be invalid"));
        }
    }

    // commitForHash
    {
        const Commit c = model.commitForHash(QStringLiteral("abc123def456"));
        if (!c.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("commitForHash should return valid Commit"));
        }

        if (c.summary() != QStringLiteral("First")) {
            return TestUtils::fail(errorMessage, QStringLiteral("commitForHash returned wrong Commit"));
        }
    }

    {
        const Commit c = model.commitForHash(QStringLiteral("nonexistent"));
        if (c.isValid()) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("commitForHash for nonexistent hash should return invalid Commit"));
        }
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - mergeCommits / mergeCommitCount
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelMergeCommits(QString* errorMessage) const
{
    CommitHistoryModel model;

    Commit normalCommit(QStringLiteral("abc123"), QStringLiteral("Normal commit"));
    normalCommit.addParentHash(QStringLiteral("parent1"));

    Commit mergeCommit(QStringLiteral("def456"), QStringLiteral("Merge branch"));
    mergeCommit.addParentHash(QStringLiteral("parent1"));
    mergeCommit.addParentHash(QStringLiteral("parent2"));

    Commit anotherMerge(QStringLiteral("ghi789"), QStringLiteral("Another merge"));
    anotherMerge.addParentHash(QStringLiteral("a"));
    anotherMerge.addParentHash(QStringLiteral("b"));
    anotherMerge.addParentHash(QStringLiteral("c")); // 3 个父提交

    model.setCommits({normalCommit, mergeCommit, anotherMerge});

    // mergeCommits
    {
        const std::vector<Commit> merges = model.mergeCommits();
        if (merges.size() != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("mergeCommits should return 2 items, got %1").arg(merges.size()));
        }
    }

    // mergeCommitCount
    {
        if (model.mergeCommitCount() != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("mergeCommitCount should be 2, got %1").arg(model.mergeCommitCount()));
        }
    }

    // 没有合并提交的情况
    {
        CommitHistoryModel emptyModel;
        emptyModel.setCommits({
            makeCommit(QStringLiteral("single1"), QStringLiteral("Single")),
        });

        if (emptyModel.mergeCommitCount() != 0) {
            return TestUtils::fail(errorMessage, QStringLiteral("mergeCommitCount should be 0 when no merge commits"));
        }

        const std::vector<Commit> merges = emptyModel.mergeCommits();
        if (!merges.empty()) {
            return TestUtils::fail(errorMessage, QStringLiteral("mergeCommits should be empty when no merge commits"));
        }
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - commitsTouchingFile
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelCommitsTouchingFile(QString* errorMessage) const
{
    CommitHistoryModel model;

    Commit c1(QStringLiteral("aaa111"), QStringLiteral("Commit 1"));
    c1.addChangedFile(QStringLiteral("src/main.cpp"));
    c1.addChangedFile(QStringLiteral("README.md"));

    Commit c2(QStringLiteral("bbb222"), QStringLiteral("Commit 2"));
    c2.addChangedFile(QStringLiteral("src/domain/commit.cpp"));

    Commit c3(QStringLiteral("ccc333"), QStringLiteral("Commit 3"));
    c3.addChangedFile(QStringLiteral("src/main.cpp"));
    c3.addChangedFile(QStringLiteral("test/test.cpp"));

    model.setCommits({c1, c2, c3});

    // 查找接触 main.cpp 的提交
    {
        const std::vector<Commit> result = model.commitsTouchingFile(QStringLiteral("src/main.cpp"));
        if (result.size() != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("commitsTouchingFile for main.cpp should return 2, got %1")
                            .arg(result.size()));
        }

        if (result[0].hash() != QStringLiteral("aaa111")) {
            return TestUtils::fail(errorMessage, QStringLiteral("first touching commit should be aaa111"));
        }

        if (result[1].hash() != QStringLiteral("ccc333")) {
            return TestUtils::fail(errorMessage, QStringLiteral("second touching commit should be ccc333"));
        }
    }

    // 查找接触 README.md 的提交
    {
        const std::vector<Commit> result = model.commitsTouchingFile(QStringLiteral("README.md"));
        if (result.size() != 1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("commitsTouchingFile for README.md should return 1, got %1")
                            .arg(result.size()));
        }
    }

    // 查找不存在的文件路径
    {
        const std::vector<Commit> result = model.commitsTouchingFile(QStringLiteral("nonexistent.cpp"));
        if (!result.empty()) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("commitsTouchingFile for nonexistent file should return empty"));
        }
    }

    // 空路径
    {
        const std::vector<Commit> result = model.commitsTouchingFile(QString());
        if (!result.empty()) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("commitsTouchingFile for empty path should return empty"));
        }
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - latestCommit
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelLatestCommit(QString* errorMessage) const
{
    CommitHistoryModel model;

    // 空模型
    {
        const Commit latest = model.latestCommit();
        if (latest.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("latestCommit on empty model should return invalid Commit"));
        }
    }

    // 有提交的模型：第一个提交是最新的
    model.setCommits({
        makeCommit(QStringLiteral("latest_hash"), QStringLiteral("Latest commit")),
        makeCommit(QStringLiteral("old_hash"), QStringLiteral("Old commit")),
    });

    {
        const Commit latest = model.latestCommit();
        if (!latest.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("latestCommit should return valid Commit"));
        }

        if (latest.hash() != QStringLiteral("latest_hash")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("latestCommit should return first commit (latest_hash), got '%1'")
                            .arg(latest.hash()));
        }
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - setCommits 过滤无效和去重
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelSetCommitsFiltersInvalid(QString* errorMessage) const
{
    CommitHistoryModel model;

    std::vector<Commit> commits;
    commits.push_back(makeCommit(QStringLiteral("valid1"), QStringLiteral("Valid 1")));
    commits.push_back(Commit()); // 无效
    commits.push_back(makeCommit(QStringLiteral("valid2"), QStringLiteral("Valid 2")));

    model.setCommits(commits);

    if (model.count() != 2) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("setCommits should filter invalid commits: count should be 2, got %1")
                        .arg(model.count()));
    }

    // 重复哈希去重
    std::vector<Commit> withDups;
    withDups.push_back(makeCommit(QStringLiteral("hash1"), QStringLiteral("First")));
    withDups.push_back(makeCommit(QStringLiteral("hash2"), QStringLiteral("Second")));
    withDups.push_back(makeCommit(QStringLiteral("hash1"), QStringLiteral("First - Updated")));

    model.setCommits(withDups);

    if (model.count() != 2) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("setCommits should deduplicate by hash: count should be 2, got %1")
                        .arg(model.count()));
    }

    // hash1 应保留后者（First - Updated）
    const Commit c = model.commitForHash(QStringLiteral("hash1"));
    if (c.summary() != QStringLiteral("First - Updated")) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("deduplication should keep last value, got '%1'").arg(c.summary()));
    }

    return true;
}

// ============================================================================
// CommitHistoryModel - commits() getter
// ============================================================================

bool CommitHistoryModelTest::commitHistoryModelCommitsGetter(QString* errorMessage) const
{
    CommitHistoryModel model;

    std::vector<Commit> input;
    input.push_back(makeCommit(QStringLiteral("abc123"), QStringLiteral("First")));
    input.push_back(makeCommit(QStringLiteral("def456"), QStringLiteral("Second")));

    model.setCommits(input);

    const std::vector<Commit> output = model.commits();

    if (output.size() != 2) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("commits() should return 2 items, got %1").arg(output.size()));
    }

    if (output[0].hash() != QStringLiteral("abc123")) {
        return TestUtils::fail(errorMessage, QStringLiteral("commits() first item mismatch"));
    }

    if (output[1].hash() != QStringLiteral("def456")) {
        return TestUtils::fail(errorMessage, QStringLiteral("commits() second item mismatch"));
    }

    return true;
}
