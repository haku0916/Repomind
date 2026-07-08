#include "diffparsetest.h"

#include "domain/branch.h"
#include "domain/commit.h"
#include "domain/diff.h"
#include "domain/filechange.h"
#include "domain/gittypes.h"

namespace {

// 将 FileChange::Status 枚举值转换为便于断言输出的字符串
QString statusLabel(FileChange::Status s)
{
    return GitTypes::toString(s);
}

// 将 GitTypes::DiffLineType 枚举值转换为便于断言输出的字符串
QString diffTypeLabel(GitTypes::DiffLineType t)
{
    return GitTypes::toString(t);
}

// 将 GitTypes::BranchType 枚举值转换为便于断言输出的字符串
QString branchTypeLabel(GitTypes::BranchType t)
{
    return GitTypes::toString(t);
}

} // anonymous namespace

DiffParseTest::DiffParseTest() = default;

// ============================================================================
// runAll
// ============================================================================

bool DiffParseTest::runAll(QString* errorMessage)
{
    if (!fileChangeStatusFromPorcelain(errorMessage)) {
        return false;
    }

    if (!fileChangeStatusGettersAndSetters(errorMessage)) {
        return false;
    }

    if (!fileChangeEquality(errorMessage)) {
        return false;
    }

    if (!commitBasicInfoPersistence(errorMessage)) {
        return false;
    }

    if (!commitMessageParsing(errorMessage)) {
        return false;
    }

    if (!commitAuthorInfoPersistence(errorMessage)) {
        return false;
    }

    if (!branchCurrentFlagCorrectness(errorMessage)) {
        return false;
    }

    if (!branchDefaultNotCurrent(errorMessage)) {
        return false;
    }

    if (!diffLineTypeRepresentation(errorMessage)) {
        return false;
    }

    if (!diffLineTypeFromLine(errorMessage)) {
        return false;
    }

    if (!diffLineDisplayPrefix(errorMessage)) {
        return false;
    }

    return true;
}

// ============================================================================
// FileChange 状态测试
// ============================================================================

bool DiffParseTest::fileChangeStatusFromPorcelain(QString* errorMessage) const
{
    // 覆盖典型的 porcelain 状态码，确保解析出的 Status 符合预期。
    // 使用 GitTypes::fileStatusFromPorcelain 自由函数进行解析。

    struct Case {
        QString porcelainCode;
        FileChange::Status expectedStatus;
    };

    const QList<Case> cases = {
        { QStringLiteral(" M"), FileChange::Status::Modified     },
        { QStringLiteral("M "), FileChange::Status::Modified     },
        { QStringLiteral(" A"), FileChange::Status::Added        },
        { QStringLiteral("A "), FileChange::Status::Added        },
        { QStringLiteral(" D"), FileChange::Status::Deleted      },
        { QStringLiteral("D "), FileChange::Status::Deleted      },
        { QStringLiteral("R "), FileChange::Status::Renamed      },
        { QStringLiteral(" R"), FileChange::Status::Renamed      },
        { QStringLiteral("C "), FileChange::Status::Copied       },
        { QStringLiteral("T "), FileChange::Status::TypeChanged  },
        { QStringLiteral("??"), FileChange::Status::Untracked    },
        { QStringLiteral("!!"), FileChange::Status::Ignored      },
        { QStringLiteral("UU"), FileChange::Status::Conflicted   },
        { QStringLiteral("AA"), FileChange::Status::Conflicted   },
        { QStringLiteral("DD"), FileChange::Status::Conflicted   },
        { QStringLiteral("AU"), FileChange::Status::Conflicted   },
        { QStringLiteral("UA"), FileChange::Status::Conflicted   },
        { QStringLiteral("DU"), FileChange::Status::Conflicted   },
        { QStringLiteral("UD"), FileChange::Status::Conflicted   },
    };

    for (const Case& c : cases) {
        const FileChange::Status actual = GitTypes::fileStatusFromPorcelain(c.porcelainCode);

        if (actual != c.expectedStatus) {
            return fail(errorMessage,
                        QStringLiteral("fileStatusFromPorcelain(\"%1\") returned %2, expected %3")
                            .arg(c.porcelainCode, statusLabel(actual), statusLabel(c.expectedStatus)));
        }
    }

    return true;
}

bool DiffParseTest::fileChangeStatusGettersAndSetters(QString* errorMessage) const
{
    // 验证 FileChange 各个 setter/getter 通道以及便捷判断方法。

    // 1) 默认构造状态
    {
        FileChange fc;
        if (fc.status() != FileChange::Status::Unknown) {
            return fail(errorMessage,
                        QStringLiteral("default-constructed FileChange should have Status::Unknown, got %1")
                            .arg(statusLabel(fc.status())));
        }

        if (fc.stageState() != FileChange::StageState::Unknown) {
            return fail(errorMessage,
                        QStringLiteral("default-constructed FileChange should have StageState::Unknown"));
        }

        if (fc.isValid()) {
            return fail(errorMessage,
                        QStringLiteral("default-constructed FileChange without path should not be valid"));
        }
    }

    // 2) 通过构造函数设置路径与状态
    {
        FileChange fc(QStringLiteral("src/main.cpp"), FileChange::Status::Modified);

        if (!fc.isValid()) {
            return fail(errorMessage,
                        QStringLiteral("FileChange with a path should be valid"));
        }

        if (fc.path() != QStringLiteral("src/main.cpp")) {
            return fail(errorMessage,
                        QStringLiteral("FileChange path mismatch: %1").arg(fc.path()));
        }

        if (fc.status() != FileChange::Status::Modified) {
            return fail(errorMessage,
                        QStringLiteral("FileChange status mismatch"));
        }
    }

    // 3) setter / getter
    {
        FileChange fc;
        fc.setPath(QStringLiteral("README.md"));
        fc.setStatus(FileChange::Status::Added);
        fc.setStageState(FileChange::StageState::Staged);
        fc.setOldPath(QStringLiteral("old_README.md"));
        fc.setIndexStatus(QStringLiteral("M"));
        fc.setWorktreeStatus(QStringLiteral(" "));

        if (fc.path() != QStringLiteral("README.md")) {
            return fail(errorMessage, QStringLiteral("setPath failed"));
        }

        if (fc.status() != FileChange::Status::Added) {
            return fail(errorMessage, QStringLiteral("setStatus failed"));
        }

        if (!fc.isStaged()) {
            return fail(errorMessage,
                        QStringLiteral("FileChange with StageState::Staged should report isStaged() == true"));
        }

        if (fc.isUnstaged()) {
            return fail(errorMessage,
                        QStringLiteral("isUnstaged() should be false when StageState is Staged"));
        }

        if (fc.oldPath() != QStringLiteral("old_README.md")) {
            return fail(errorMessage, QStringLiteral("setOldPath failed"));
        }

        if (fc.indexStatus() != QStringLiteral("M")) {
            return fail(errorMessage, QStringLiteral("setIndexStatus failed"));
        }

        // setWorktreeStatus 内部调用 trimmed().left(1)，空格会被裁剪为空字符串
        if (!fc.worktreeStatus().isEmpty()) {
            return fail(errorMessage,
                        QStringLiteral("worktreeStatus with space should be trimmed to empty: '%1'")
                            .arg(fc.worktreeStatus()));
        }

        // porcelainCode 在 worktreeStatus 为空时会回退到空格占位符
        if (fc.porcelainCode() != QStringLiteral("M ")) {
            return fail(errorMessage,
                        QStringLiteral("porcelainCode mismatch: %1").arg(fc.porcelainCode()));
        }
    }

    // 4) 便捷判断方法
    {
        FileChange deleted(QStringLiteral("gone.cpp"), FileChange::Status::Deleted);
        if (!deleted.isDeleted()) {
            return fail(errorMessage,
                        QStringLiteral("FileChange with Deleted status should report isDeleted() == true"));
        }
    }

    {
        FileChange renamed(QStringLiteral("new.cpp"), FileChange::Status::Renamed);
        renamed.setOldPath(QStringLiteral("old.cpp"));

        if (!renamed.isRenamed()) {
            return fail(errorMessage,
                        QStringLiteral("FileChange with Renamed status should report isRenamed() == true"));
        }

        if (!renamed.hasOldPath()) {
            return fail(errorMessage,
                        QStringLiteral("Renamed FileChange with an old path should report hasOldPath()"));
        }

        const QString display = renamed.displayPath();
        if (!display.contains(QStringLiteral("old.cpp")) || !display.contains(QStringLiteral("new.cpp"))) {
            return fail(errorMessage,
                        QStringLiteral("displayPath for renamed file unexpected: %1").arg(display));
        }
    }

    {
        FileChange untracked(QStringLiteral("temp.bin"), FileChange::Status::Untracked);
        if (!untracked.isUntracked()) {
            return fail(errorMessage,
                        QStringLiteral("FileChange with Untracked status should report isUntracked() == true"));
        }
    }

    {
        FileChange conflict(QStringLiteral("conflict.txt"), FileChange::Status::Conflicted);
        if (!conflict.isConflict()) {
            return fail(errorMessage,
                        QStringLiteral("FileChange with Conflicted status should report isConflict() == true"));
        }
    }

    // 5) 部分暂存
    {
        FileChange fc(QStringLiteral("file.txt"), FileChange::Status::Modified,
                      FileChange::StageState::PartiallyStaged);

        if (!fc.isPartiallyStaged()) {
            return fail(errorMessage,
                        QStringLiteral("FileChange with PartiallyStaged should report isPartiallyStaged() == true"));
        }
    }

    // 6) statusText 和 stageStateText
    {
        FileChange fc(QStringLiteral("main.cpp"), FileChange::Status::Added);
        if (fc.statusText() != QStringLiteral("Added")) {
            return fail(errorMessage,
                        QStringLiteral("statusText should return 'Added', got '%1'").arg(fc.statusText()));
        }

        fc.setStageState(FileChange::StageState::Staged);
        if (fc.stageStateText() != QStringLiteral("Staged")) {
            return fail(errorMessage,
                        QStringLiteral("stageStateText should return 'Staged', got '%1'").arg(fc.stageStateText()));
        }
    }

    // 7) isConflict 通过 StageState::Conflict 触发
    {
        FileChange fc(QStringLiteral("merge.cpp"), FileChange::Status::Modified,
                      FileChange::StageState::Conflict);
        if (!fc.isConflict()) {
            return fail(errorMessage,
                        QStringLiteral("FileChange with StageState::Conflict should report isConflict() == true"));
        }
    }

    return true;
}

bool DiffParseTest::fileChangeEquality(QString* errorMessage) const
{
    // 验证 operator== 和 operator!= 的行为。

    const FileChange a(QStringLiteral("a.cpp"), FileChange::Status::Modified);
    const FileChange b(QStringLiteral("a.cpp"), FileChange::Status::Modified);
    const FileChange c(QStringLiteral("b.cpp"), FileChange::Status::Added);

    if (!(a == b)) {
        return fail(errorMessage,
                    QStringLiteral("Two FileChange objects with same path/status/stageState should be equal"));
    }

    if (a != b) {
        return fail(errorMessage,
                    QStringLiteral("operator!= should return false for equal objects"));
    }

    if (a == c) {
        return fail(errorMessage,
                    QStringLiteral("FileChange objects with different paths should not be equal"));
    }

    if (!(a != c)) {
        return fail(errorMessage,
                    QStringLiteral("operator!= should return true for different objects"));
    }

    // 验证不同 oldPath 也会导致不相等
    {
        FileChange d(QStringLiteral("a.cpp"), FileChange::Status::Modified);
        d.setOldPath(QStringLiteral("old_a.cpp"));
        if (a == d) {
            return fail(errorMessage,
                        QStringLiteral("FileChange objects with different oldPath should not be equal"));
        }
    }

    // 验证不同 stageState 也会导致不相等
    {
        FileChange e(QStringLiteral("a.cpp"), FileChange::Status::Modified);
        e.setStageState(FileChange::StageState::Staged);
        if (a == e) {
            return fail(errorMessage,
                        QStringLiteral("FileChange objects with different stageState should not be equal"));
        }
    }

    return true;
}

// ============================================================================
// Commit 信息保存测试
// ============================================================================

bool DiffParseTest::commitBasicInfoPersistence(QString* errorMessage) const
{
    // 验证 Commit 的 hash / summary / body / parentHashes / changedFiles 等基本字段
    // 能否正确保存并在读取时保持一致。

    Commit commit;

    // 设置 hash 与 shortHash
    commit.setHash(QStringLiteral("a1b2c3d4e5f6a7b8c9d0e1f2a3b4c5d6e7f8a9b0"));
    if (commit.hash() != QStringLiteral("a1b2c3d4e5f6a7b8c9d0e1f2a3b4c5d6e7f8a9b0")) {
        return fail(errorMessage, QStringLiteral("commit hash not preserved"));
    }

    if (commit.shortHash() != QStringLiteral("a1b2c3d")) {
        return fail(errorMessage,
                    QStringLiteral("shortHash() returned %1, expected a1b2c3d").arg(commit.shortHash()));
    }

    if (commit.shortHash(10) != QStringLiteral("a1b2c3d4e5")) {
        return fail(errorMessage,
                    QStringLiteral("shortHash(10) returned %1, expected a1b2c3d4e5").arg(commit.shortHash(10)));
    }

    if (!commit.isValid()) {
        return fail(errorMessage, QStringLiteral("Commit with a hash should be valid"));
    }

    // 设置 summary 与 body
    commit.setSummary(QStringLiteral("Fix null-pointer dereference"));
    if (commit.summary() != QStringLiteral("Fix null-pointer dereference")) {
        return fail(errorMessage, QStringLiteral("commit summary not preserved"));
    }

    commit.setBody(QStringLiteral("When the input list is empty, the iterator was dereferenced.\n"
                                  "Added an early return to guard against this case."));
    if (commit.body().isEmpty()) {
        return fail(errorMessage, QStringLiteral("commit body should not be empty after setBody"));
    }

    // message() 应同时包含 summary 和 body
    const QString msg = commit.message();
    if (!msg.startsWith(QStringLiteral("Fix null-pointer dereference"))) {
        return fail(errorMessage,
                    QStringLiteral("commit message() should start with summary"));
    }

    if (!msg.contains(QStringLiteral("early return"))) {
        return fail(errorMessage,
                    QStringLiteral("commit message() should contain body text"));
    }

    // parentHashes
    commit.addParentHash(QStringLiteral("deadbeef"));
    commit.addParentHash(QStringLiteral("cafebabe"));

    if (commit.parentHashes().size() != 2) {
        return fail(errorMessage,
                    QStringLiteral("parentHashes should contain 2 entries"));
    }

    if (!commit.isMergeCommit()) {
        return fail(errorMessage,
                    QStringLiteral("Commit with 2 parents should be a merge commit"));
    }

    // 去重测试
    commit.addParentHash(QStringLiteral("deadbeef"));
    if (commit.parentHashes().size() != 2) {
        return fail(errorMessage,
                    QStringLiteral("parentHashes should not contain duplicates"));
    }

    // changedFiles
    commit.addChangedFile(QStringLiteral("src/main.cpp"));
    commit.addChangedFile(QStringLiteral("src/domain/commit.cpp"));

    if (commit.changedFiles().size() != 2) {
        return fail(errorMessage,
                    QStringLiteral("changedFiles should contain 2 entries"));
    }

    // 去重测试
    commit.addChangedFile(QStringLiteral("src/main.cpp"));
    if (commit.changedFiles().size() != 2) {
        return fail(errorMessage,
                    QStringLiteral("changedFiles should not contain duplicates"));
    }

    // displayTitle
    if (commit.displayTitle() != QStringLiteral("Fix null-pointer dereference")) {
        return fail(errorMessage,
                    QStringLiteral("displayTitle should return summary when set"));
    }

    // 没有 summary 时回退到 shortHash
    Commit hashOnly(QStringLiteral("abcdef123456"));
    if (hashOnly.displayTitle() != QStringLiteral("abcdef1")) {
        return fail(errorMessage,
                    QStringLiteral("displayTitle without summary should return shortHash"));
    }

    // operator== （仅基于 hash 比较）
    Commit same(QStringLiteral("a1b2c3d4e5f6a7b8c9d0e1f2a3b4c5d6e7f8a9b0"));
    if (!(commit == same)) {
        return fail(errorMessage,
                    QStringLiteral("Commits with same hash should be equal"));
    }

    Commit different(QStringLiteral("zzzzzzzz"));
    if (commit == different) {
        return fail(errorMessage,
                    QStringLiteral("Commits with different hash should not be equal"));
    }

    // 验证空 hash 的 Commit 无效
    Commit emptyCommit;
    if (emptyCommit.isValid()) {
        return fail(errorMessage,
                    QStringLiteral("Commit without hash should not be valid"));
    }

    // 验证单亲提交不是 merge commit
    Commit singleParent;
    singleParent.setHash(QStringLiteral("abc123"));
    singleParent.addParentHash(QStringLiteral("parent1"));
    if (singleParent.isMergeCommit()) {
        return fail(errorMessage,
                    QStringLiteral("Commit with 1 parent should not be a merge commit"));
    }

    // 验证 setParentHashes 替换整个列表
    Commit replaceParents;
    replaceParents.setHash(QStringLiteral("test123"));
    replaceParents.addParentHash(QStringLiteral("old1"));
    replaceParents.setParentHashes(QStringList() << QStringLiteral("new1") << QStringLiteral("new2"));
    if (replaceParents.parentHashes().size() != 2) {
        return fail(errorMessage,
                    QStringLiteral("setParentHashes should replace all existing parents"));
    }

    // 验证 setChangedFiles 替换整个列表
    Commit replaceFiles;
    replaceFiles.setHash(QStringLiteral("test456"));
    replaceFiles.addChangedFile(QStringLiteral("old.cpp"));
    replaceFiles.setChangedFiles(QStringList() << QStringLiteral("a.cpp") << QStringLiteral("b.cpp"));
    if (replaceFiles.changedFiles().size() != 2) {
        return fail(errorMessage,
                    QStringLiteral("setChangedFiles should replace all existing files"));
    }

    return true;
}

bool DiffParseTest::commitMessageParsing(QString* errorMessage) const
{
    // 验证 setMessage 是否正确将 message 拆分为 summary 和 body。

    {
        Commit commit;
        commit.setMessage(QStringLiteral("Single line message"));

        if (commit.summary() != QStringLiteral("Single line message")) {
            return fail(errorMessage,
                        QStringLiteral("setMessage: summary mismatch for single-line message"));
        }

        if (!commit.body().isEmpty()) {
            return fail(errorMessage,
                        QStringLiteral("setMessage: body should be empty for single-line message"));
        }

        if (!commit.hasBody()) {
            // 对于单行消息，hasBody() 应为 false（因为分隔后 body 为空）
            // 此行为由 bodyFromMessage 决定：不含换行符的消息返回空 body
        }
    }

    {
        Commit commit;
        const QString multiLine = QStringLiteral(
            "Add user authentication module\n"
            "\n"
            "This implements OAuth2 login flow with GitHub as the provider.\n"
            "Token refresh is handled automatically.");

        commit.setMessage(multiLine);

        if (commit.summary() != QStringLiteral("Add user authentication module")) {
            return fail(errorMessage,
                        QStringLiteral("setMessage: summary mismatch for multi-line message: %1")
                            .arg(commit.summary()));
        }

        if (!commit.body().startsWith(QStringLiteral("This implements OAuth2"))) {
            return fail(errorMessage,
                        QStringLiteral("setMessage: body mismatch for multi-line message: %1")
                            .arg(commit.body()));
        }

        if (!commit.hasBody()) {
            return fail(errorMessage,
                        QStringLiteral("hasBody() should be true when body is non-empty"));
        }
    }

    // message() 方法在只有 summary 时的行为
    {
        Commit commit(QStringLiteral("abc123"), QStringLiteral("Fix bug"));
        const QString msg = commit.message();
        if (msg != QStringLiteral("Fix bug")) {
            return fail(errorMessage,
                        QStringLiteral("message() with only summary should return summary: %1").arg(msg));
        }
    }

    // message() 方法在只有 body 时的行为（无 summary）
    {
        Commit commit;
        commit.setBody(QStringLiteral("Body only"));
        const QString msg = commit.message();
        if (msg != QStringLiteral("Body only")) {
            return fail(errorMessage,
                        QStringLiteral("message() with only body should return body: %1").arg(msg));
        }
    }

    // summaryFromMessage / bodyFromMessage 静态方法
    {
        const QString summary = Commit::summaryFromMessage(
            QStringLiteral("Hotfix: crash on exit\n\nDetails here."));
        if (summary != QStringLiteral("Hotfix: crash on exit")) {
            return fail(errorMessage,
                        QStringLiteral("summaryFromMessage returned unexpected value: %1").arg(summary));
        }

        const QString body = Commit::bodyFromMessage(
            QStringLiteral("Hotfix: crash on exit\n\nDetails here."));
        if (body != QStringLiteral("Details here.")) {
            return fail(errorMessage,
                        QStringLiteral("bodyFromMessage returned unexpected value: %1").arg(body));
        }
    }

    // 空消息的 summaryFromMessage 和 bodyFromMessage
    {
        const QString emptySummary = Commit::summaryFromMessage(QString());
        if (!emptySummary.isEmpty()) {
            return fail(errorMessage,
                        QStringLiteral("summaryFromMessage for empty string should be empty"));
        }

        const QString emptyBody = Commit::bodyFromMessage(QStringLiteral("   "));
        if (!emptyBody.isEmpty()) {
            return fail(errorMessage,
                        QStringLiteral("bodyFromMessage for whitespace should be empty"));
        }
    }

    return true;
}

bool DiffParseTest::commitAuthorInfoPersistence(QString* errorMessage) const
{
    // 验证作者与提交者信息能否正确保存与读取。

    Commit commit;

    commit.setAuthorName(QStringLiteral("Alice"));
    commit.setAuthorEmail(QStringLiteral("alice@example.com"));
    commit.setCommitterName(QStringLiteral("Bob"));
    commit.setCommitterEmail(QStringLiteral("bob@example.com"));

    const QDateTime authorDate(QDate(2025, 3, 15), QTime(14, 30, 0));
    const QDateTime committerDate(QDate(2025, 3, 15), QTime(14, 35, 0));

    commit.setAuthorDate(authorDate);
    commit.setCommitterDate(committerDate);

    if (commit.authorName() != QStringLiteral("Alice")) {
        return fail(errorMessage, QStringLiteral("authorName not preserved"));
    }

    if (commit.authorEmail() != QStringLiteral("alice@example.com")) {
        return fail(errorMessage, QStringLiteral("authorEmail not preserved"));
    }

    if (commit.committerName() != QStringLiteral("Bob")) {
        return fail(errorMessage, QStringLiteral("committerName not preserved"));
    }

    if (commit.committerEmail() != QStringLiteral("bob@example.com")) {
        return fail(errorMessage, QStringLiteral("committerEmail not preserved"));
    }

    if (commit.authorDate() != authorDate) {
        return fail(errorMessage, QStringLiteral("authorDate not preserved"));
    }

    if (commit.committerDate() != committerDate) {
        return fail(errorMessage, QStringLiteral("committerDate not preserved"));
    }

    // displayAuthor
    if (commit.displayAuthor() != QStringLiteral("Alice")) {
        return fail(errorMessage, QStringLiteral("displayAuthor should return authorName"));
    }

    // fallback to email
    Commit emailOnly;
    emailOnly.setAuthorEmail(QStringLiteral("no-name@example.com"));
    if (emailOnly.displayAuthor() != QStringLiteral("no-name@example.com")) {
        return fail(errorMessage,
                    QStringLiteral("displayAuthor should fall back to email when name is empty"));
    }

    // displayDate
    const QString formatted = commit.displayDate(QStringLiteral("yyyy-MM-dd HH:mm"));
    if (formatted != QStringLiteral("2025-03-15 14:30")) {
        return fail(errorMessage,
                    QStringLiteral("displayDate returned %1, expected 2025-03-15 14:30").arg(formatted));
    }

    // displayAuthor for unnamed commit
    Commit unnamed;
    if (unnamed.displayAuthor() != QStringLiteral("Unknown author")) {
        return fail(errorMessage,
                    QStringLiteral("displayAuthor for empty commit should return 'Unknown author'"));
    }

    // displayDate for commit with invalid date
    Commit noDate;
    if (!noDate.displayDate().isEmpty()) {
        return fail(errorMessage,
                    QStringLiteral("displayDate for commit without date should return empty"));
    }

    return true;
}

// ============================================================================
// Branch 当前分支标记测试
// ============================================================================

bool DiffParseTest::branchCurrentFlagCorrectness(QString* errorMessage) const
{
    // 验证 Branch 的 isCurrent / setCurrent 及其在各种构造路径下的行为。

    // 1) 默认构造后设置 current
    {
        Branch branch;
        if (branch.isCurrent()) {
            return fail(errorMessage,
                        QStringLiteral("default-constructed Branch should not be current"));
        }

        branch.setCurrent(true);
        if (!branch.isCurrent()) {
            return fail(errorMessage,
                        QStringLiteral("Branch should be current after setCurrent(true)"));
        }

        branch.setCurrent(false);
        if (branch.isCurrent()) {
            return fail(errorMessage,
                        QStringLiteral("Branch should not be current after setCurrent(false)"));
        }
    }

    // 2) 通过构造函数设置名称的 Branch
    {
        Branch branch(QStringLiteral("main"));
        if (branch.isCurrent()) {
            return fail(errorMessage,
                        QStringLiteral("Branch constructed via name should default to not current"));
        }

        branch.setCurrent(true);
        if (!branch.isCurrent()) {
            return fail(errorMessage,
                        QStringLiteral("Named branch should reflect setCurrent(true)"));
        }

        if (branch.name() != QStringLiteral("main")) {
            return fail(errorMessage,
                        QStringLiteral("Branch name should not be affected by setCurrent"));
        }

        if (branch.type() != GitTypes::BranchType::Local) {
            return fail(errorMessage,
                        QStringLiteral("Default branch type should be Local"));
        }
    }

    // 3) Remote 类型分支
    {
        Branch branch(QStringLiteral("origin/main"), GitTypes::BranchType::Remote);
        if (branch.isCurrent()) {
            return fail(errorMessage,
                        QStringLiteral("Remote branch cannot be current by default"));
        }

        // 即使显式标记为 current，remote 分支逻辑上不会阻止设置，但应正确保存值
        branch.setCurrent(true);
        if (!branch.isCurrent()) {
            return fail(errorMessage,
                        QStringLiteral("setCurrent(true) on remote branch should be preserved"));
        }
    }

    // 4) 通过完整 ref 名构造 Local 分支
    {
        Branch branch(QStringLiteral("refs/heads/feature/test"));
        if (branch.isCurrent()) {
            return fail(errorMessage,
                        QStringLiteral("Branch from refs/heads should default to not current"));
        }

        if (branch.type() != GitTypes::BranchType::Local) {
            return fail(errorMessage,
                        QStringLiteral("refs/heads should be parsed as Local branch"));
        }

        if (branch.name() != QStringLiteral("feature/test")) {
            return fail(errorMessage,
                        QStringLiteral("Branch name from refs/heads/feature/test should be 'feature/test', got '%1'")
                            .arg(branch.name()));
        }
    }

    // 5) 通过完整 ref 名构造 Remote 分支
    {
        Branch branch(QStringLiteral("refs/remotes/origin/main"));
        if (branch.type() != GitTypes::BranchType::Remote) {
            return fail(errorMessage,
                        QStringLiteral("refs/remotes should be parsed as Remote branch"));
        }

        if (branch.name() != QStringLiteral("origin/main")) {
            return fail(errorMessage,
                        QStringLiteral("Branch name from refs/remotes/origin/main should be 'origin/main', got '%1'")
                            .arg(branch.name()));
        }

        if (!branch.isRemote()) {
            return fail(errorMessage,
                        QStringLiteral("Remote branch should report isRemote() == true"));
        }

        if (branch.isLocal()) {
            return fail(errorMessage,
                        QStringLiteral("Remote branch should report isLocal() == false"));
        }
    }

    // 6) setFullName 自动推断 type
    {
        Branch branch;
        branch.setFullName(QStringLiteral("refs/remotes/origin/develop"));
        if (branch.type() != GitTypes::BranchType::Remote) {
            return fail(errorMessage,
                        QStringLiteral("setFullName with refs/remotes should set type to Remote"));
        }
        if (branch.name() != QStringLiteral("origin/develop")) {
            return fail(errorMessage,
                        QStringLiteral("setFullName should also set name from full ref"));
        }
    }

    return true;
}

bool DiffParseTest::branchDefaultNotCurrent(QString* errorMessage) const
{
    // 额外覆盖：验证各种构造方式下 current 默认都是 false。

    // 默认构造
    {
        Branch b;
        if (b.isCurrent()) {
            return fail(errorMessage,
                        QStringLiteral("Branch() should have isCurrent() == false"));
        }
    }

    // 只有名称
    {
        Branch b(QStringLiteral("develop"));
        if (b.isCurrent()) {
            return fail(errorMessage,
                        QStringLiteral("Branch(\"develop\") should have isCurrent() == false"));
        }
    }

    // 名称 + 类型
    {
        Branch b(QStringLiteral("main"), GitTypes::BranchType::Local);
        if (b.isCurrent()) {
            return fail(errorMessage,
                        QStringLiteral("Branch(\"main\", Local) should have isCurrent() == false"));
        }
    }

    // 验证其他 Branch 字段不受 current 标志影响
    {
        Branch branch(QStringLiteral("feature/test"));
        branch.setAheadCount(5);
        branch.setBehindCount(3);
        branch.setHeadCommitHash(QStringLiteral("abcdef123456"));

        // 在所有字段已设置后，检查 current 仍为 false
        if (branch.isCurrent()) {
            return fail(errorMessage,
                        QStringLiteral("Branch should remain not current after setting unrelated fields"));
        }

        // 验证其他字段不受 setCurrent 影响
        branch.setCurrent(true);
        if (branch.aheadCount() != 5) {
            return fail(errorMessage,
                        QStringLiteral("setCurrent should not affect aheadCount"));
        }

        if (branch.behindCount() != 3) {
            return fail(errorMessage,
                        QStringLiteral("setCurrent should not affect behindCount"));
        }

        if (branch.headCommitHash() != QStringLiteral("abcdef123456")) {
            return fail(errorMessage,
                        QStringLiteral("setCurrent should not affect headCommitHash"));
        }
    }

    // 验证 Branch 的完整字段独立性
    {
        Branch branch(QStringLiteral("release/v2.0"), GitTypes::BranchType::Local);
        branch.setHeadCommitHash(QStringLiteral("1234567890abcdef"));
        branch.setLastCommitSummary(QStringLiteral("Release v2.0 preparation"));
        branch.setLastCommitDate(QDateTime(QDate(2025, 6, 1), QTime(9, 0, 0)));
        branch.setUpstreamName(QStringLiteral("origin/release/v2.0"));
        branch.setAheadCount(2);
        branch.setBehindCount(0);

        if (!branch.hasUpstream()) {
            return fail(errorMessage,
                        QStringLiteral("Branch with upstreamName set should have hasUpstream() == true"));
        }

        if (!branch.hasUnpushedCommits()) {
            return fail(errorMessage,
                        QStringLiteral("Branch with aheadCount=2 should have hasUnpushedCommits() == true"));
        }

        if (branch.hasUnpulledCommits()) {
            return fail(errorMessage,
                        QStringLiteral("Branch with behindCount=0 should not have unpulled commits"));
        }

        if (branch.hasDiverged()) {
            return fail(errorMessage,
                        QStringLiteral("Branch with only ahead commits should not be diverged"));
        }

        if (branch.isSynced()) {
            return fail(errorMessage,
                        QStringLiteral("Branch with unpushed commits should not be synced"));
        }

        // 验证 syncStatusText
        const QString syncText = branch.syncStatusText();
        if (!syncText.contains(QStringLiteral("2 ahead"))) {
            return fail(errorMessage,
                        QStringLiteral("syncStatusText should indicate ahead count: %1").arg(syncText));
        }
    }

    // 验证 diverged 状态
    {
        Branch branch(QStringLiteral("diverged-branch"));
        branch.setUpstreamName(QStringLiteral("origin/diverged-branch"));
        branch.setAheadCount(3);
        branch.setBehindCount(2);

        if (!branch.hasDiverged()) {
            return fail(errorMessage,
                        QStringLiteral("Branch with ahead=3 and behind=2 should be diverged"));
        }
    }

    // 验证 synced 状态
    {
        Branch branch(QStringLiteral("synced-branch"));
        branch.setUpstreamName(QStringLiteral("origin/synced-branch"));
        branch.setAheadCount(0);
        branch.setBehindCount(0);

        if (!branch.isSynced()) {
            return fail(errorMessage,
                        QStringLiteral("Branch with ahead=0 and behind=0 should be synced"));
        }
    }

    // 无 upstream 的分支
    {
        Branch branch(QStringLiteral("local-only"));
        if (branch.hasUpstream()) {
            return fail(errorMessage,
                        QStringLiteral("Branch without upstreamName should not have upstream"));
        }

        if (branch.syncStatusText() != QStringLiteral("No upstream")) {
            return fail(errorMessage,
                        QStringLiteral("syncStatusText without upstream should be 'No upstream': %1")
                            .arg(branch.syncStatusText()));
        }
    }

    // 验证 displayName
    {
        Branch named(QStringLiteral("my-feature"));
        if (named.displayName() != QStringLiteral("my-feature")) {
            return fail(errorMessage, QStringLiteral("displayName should return name"));
        }

        Branch unnamed;
        if (unnamed.displayName() != QStringLiteral("Unnamed branch")) {
            return fail(errorMessage, QStringLiteral("displayName without name should fall back"));
        }
    }

    // 验证 shortHeadCommitHash
    {
        Branch branch(QStringLiteral("test"));
        branch.setHeadCommitHash(QStringLiteral("abcdef1234567890"));
        if (branch.shortHeadCommitHash() != QStringLiteral("abcdef1")) {
            return fail(errorMessage,
                        QStringLiteral("shortHeadCommitHash default length should be 7"));
        }
        if (branch.shortHeadCommitHash(4) != QStringLiteral("abcd")) {
            return fail(errorMessage,
                        QStringLiteral("shortHeadCommitHash(4) should return first 4 chars"));
        }
    }

    // 验证 setBehindCount / setAheadCount 对负数的处理
    {
        Branch branch(QStringLiteral("test"));
        branch.setAheadCount(-5);
        if (branch.aheadCount() != 0) {
            return fail(errorMessage,
                        QStringLiteral("setAheadCount with negative should clamp to 0"));
        }

        branch.setBehindCount(-3);
        if (branch.behindCount() != 0) {
            return fail(errorMessage,
                        QStringLiteral("setBehindCount with negative should clamp to 0"));
        }
    }

    // 验证 Branch 的 operator==
    {
        Branch a(QStringLiteral("main"), GitTypes::BranchType::Local);
        Branch b(QStringLiteral("main"), GitTypes::BranchType::Local);
        Branch c(QStringLiteral("develop"), GitTypes::BranchType::Local);

        if (!(a == b)) {
            return fail(errorMessage,
                        QStringLiteral("Branches with same name and type should be equal"));
        }

        if (a == c) {
            return fail(errorMessage,
                        QStringLiteral("Branches with different names should not be equal"));
        }
    }

    return true;
}

// ============================================================================
// DiffLine 类型表示测试
// ============================================================================

bool DiffParseTest::diffLineTypeRepresentation(QString* errorMessage) const
{
    // 验证 DiffLine 的构造和类型判断能否正确表示新增 / 删除 / 上下文行。

    // 1) 默认构造
    {
        DiffLine line;
        if (line.type() != GitTypes::DiffLineType::Unknown) {
            return fail(errorMessage,
                        QStringLiteral("default-constructed DiffLine should have Type::Unknown"));
        }

        if (line.isAdded() || line.isRemoved() || line.isContext()) {
            return fail(errorMessage,
                        QStringLiteral("Unknown-type DiffLine should report all type-checks as false"));
        }

        if (line.oldLineNumber() != -1) {
            return fail(errorMessage,
                        QStringLiteral("default oldLineNumber should be -1"));
        }

        if (line.newLineNumber() != -1) {
            return fail(errorMessage,
                        QStringLiteral("default newLineNumber should be -1"));
        }
    }

    // 2) 新增行
    {
        DiffLine line(GitTypes::DiffLineType::Added, QStringLiteral("int x = 42;"), -1, 10);

        if (!line.isAdded()) {
            return fail(errorMessage,
                        QStringLiteral("Added-type DiffLine should report isAdded() == true"));
        }

        if (line.isRemoved()) {
            return fail(errorMessage,
                        QStringLiteral("Added-type DiffLine should report isRemoved() == false"));
        }

        if (line.isContext()) {
            return fail(errorMessage,
                        QStringLiteral("Added-type DiffLine should report isContext() == false"));
        }

        if (line.text() != QStringLiteral("int x = 42;")) {
            return fail(errorMessage,
                        QStringLiteral("Added DiffLine text mismatch"));
        }

        if (line.oldLineNumber() != -1) {
            return fail(errorMessage,
                        QStringLiteral("Added line should have oldLineNumber == -1"));
        }

        if (line.newLineNumber() != 10) {
            return fail(errorMessage,
                        QStringLiteral("Added line should preserve newLineNumber"));
        }
    }

    // 3) 删除行
    {
        DiffLine line(GitTypes::DiffLineType::Removed, QStringLiteral("int y = 0;"), 5, -1);

        if (!line.isRemoved()) {
            return fail(errorMessage,
                        QStringLiteral("Removed-type DiffLine should report isRemoved() == true"));
        }

        if (line.isAdded()) {
            return fail(errorMessage,
                        QStringLiteral("Removed-type DiffLine should report isAdded() == false"));
        }

        if (line.text() != QStringLiteral("int y = 0;")) {
            return fail(errorMessage,
                        QStringLiteral("Removed DiffLine text mismatch"));
        }

        if (line.oldLineNumber() != 5) {
            return fail(errorMessage,
                        QStringLiteral("Removed line should preserve oldLineNumber"));
        }

        if (line.newLineNumber() != -1) {
            return fail(errorMessage,
                        QStringLiteral("Removed line should have newLineNumber == -1"));
        }
    }

    // 4) 上下文行
    {
        DiffLine line(GitTypes::DiffLineType::Context, QStringLiteral("#include <QString>"), 15, 17);

        if (!line.isContext()) {
            return fail(errorMessage,
                        QStringLiteral("Context-type DiffLine should report isContext() == true"));
        }

        if (line.isAdded() || line.isRemoved()) {
            return fail(errorMessage,
                        QStringLiteral("Context-type DiffLine should not be Added or Removed"));
        }

        if (line.oldLineNumber() != 15 || line.newLineNumber() != 17) {
            return fail(errorMessage,
                        QStringLiteral("Context line should carry both old and new line numbers"));
        }
    }

    // 5) HunkHeader 行
    {
        DiffLine line(GitTypes::DiffLineType::HunkHeader, QStringLiteral("@@ -1,3 +1,4 @@"));

        if (!line.isHunkHeader()) {
            return fail(errorMessage,
                        QStringLiteral("HunkHeader-type DiffLine should report isHunkHeader() == true"));
        }

        if (line.isAdded() || line.isRemoved() || line.isContext()) {
            return fail(errorMessage,
                        QStringLiteral("HunkHeader line should not be Added/Removed/Context"));
        }
    }

    // 6) NoNewline 行
    {
        DiffLine line(GitTypes::DiffLineType::NoNewline,
                      QStringLiteral("\\ No newline at end of file"));

        if (line.isAdded() || line.isRemoved() || line.isContext()) {
            return fail(errorMessage,
                        QStringLiteral("NoNewline line should not be Added/Removed/Context"));
        }
    }

    // 7) 使用两参数构造函数
    {
        DiffLine line(GitTypes::DiffLineType::Added, QStringLiteral("+new line"));

        if (line.oldLineNumber() != -1) {
            return fail(errorMessage,
                        QStringLiteral("Two-arg constructor should default oldLineNumber to -1"));
        }

        if (line.newLineNumber() != -1) {
            return fail(errorMessage,
                        QStringLiteral("Two-arg constructor should default newLineNumber to -1"));
        }
    }

    // 8) setter 测试
    {
        DiffLine line;
        line.setType(GitTypes::DiffLineType::Context);
        line.setText(QStringLiteral("context text"));
        line.setOldLineNumber(42);
        line.setNewLineNumber(43);

        if (!line.isContext()) {
            return fail(errorMessage, QStringLiteral("setType should change type"));
        }

        if (line.text() != QStringLiteral("context text")) {
            return fail(errorMessage, QStringLiteral("setText mismatch"));
        }

        if (line.oldLineNumber() != 42) {
            return fail(errorMessage, QStringLiteral("setOldLineNumber mismatch"));
        }

        if (line.newLineNumber() != 43) {
            return fail(errorMessage, QStringLiteral("setNewLineNumber mismatch"));
        }
    }

    return true;
}

bool DiffParseTest::diffLineTypeFromLine(QString* errorMessage) const
{
    // 验证 GitTypes::diffLineTypeFromLine 函数能否从原始行文本正确识别类型。

    struct Case {
        QString input;
        GitTypes::DiffLineType expected;
    };

    const QList<Case> cases = {
        { QStringLiteral(" unchanged context line"), GitTypes::DiffLineType::Context     },
        { QStringLiteral("+added line"),            GitTypes::DiffLineType::Added        },
        { QStringLiteral("-removed line"),          GitTypes::DiffLineType::Removed      },
        { QStringLiteral("@@ -1,4 +1,5 @@"),        GitTypes::DiffLineType::HunkHeader   },
        { QStringLiteral("\\ No newline at end of file"), GitTypes::DiffLineType::NoNewline },
        { QStringLiteral("--- a/src/main.cpp"),     GitTypes::DiffLineType::Unknown      },
        { QStringLiteral("+++ b/src/main.cpp"),     GitTypes::DiffLineType::Unknown      },
        { QStringLiteral("diff --git a/file b/file"),GitTypes::DiffLineType::Unknown     },
        { QStringLiteral(""),                       GitTypes::DiffLineType::Unknown      },
    };

    for (const Case& c : cases) {
        const GitTypes::DiffLineType actual = GitTypes::diffLineTypeFromLine(c.input);

        if (actual != c.expected) {
            return fail(errorMessage,
                        QStringLiteral("diffLineTypeFromLine(\"%1\") returned %2, expected %3")
                            .arg(c.input, diffTypeLabel(actual), diffTypeLabel(c.expected)));
        }
    }

    return true;
}

bool DiffParseTest::diffLineDisplayPrefix(QString* errorMessage) const
{
    // 验证 displayPrefix 对各种类型的返回值。

    struct Case {
        GitTypes::DiffLineType type;
        QString expectedPrefix;
    };

    const QList<Case> cases = {
        { GitTypes::DiffLineType::Added,      QStringLiteral("+") },
        { GitTypes::DiffLineType::Removed,    QStringLiteral("-") },
        { GitTypes::DiffLineType::Context,    QStringLiteral(" ") },
        { GitTypes::DiffLineType::NoNewline,  QStringLiteral("\\") },
        { GitTypes::DiffLineType::HunkHeader, QString()           },
        { GitTypes::DiffLineType::Unknown,    QString()           },
    };

    for (const Case& c : cases) {
        DiffLine line(c.type, QString());

        const QString actual = line.displayPrefix();

        if (actual != c.expectedPrefix) {
            return fail(errorMessage,
                        QStringLiteral("displayPrefix for %1 returned \"%2\", expected \"%3\"")
                            .arg(diffTypeLabel(c.type), actual, c.expectedPrefix));
        }
    }

    return true;
}

// ============================================================================
// fail 工具方法
// ============================================================================

bool DiffParseTest::fail(QString* errorMessage, const QString& message) const
{
    if (errorMessage) {
        *errorMessage = message;
    }

    return false;
}
