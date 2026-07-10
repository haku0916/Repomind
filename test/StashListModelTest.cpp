#include "StashListModelTest.h"
#include "test/TestUtils.h"

#include "domain/Stash.h"
#include "models/StashListModel.h"

#include <QModelIndex>

// ============================================================================
// 构造
// ============================================================================

StashListModelTest::StashListModelTest() = default;

// ============================================================================
// runAll
// ============================================================================

bool StashListModelTest::runAll(QString* errorMessage)
{
    if (!stashListModelRowCount(errorMessage)) return false;
    if (!stashListModelData(errorMessage)) return false;
    if (!stashListModelRoleNames(errorMessage)) return false;
    if (!stashListModelStashAt(errorMessage)) return false;
    if (!stashListModelClear(errorMessage)) return false;
    if (!stashListModelSetStashesReplaces(errorMessage)) return false;

    return true;
}

// ============================================================================
// StashListModel - rowCount
// ============================================================================

bool StashListModelTest::stashListModelRowCount(QString* errorMessage) const
{
    StashListModel model;

    // 空模型
    if (model.rowCount() != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("empty StashListModel rowCount should be 0"));
    }

    // 设置数据后
    std::vector<Stash> stashes;
    stashes.push_back(Stash(0, QStringLiteral("WIP on main: abc1234 Test message")));
    stashes.push_back(Stash(1, QStringLiteral("On feature: def5678 Another message")));
    stashes.push_back(Stash(2));

    model.setStashes(stashes);

    if (model.rowCount() != 3) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("rowCount after setStashes should be 3, got %1").arg(model.rowCount()));
    }

    // 父索引非空时 rowCount 应为 0
    const QModelIndex parent = model.index(0);
    if (model.rowCount(parent) != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("rowCount with valid parent should be 0"));
    }

    return true;
}

// ============================================================================
// StashListModel - data
// ============================================================================

bool StashListModelTest::stashListModelData(QString* errorMessage) const
{
    StashListModel model;

    Stash stash0(0, QStringLiteral("WIP on main: abc1234 Test message"));
    stash0.setBranchName(QStringLiteral("main"));
    stash0.setCommitHash(QStringLiteral("abc1234"));

    Stash stash1(1, QStringLiteral("On feature: def5678 Another"));
    stash1.setBranchName(QStringLiteral("feature"));
    stash1.setCommitHash(QStringLiteral("def5678"));

    model.setStashes({stash0, stash1});

    // --- 第一个 stash ---
    const QModelIndex idx0 = model.index(0);

    // DisplayRole 返回 displayName
    {
        const QVariant v = model.data(idx0, Qt::DisplayRole);
        if (v.toString() != QStringLiteral("stash@{0}")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("stash[0] DisplayRole should be 'stash@{0}', got '%1'")
                            .arg(v.toString()));
        }
    }

    // NameRole 返回 displayName
    {
        const QVariant v = model.data(idx0, StashListModel::NameRole);
        if (v.toString() != QStringLiteral("stash@{0}")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("stash[0] NameRole should be 'stash@{0}', got '%1'")
                            .arg(v.toString()));
        }
    }

    // IndexRole 返回 index
    {
        const QVariant v = model.data(idx0, StashListModel::IndexRole);
        if (v.toInt() != 0) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("stash[0] IndexRole should be 0, got %1").arg(v.toInt()));
        }
    }

    // MessageRole 返回 message
    {
        const QVariant v = model.data(idx0, StashListModel::MessageRole);
        if (v.toString() != QStringLiteral("WIP on main: abc1234 Test message")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("stash[0] MessageRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // BranchRole 返回 displayBranch
    {
        const QVariant v = model.data(idx0, StashListModel::BranchRole);
        if (v.toString() != QStringLiteral("main")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("stash[0] BranchRole should be 'main', got '%1'")
                            .arg(v.toString()));
        }
    }

    // ToolTipRole 返回 message
    {
        const QVariant v = model.data(idx0, Qt::ToolTipRole);
        if (v.toString() != QStringLiteral("WIP on main: abc1234 Test message")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ToolTipRole for stash mismatch: '%1'").arg(v.toString()));
        }
    }

    // --- 第二个 stash ---
    const QModelIndex idx1 = model.index(1);

    {
        const QVariant v = model.data(idx1, Qt::DisplayRole);
        if (v.toString() != QStringLiteral("stash@{1}")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("stash[1] DisplayRole should be 'stash@{1}', got '%1'")
                            .arg(v.toString()));
        }
    }

    {
        const QVariant v = model.data(idx1, StashListModel::BranchRole);
        if (v.toString() != QStringLiteral("feature")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("stash[1] BranchRole should be 'feature', got '%1'")
                            .arg(v.toString()));
        }
    }

    // 无效索引
    {
        const QModelIndex invalidIdx;
        const QVariant v = model.data(invalidIdx, Qt::DisplayRole);
        if (v.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("data() with invalid index should return invalid QVariant"));
        }
    }

    // 越界行号
    {
        const QModelIndex outOfRange = model.index(99);
        const QVariant v = model.data(outOfRange, Qt::DisplayRole);
        if (v.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("data() with out-of-range row should return invalid QVariant"));
        }
    }

    // 不支持的 role
    {
        const QVariant v = model.data(idx0, Qt::UserRole + 9999);
        if (v.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("data() with unsupported role should return invalid QVariant"));
        }
    }

    return true;
}

// ============================================================================
// StashListModel - roleNames
// ============================================================================

bool StashListModelTest::stashListModelRoleNames(QString* errorMessage) const
{
    StashListModel model;

    const QHash<int, QByteArray> roles = model.roleNames();

    if (!roles.contains(StashListModel::IndexRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain IndexRole"));
    }

    if (!roles.contains(StashListModel::NameRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain NameRole"));
    }

    if (!roles.contains(StashListModel::MessageRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain MessageRole"));
    }

    if (!roles.contains(StashListModel::BranchRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain BranchRole"));
    }

    if (roles.value(StashListModel::IndexRole) != "stashIndex") {
        return TestUtils::fail(errorMessage, QStringLiteral("IndexRole name should be 'stashIndex'"));
    }

    if (roles.value(StashListModel::NameRole) != "name") {
        return TestUtils::fail(errorMessage, QStringLiteral("NameRole name should be 'name'"));
    }

    if (roles.value(StashListModel::MessageRole) != "message") {
        return TestUtils::fail(errorMessage, QStringLiteral("MessageRole name should be 'message'"));
    }

    if (roles.value(StashListModel::BranchRole) != "branch") {
        return TestUtils::fail(errorMessage, QStringLiteral("BranchRole name should be 'branch'"));
    }

    return true;
}

// ============================================================================
// StashListModel - stashAt / stashIndexAt
// ============================================================================

bool StashListModelTest::stashListModelStashAt(QString* errorMessage) const
{
    StashListModel model;

    Stash stash0(0, QStringLiteral("WIP on main"));
    stash0.setBranchName(QStringLiteral("main"));
    stash0.setCommitHash(QStringLiteral("abc1234"));

    Stash stash1(5, QStringLiteral("On feature"));

    model.setStashes({stash0, stash1});

    // stashAt 有效行
    {
        const Stash stash = model.stashAt(0);
        if (stash.index() != 0) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("stashAt(0) index mismatch: %1").arg(stash.index()));
        }

        if (stash.message() != QStringLiteral("WIP on main")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("stashAt(0) message mismatch: '%1'").arg(stash.message()));
        }

        if (stash.branchName() != QStringLiteral("main")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("stashAt(0) branch mismatch: '%1'").arg(stash.branchName()));
        }
    }

    {
        const Stash stash = model.stashAt(1);
        if (stash.index() != 5) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("stashAt(1) index should be 5, got %1").arg(stash.index()));
        }
    }

    // stashIndexAt
    {
        const int idx = model.stashIndexAt(0);
        if (idx != 0) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("stashIndexAt(0) should be 0, got %1").arg(idx));
        }
    }

    // 越界访问
    {
        const Stash stash = model.stashAt(99);
        if (stash.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("stashAt out of range should return invalid Stash"));
        }

        const int idx = model.stashIndexAt(99);
        if (idx != -1) {
            return TestUtils::fail(errorMessage, QStringLiteral("stashIndexAt out of range should return -1"));
        }
    }

    {
        const Stash stash = model.stashAt(-1);
        if (stash.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("stashAt negative should return invalid Stash"));
        }
    }

    return true;
}

// ============================================================================
// StashListModel - clear
// ============================================================================

bool StashListModelTest::stashListModelClear(QString* errorMessage) const
{
    StashListModel model;

    model.setStashes({
        Stash(0, QStringLiteral("first")),
        Stash(1, QStringLiteral("second")),
    });

    if (model.rowCount() != 2) {
        return TestUtils::fail(errorMessage, QStringLiteral("should have 2 rows before clear"));
    }

    model.clear();

    if (model.rowCount() != 0) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("rowCount should be 0 after clear, got %1").arg(model.rowCount()));
    }

    // 重复 clear 不应崩溃
    model.clear();
    if (model.rowCount() != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("double clear should keep rowCount at 0"));
    }

    return true;
}

// ============================================================================
// StashListModel - setStashes 替换
// ============================================================================

bool StashListModelTest::stashListModelSetStashesReplaces(QString* errorMessage) const
{
    StashListModel model;

    model.setStashes({
        Stash(0, QStringLiteral("old1")),
        Stash(1, QStringLiteral("old2")),
    });

    // 完全替换
    model.setStashes({
        Stash(0, QStringLiteral("new1")),
        Stash(1, QStringLiteral("new2")),
        Stash(2, QStringLiteral("new3")),
    });

    if (model.rowCount() != 3) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("setStashes should completely replace: count should be 3, got %1")
                        .arg(model.rowCount()));
    }

    if (model.stashAt(0).message() != QStringLiteral("new1")) {
        return TestUtils::fail(errorMessage, QStringLiteral("first stash after replace mismatch"));
    }

    if (model.stashAt(2).message() != QStringLiteral("new3")) {
        return TestUtils::fail(errorMessage, QStringLiteral("third stash after replace mismatch"));
    }

    // 设置为空列表
    model.setStashes({});
    if (model.rowCount() != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("setStashes with empty list should clear model"));
    }

    return true;
}
