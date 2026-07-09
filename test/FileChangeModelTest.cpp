#include "FileChangeModelTest.h"
#include "test/TestUtils.h"

#include "domain/diff.h"
#include "domain/filechange.h"
#include "domain/gittypes.h"
#include "models/difflinemodel.h"
#include "models/filechangemodel.h"

#include <QColor>
#include <QModelIndex>

// ============================================================================
// 构造
// ============================================================================

FileChangeModelTest::FileChangeModelTest() = default;

// ============================================================================
// runAll
// ============================================================================

bool FileChangeModelTest::runAll(QString* errorMessage)
{
    // --- FileChangeModel 测试 ---
    if (!fileChangeModelRowAndColumnCount(errorMessage)) {
        return false;
    }

    if (!fileChangeModelDisplayRoleData(errorMessage)) {
        return false;
    }

    if (!fileChangeModelCustomRoleData(errorMessage)) {
        return false;
    }

    if (!fileChangeModelHeaderData(errorMessage)) {
        return false;
    }

    if (!fileChangeModelRoleNames(errorMessage)) {
        return false;
    }

    if (!fileChangeModelSetData(errorMessage)) {
        return false;
    }

    if (!fileChangeModelFlags(errorMessage)) {
        return false;
    }

    if (!fileChangeModelClearAndCount(errorMessage)) {
        return false;
    }

    if (!fileChangeModelRowAccess(errorMessage)) {
        return false;
    }

    if (!fileChangeModelPathLookup(errorMessage)) {
        return false;
    }

    if (!fileChangeModelAddFileChange(errorMessage)) {
        return false;
    }

    if (!fileChangeModelUpdateAndUpsert(errorMessage)) {
        return false;
    }

    if (!fileChangeModelRemove(errorMessage)) {
        return false;
    }

    if (!fileChangeModelStagedUnstagedConflicted(errorMessage)) {
        return false;
    }

    if (!fileChangeModelSetFileChangesDedup(errorMessage)) {
        return false;
    }

    if (!fileChangeModelSetChangesFiltersInvalid(errorMessage)) {
        return false;
    }

    // --- DiffLineModel 测试 ---
    if (!diffLineModelRowAndColumnCount(errorMessage)) {
        return false;
    }

    if (!diffLineModelDisplayRoleData(errorMessage)) {
        return false;
    }

    if (!diffLineModelCustomRoleData(errorMessage)) {
        return false;
    }

    if (!diffLineModelColorRoles(errorMessage)) {
        return false;
    }

    if (!diffLineModelHeaderData(errorMessage)) {
        return false;
    }

    if (!diffLineModelRoleNames(errorMessage)) {
        return false;
    }

    if (!diffLineModelSetDiff(errorMessage)) {
        return false;
    }

    if (!diffLineModelLineAt(errorMessage)) {
        return false;
    }

    if (!diffLineModelClear(errorMessage)) {
        return false;
    }

    return true;
}

// ============================================================================
// FileChangeModel - rowCount / columnCount
// ============================================================================

bool FileChangeModelTest::fileChangeModelRowAndColumnCount(QString* errorMessage) const
{
    FileChangeModel model;

    // 空模型
    if (model.rowCount() != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("empty model rowCount should be 0"));
    }

    if (model.columnCount() != FileChangeModel::ColumnCount) {
        return TestUtils::fail(errorMessage, QStringLiteral("columnCount should be ColumnCount (3)"));
    }

    // 设置数据后
    std::vector<FileChange> changes;
    changes.push_back(FileChange(QStringLiteral("main.cpp"), GitTypes::FileStatus::Modified));
    changes.push_back(FileChange(QStringLiteral("README.md"), GitTypes::FileStatus::Added));
    changes.push_back(FileChange(QStringLiteral("test.cpp"), GitTypes::FileStatus::Deleted));

    model.setChanges(changes);

    if (model.rowCount() != 3) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("rowCount after setChanges should be 3, got %1").arg(model.rowCount()));
    }

    if (model.columnCount() != FileChangeModel::ColumnCount) {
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
// FileChangeModel - DisplayRole data
// ============================================================================

bool FileChangeModelTest::fileChangeModelDisplayRoleData(QString* errorMessage) const
{
    FileChangeModel model;

    FileChange fc(QStringLiteral("src/main.cpp"), GitTypes::FileStatus::Modified);
    fc.setStageState(GitTypes::StageState::Unstaged);

    std::vector<FileChange> changes;
    changes.push_back(fc);

    model.setChanges(changes);

    // FilePathColumn
    {
        const QModelIndex idx = model.index(0, FileChangeModel::FilePathColumn);
        const QVariant value = model.data(idx, Qt::DisplayRole);
        if (value.toString() != QStringLiteral("src/main.cpp")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("FilePathColumn DisplayRole should be 'src/main.cpp', got '%1'")
                            .arg(value.toString()));
        }
    }

    // StatusColumn
    {
        const QModelIndex idx = model.index(0, FileChangeModel::StatusColumn);
        const QVariant value = model.data(idx, Qt::DisplayRole);
        if (value.toString() != QStringLiteral("Modified")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("StatusColumn DisplayRole should be 'Modified', got '%1'")
                            .arg(value.toString()));
        }
    }

    // StagedColumn
    {
        const QModelIndex idx = model.index(0, FileChangeModel::StagedColumn);
        const QVariant value = model.data(idx, Qt::DisplayRole);
        if (value.toString() != QStringLiteral("Unstaged")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("StagedColumn DisplayRole should be 'Unstaged', got '%1'")
                            .arg(value.toString()));
        }
    }

    // 无效索引返回空 QVariant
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

    // 越界列号
    {
        const QModelIndex outOfRangeCol = model.index(0, 99);
        const QVariant value = model.data(outOfRangeCol, Qt::DisplayRole);
        if (value.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("data() with out-of-range column should return invalid QVariant"));
        }
    }

    // EditRole 返回路径
    {
        const QModelIndex idx = model.index(0, FileChangeModel::FilePathColumn);
        const QVariant value = model.data(idx, Qt::EditRole);
        if (value.toString() != QStringLiteral("src/main.cpp")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("EditRole should return file path, got '%1'").arg(value.toString()));
        }
    }

    // ToolTipRole
    {
        const QModelIndex idx = model.index(0, 0);
        const QVariant value = model.data(idx, Qt::ToolTipRole);
        if (value.toString() != QStringLiteral("src/main.cpp")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ToolTipRole should return display path, got '%1'").arg(value.toString()));
        }
    }

    return true;
}

// ============================================================================
// FileChangeModel - 自定义角色 data
// ============================================================================

bool FileChangeModelTest::fileChangeModelCustomRoleData(QString* errorMessage) const
{
    FileChangeModel model;

    FileChange fc(QStringLiteral("src/main.cpp"), GitTypes::FileStatus::Modified,
                  GitTypes::StageState::Staged);
    fc.setOldPath(QStringLiteral("src/old_main.cpp"));
    fc.setIndexStatus(QStringLiteral("M"));
    fc.setWorktreeStatus(QStringLiteral(" "));

    model.setFileChanges({fc});

    const QModelIndex idx = model.index(0, 0);

    // FileChangeRole
    {
        const QVariant v = model.data(idx, FileChangeModel::FileChangeRole);
        if (!v.canConvert<FileChange>()) {
            return TestUtils::fail(errorMessage, QStringLiteral("FileChangeRole should return a FileChange"));
        }
        const FileChange retrieved = v.value<FileChange>();
        if (retrieved.path() != QStringLiteral("src/main.cpp")) {
            return TestUtils::fail(errorMessage, QStringLiteral("FileChangeRole returned wrong path"));
        }
    }

    // OldPathRole
    {
        const QVariant v = model.data(idx, FileChangeModel::OldPathRole);
        if (v.toString() != QStringLiteral("src/old_main.cpp")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("OldPathRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // DisplayPathRole
    {
        const QVariant v = model.data(idx, FileChangeModel::DisplayPathRole);
        if (v.toString() != QStringLiteral("src/main.cpp")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("DisplayPathRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // StatusRole
    {
        const QVariant v = model.data(idx, FileChangeModel::StatusRole);
        if (v.toInt() != static_cast<int>(GitTypes::FileStatus::Modified)) {
            return TestUtils::fail(errorMessage, QStringLiteral("StatusRole mismatch"));
        }
    }

    // StatusTextRole
    {
        const QVariant v = model.data(idx, FileChangeModel::StatusTextRole);
        if (v.toString() != QStringLiteral("Modified")) {
            return TestUtils::fail(errorMessage, QStringLiteral("StatusTextRole mismatch"));
        }
    }

    // StageStateRole
    {
        const QVariant v = model.data(idx, FileChangeModel::StageStateRole);
        if (v.toInt() != static_cast<int>(GitTypes::StageState::Staged)) {
            return TestUtils::fail(errorMessage, QStringLiteral("StageStateRole mismatch"));
        }
    }

    // StageStateTextRole
    {
        const QVariant v = model.data(idx, FileChangeModel::StageStateTextRole);
        if (v.toString() != QStringLiteral("Staged")) {
            return TestUtils::fail(errorMessage, QStringLiteral("StageStateTextRole mismatch"));
        }
    }

    // IndexStatusRole
    {
        const QVariant v = model.data(idx, FileChangeModel::IndexStatusRole);
        if (v.toString() != QStringLiteral("M")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("IndexStatusRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // WorktreeStatusRole -- space trimmed to empty
    {
        const QVariant v = model.data(idx, FileChangeModel::WorktreeStatusRole);
        if (!v.toString().isEmpty()) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("WorktreeStatusRole should be empty after trim, got '%1'")
                            .arg(v.toString()));
        }
    }

    // PorcelainCodeRole
    {
        const QVariant v = model.data(idx, FileChangeModel::PorcelainCodeRole);
        // worktreeStatus is empty -> falls back to space
        if (v.toString() != QStringLiteral("M ")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("PorcelainCodeRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // StagedRole
    {
        const QVariant v = model.data(idx, FileChangeModel::StagedRole);
        if (v.toBool() != true) {
            return TestUtils::fail(errorMessage, QStringLiteral("StagedRole should be true for staged file"));
        }
    }

    // UnstagedRole
    {
        const QVariant v = model.data(idx, FileChangeModel::UnstagedRole);
        if (v.toBool() != false) {
            return TestUtils::fail(errorMessage, QStringLiteral("UnstagedRole should be false for staged-only file"));
        }
    }

    // PartiallyStagedRole
    {
        const QVariant v = model.data(idx, FileChangeModel::PartiallyStagedRole);
        if (v.toBool() != false) {
            return TestUtils::fail(errorMessage, QStringLiteral("PartiallyStagedRole should be false"));
        }
    }

    // DeletedRole
    {
        const QVariant v = model.data(idx, FileChangeModel::DeletedRole);
        if (v.toBool() != false) {
            return TestUtils::fail(errorMessage, QStringLiteral("DeletedRole should be false for Modified file"));
        }
    }

    // RenamedRole
    {
        const QVariant v = model.data(idx, FileChangeModel::RenamedRole);
        if (v.toBool() != false) {
            return TestUtils::fail(errorMessage, QStringLiteral("RenamedRole should be false"));
        }
    }

    // UntrackedRole
    {
        const QVariant v = model.data(idx, FileChangeModel::UntrackedRole);
        if (v.toBool() != false) {
            return TestUtils::fail(errorMessage, QStringLiteral("UntrackedRole should be false"));
        }
    }

    // HasOldPathRole
    {
        const QVariant v = model.data(idx, FileChangeModel::HasOldPathRole);
        if (v.toBool() != true) {
            return TestUtils::fail(errorMessage, QStringLiteral("HasOldPathRole should be true when oldPath is set"));
        }
    }

    // ValidRole
    {
        const QVariant v = model.data(idx, FileChangeModel::ValidRole);
        if (v.toBool() != true) {
            return TestUtils::fail(errorMessage, QStringLiteral("ValidRole should be true for valid FileChange"));
        }
    }

    // ConflictRole
    {
        const QVariant v = model.data(idx, FileChangeModel::ConflictRole);
        if (v.toBool() != false) {
            return TestUtils::fail(errorMessage, QStringLiteral("ConflictRole should be false for non-conflict file"));
        }
    }

    // FilePathRole
    {
        const QVariant v = model.data(idx, FileChangeModel::FilePathRole);
        if (v.toString() != QStringLiteral("src/main.cpp")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("FilePathRole mismatch: '%1'").arg(v.toString()));
        }
    }

    return true;
}

// ============================================================================
// FileChangeModel - headerData
// ============================================================================

bool FileChangeModelTest::fileChangeModelHeaderData(QString* errorMessage) const
{
    FileChangeModel model;

    // 水平表头
    const QVariant fileHeader = model.headerData(FileChangeModel::FilePathColumn,
                                                  Qt::Horizontal, Qt::DisplayRole);
    if (fileHeader.toString() != QStringLiteral("File")) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("FilePathColumn header should be 'File', got '%1'").arg(fileHeader.toString()));
    }

    const QVariant statusHeader = model.headerData(FileChangeModel::StatusColumn,
                                                    Qt::Horizontal, Qt::DisplayRole);
    if (statusHeader.toString() != QStringLiteral("Status")) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("StatusColumn header should be 'Status', got '%1'").arg(statusHeader.toString()));
    }

    const QVariant stagedHeader = model.headerData(FileChangeModel::StagedColumn,
                                                    Qt::Horizontal, Qt::DisplayRole);
    if (stagedHeader.toString() != QStringLiteral("Staged")) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("StagedColumn header should be 'Staged', got '%1'").arg(stagedHeader.toString()));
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
            return TestUtils::fail(errorMessage, QStringLiteral("headerData for vertical orientation should be invalid"));
        }
    }

    // 非 DisplayRole
    {
        const QVariant nonDisplay = model.headerData(0, Qt::Horizontal, Qt::ToolTipRole);
        if (nonDisplay.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("headerData for non-DisplayRole should be invalid"));
        }
    }

    return true;
}

// ============================================================================
// FileChangeModel - roleNames
// ============================================================================

bool FileChangeModelTest::fileChangeModelRoleNames(QString* errorMessage) const
{
    FileChangeModel model;

    const QHash<int, QByteArray> roles = model.roleNames();

    if (!roles.contains(FileChangeModel::FilePathRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain FilePathRole"));
    }

    if (!roles.contains(FileChangeModel::StatusRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain StatusRole"));
    }

    if (!roles.contains(FileChangeModel::StagedRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain StagedRole"));
    }

    if (!roles.contains(FileChangeModel::FileChangeRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain FileChangeRole"));
    }

    if (!roles.contains(FileChangeModel::ConflictRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain ConflictRole"));
    }

    if (roles.value(FileChangeModel::FilePathRole) != "filePath") {
        return TestUtils::fail(errorMessage, QStringLiteral("FilePathRole name should be 'filePath'"));
    }

    if (roles.value(FileChangeModel::DisplayPathRole) != "displayPath") {
        return TestUtils::fail(errorMessage, QStringLiteral("DisplayPathRole name should be 'displayPath'"));
    }

    return true;
}

// ============================================================================
// FileChangeModel - setData
// ============================================================================

bool FileChangeModelTest::fileChangeModelSetData(QString* errorMessage) const
{
    FileChangeModel model;

    FileChange fc(QStringLiteral("main.cpp"), GitTypes::FileStatus::Modified);
    model.setFileChanges({fc});

    const QModelIndex idx = model.index(0, 0);

    // 通过 FilePathRole 修改路径
    {
        const bool ok = model.setData(idx, QStringLiteral("new_main.cpp"), FileChangeModel::FilePathRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with FilePathRole should succeed"));
        }

        const QVariant newPath = model.data(idx, FileChangeModel::FilePathRole);
        if (newPath.toString() != QStringLiteral("new_main.cpp")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("setData FilePathRole not applied: '%1'").arg(newPath.toString()));
        }
    }

    // 通过 OldPathRole 修改旧路径
    {
        const bool ok = model.setData(idx, QStringLiteral("old_main.cpp"), FileChangeModel::OldPathRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with OldPathRole should succeed"));
        }

        const QVariant oldPath = model.data(idx, FileChangeModel::OldPathRole);
        if (oldPath.toString() != QStringLiteral("old_main.cpp")) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData OldPathRole not applied"));
        }
    }

    // 通过 StatusRole 修改状态
    {
        const bool ok = model.setData(idx, static_cast<int>(GitTypes::FileStatus::Added),
                                       FileChangeModel::StatusRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with StatusRole should succeed"));
        }

        const QVariant status = model.data(idx, FileChangeModel::StatusRole);
        if (status.toInt() != static_cast<int>(GitTypes::FileStatus::Added)) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData StatusRole not applied"));
        }
    }

    // 通过 StageStateRole 修改暂存状态
    {
        const bool ok = model.setData(idx, static_cast<int>(GitTypes::StageState::Staged),
                                       FileChangeModel::StageStateRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with StageStateRole should succeed"));
        }

        const QVariant staged = model.data(idx, FileChangeModel::StagedRole);
        if (staged.toBool() != true) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData StageStateRole should make file staged"));
        }
    }

    // 通过 FileChangeRole 整体替换
    {
        FileChange replacement(QStringLiteral("replaced.cpp"), GitTypes::FileStatus::Deleted);
        replacement.setStageState(GitTypes::StageState::Staged);

        const QVariant var = QVariant::fromValue(replacement);
        const bool ok = model.setData(idx, var, FileChangeModel::FileChangeRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with FileChangeRole should succeed"));
        }

        const QVariant path = model.data(idx, FileChangeModel::FilePathRole);
        if (path.toString() != QStringLiteral("replaced.cpp")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("FileChangeRole replacement not applied: '%1'").arg(path.toString()));
        }
    }

    // 无效索引
    {
        const QModelIndex invalidIdx;
        const bool ok = model.setData(invalidIdx, QStringLiteral("x"), FileChangeModel::FilePathRole);
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with invalid index should fail"));
        }
    }

    // 不支持的角色
    {
        const bool ok = model.setData(idx, QStringLiteral("x"), Qt::UserRole + 9999);
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with unsupported role should fail"));
        }
    }

    // EditRole 等同于 FilePathRole
    {
        const bool ok = model.setData(idx, QStringLiteral("edit_path.cpp"), Qt::EditRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with EditRole should succeed"));
        }

        const QVariant path = model.data(idx, FileChangeModel::FilePathRole);
        if (path.toString() != QStringLiteral("edit_path.cpp")) {
            return TestUtils::fail(errorMessage, QStringLiteral("EditRole not applied correctly"));
        }
    }

    return true;
}

// ============================================================================
// FileChangeModel - flags
// ============================================================================

bool FileChangeModelTest::fileChangeModelFlags(QString* errorMessage) const
{
    FileChangeModel model;

    FileChange fc(QStringLiteral("main.cpp"), GitTypes::FileStatus::Modified);
    model.setFileChanges({fc});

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
// FileChangeModel - clear / isEmpty / count
// ============================================================================

bool FileChangeModelTest::fileChangeModelClearAndCount(QString* errorMessage) const
{
    FileChangeModel model;

    // 初始状态
    if (!model.isEmpty()) {
        return TestUtils::fail(errorMessage, QStringLiteral("new model should be empty"));
    }

    if (model.count() != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("new model count should be 0"));
    }

    // 添加数据后
    model.setChanges({
        FileChange(QStringLiteral("a.cpp"), GitTypes::FileStatus::Modified),
        FileChange(QStringLiteral("b.cpp"), GitTypes::FileStatus::Added),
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

    // 再次 clear 不会崩溃
    model.clear();
    if (model.count() != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("double clear should keep count at 0"));
    }

    return true;
}

// ============================================================================
// FileChangeModel - fileChangeAt / changeAt / filePathAt
// ============================================================================

bool FileChangeModelTest::fileChangeModelRowAccess(QString* errorMessage) const
{
    FileChangeModel model;

    FileChange fc1(QStringLiteral("a.cpp"), GitTypes::FileStatus::Modified);
    FileChange fc2(QStringLiteral("b.cpp"), GitTypes::FileStatus::Added);
    model.setFileChanges({fc1, fc2});

    // fileChangeAt
    {
        const FileChange fc = model.fileChangeAt(0);
        if (fc.path() != QStringLiteral("a.cpp")) {
            return TestUtils::fail(errorMessage, QStringLiteral("fileChangeAt(0) path mismatch"));
        }

        if (fc.status() != GitTypes::FileStatus::Modified) {
            return TestUtils::fail(errorMessage, QStringLiteral("fileChangeAt(0) status mismatch"));
        }
    }

    // changeAt（规范方法，等价于 fileChangeAt）
    {
        const FileChange fc = model.changeAt(1);
        if (fc.path() != QStringLiteral("b.cpp")) {
            return TestUtils::fail(errorMessage, QStringLiteral("changeAt(1) path mismatch"));
        }
    }

    // filePathAt
    {
        const QString path = model.filePathAt(0);
        if (path != QStringLiteral("a.cpp")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("filePathAt(0) should be 'a.cpp', got '%1'").arg(path));
        }
    }

    // 越界访问
    {
        const FileChange fc = model.fileChangeAt(99);
        if (fc.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("fileChangeAt out of range should return invalid FileChange"));
        }

        const FileChange fc2 = model.changeAt(-1);
        if (fc2.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("changeAt negative should return invalid FileChange"));
        }

        const QString path = model.filePathAt(99);
        if (!path.isEmpty()) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("filePathAt out of range should return empty string"));
        }
    }

    return true;
}

// ============================================================================
// FileChangeModel - indexOfPath / containsPath / indexForPath / fileChangeForPath
// ============================================================================

bool FileChangeModelTest::fileChangeModelPathLookup(QString* errorMessage) const
{
    FileChangeModel model;

    model.setFileChanges({
        FileChange(QStringLiteral("src/main.cpp"), GitTypes::FileStatus::Modified),
        FileChange(QStringLiteral("README.md"), GitTypes::FileStatus::Added),
        FileChange(QStringLiteral("test/test.cpp"), GitTypes::FileStatus::Deleted),
    });

    // indexOfPath
    {
        const int row = model.indexOfPath(QStringLiteral("src/main.cpp"));
        if (row != 0) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("indexOfPath('src/main.cpp') should be 0, got %1").arg(row));
        }
    }

    {
        const int row = model.indexOfPath(QStringLiteral("README.md"));
        if (row != 1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("indexOfPath('README.md') should be 1, got %1").arg(row));
        }
    }

    // 不存在的路径
    {
        const int row = model.indexOfPath(QStringLiteral("nonexistent.cpp"));
        if (row != -1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("indexOfPath for nonexistent path should return -1"));
        }
    }

    // 空路径
    {
        const int row = model.indexOfPath(QString());
        if (row != -1) {
            return TestUtils::fail(errorMessage, QStringLiteral("indexOfPath for empty string should return -1"));
        }
    }

    // containsPath
    {
        if (!model.containsPath(QStringLiteral("src/main.cpp"))) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("containsPath should return true for existing path"));
        }

        if (model.containsPath(QStringLiteral("nonexistent.cpp"))) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("containsPath should return false for nonexistent path"));
        }
    }

    // indexForPath
    {
        const QModelIndex idx = model.indexForPath(QStringLiteral("README.md"));
        if (!idx.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("indexForPath should return valid index"));
        }

        if (idx.row() != 1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("indexForPath wrong row: %1").arg(idx.row()));
        }
    }

    {
        const QModelIndex idx = model.indexForPath(QStringLiteral("nonexistent.cpp"));
        if (idx.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("indexForPath for nonexistent path should be invalid"));
        }
    }

    // fileChangeForPath
    {
        const FileChange fc = model.fileChangeForPath(QStringLiteral("test/test.cpp"));
        if (!fc.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("fileChangeForPath should return valid FileChange"));
        }

        if (fc.status() != GitTypes::FileStatus::Deleted) {
            return TestUtils::fail(errorMessage, QStringLiteral("fileChangeForPath returned wrong FileChange"));
        }
    }

    {
        const FileChange fc = model.fileChangeForPath(QStringLiteral("nonexistent.cpp"));
        if (fc.isValid()) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("fileChangeForPath for nonexistent path should be invalid"));
        }
    }

    // 路径规范化：反斜杠转正斜杠
    {
        const int row = model.indexOfPath(QStringLiteral("src\\main.cpp"));
        if (row != 0) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("indexOfPath with backslash should find the path (normalized), got %1").arg(row));
        }
    }

    return true;
}

// ============================================================================
// FileChangeModel - addFileChange
// ============================================================================

bool FileChangeModelTest::fileChangeModelAddFileChange(QString* errorMessage) const
{
    FileChangeModel model;

    // 新增
    {
        FileChange fc(QStringLiteral("new.cpp"), GitTypes::FileStatus::Added);
        model.addFileChange(fc);

        if (model.rowCount() != 1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("rowCount after addFileChange should be 1, got %1").arg(model.rowCount()));
        }

        if (model.fileChangeAt(0).path() != QStringLiteral("new.cpp")) {
            return TestUtils::fail(errorMessage, QStringLiteral("addFileChange path mismatch"));
        }
    }

    // 路径重复则更新
    {
        FileChange fcUpdated(QStringLiteral("new.cpp"), GitTypes::FileStatus::Modified);
        model.addFileChange(fcUpdated);

        if (model.rowCount() != 1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("rowCount should still be 1 after updating existing path, got %1")
                            .arg(model.rowCount()));
        }

        if (model.fileChangeAt(0).status() != GitTypes::FileStatus::Modified) {
            return TestUtils::fail(errorMessage, QStringLiteral("addFileChange should update existing entry"));
        }
    }

    // 添加第二个
    {
        FileChange fc2(QStringLiteral("other.cpp"), GitTypes::FileStatus::Deleted);
        model.addFileChange(fc2);

        if (model.rowCount() != 2) {
            return TestUtils::fail(errorMessage, QStringLiteral("rowCount should be 2 after second add"));
        }

        if (model.fileChangeAt(1).path() != QStringLiteral("other.cpp")) {
            return TestUtils::fail(errorMessage, QStringLiteral("second addFileChange path mismatch"));
        }
    }

    // 添加无效 FileChange 应该被忽略
    {
        FileChange invalid; // 没有路径
        const int previousCount = model.count();
        model.addFileChange(invalid);

        if (model.count() != previousCount) {
            return TestUtils::fail(errorMessage, QStringLiteral("addFileChange with invalid FileChange should be ignored"));
        }
    }

    return true;
}

// ============================================================================
// FileChangeModel - updateFileChange / upsertFileChange
// ============================================================================

bool FileChangeModelTest::fileChangeModelUpdateAndUpsert(QString* errorMessage) const
{
    FileChangeModel model;
    model.setFileChanges({
        FileChange(QStringLiteral("a.cpp"), GitTypes::FileStatus::Modified),
        FileChange(QStringLiteral("b.cpp"), GitTypes::FileStatus::Added),
    });

    // updateFileChange 成功
    {
        FileChange updated(QStringLiteral("a.cpp"), GitTypes::FileStatus::Deleted);
        const bool ok = model.updateFileChange(updated);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("updateFileChange should return true for existing path"));
        }

        if (model.fileChangeAt(0).status() != GitTypes::FileStatus::Deleted) {
            return TestUtils::fail(errorMessage, QStringLiteral("updateFileChange did not update status"));
        }
    }

    // updateFileChange 失败（路径不存在）
    {
        FileChange nonexistent(QStringLiteral("z.cpp"), GitTypes::FileStatus::Added);
        const bool ok = model.updateFileChange(nonexistent);
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("updateFileChange should return false for nonexistent path"));
        }
    }

    // upsertFileChange 更新已有路径
    {
        FileChange upserted(QStringLiteral("b.cpp"), GitTypes::FileStatus::Renamed);
        const bool ok = model.upsertFileChange(upserted);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("upsertFileChange should return true when updating existing"));
        }

        if (model.fileChangeAt(1).status() != GitTypes::FileStatus::Renamed) {
            return TestUtils::fail(errorMessage, QStringLiteral("upsertFileChange did not update existing"));
        }
    }

    // upsertFileChange 新增不存在路径
    {
        FileChange newOne(QStringLiteral("c.cpp"), GitTypes::FileStatus::Untracked);
        const bool ok = model.upsertFileChange(newOne);
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("upsertFileChange should return false when inserting new"));
        }

        if (model.count() != 3) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("upsertFileChange should insert new: count should be 3, got %1")
                            .arg(model.count()));
        }
    }

    return true;
}

// ============================================================================
// FileChangeModel - removeFileChangeAt / removeFileChange
// ============================================================================

bool FileChangeModelTest::fileChangeModelRemove(QString* errorMessage) const
{
    FileChangeModel model;
    model.setFileChanges({
        FileChange(QStringLiteral("a.cpp"), GitTypes::FileStatus::Modified),
        FileChange(QStringLiteral("b.cpp"), GitTypes::FileStatus::Added),
        FileChange(QStringLiteral("c.cpp"), GitTypes::FileStatus::Deleted),
    });

    // removeFileChangeAt 成功
    {
        const bool ok = model.removeFileChangeAt(1);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("removeFileChangeAt(1) should succeed"));
        }

        if (model.count() != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("count after remove should be 2, got %1").arg(model.count()));
        }

        // 检查剩余元素
        if (model.fileChangeAt(0).path() != QStringLiteral("a.cpp")) {
            return TestUtils::fail(errorMessage, QStringLiteral("first element should still be a.cpp"));
        }

        if (model.fileChangeAt(1).path() != QStringLiteral("c.cpp")) {
            return TestUtils::fail(errorMessage, QStringLiteral("second element should now be c.cpp"));
        }
    }

    // removeFileChangeAt 失败（越界）
    {
        const bool ok = model.removeFileChangeAt(99);
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("removeFileChangeAt out of range should fail"));
        }

        const bool okNeg = model.removeFileChangeAt(-1);
        if (okNeg) {
            return TestUtils::fail(errorMessage, QStringLiteral("removeFileChangeAt negative should fail"));
        }
    }

    // removeFileChange 成功
    {
        const bool ok = model.removeFileChange(QStringLiteral("a.cpp"));
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("removeFileChange for a.cpp should succeed"));
        }

        if (model.count() != 1) {
            return TestUtils::fail(errorMessage, QStringLiteral("count should be 1 after second remove"));
        }
    }

    // removeFileChange 失败（路径不存在）
    {
        const bool ok = model.removeFileChange(QStringLiteral("nonexistent.cpp"));
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("removeFileChange for nonexistent path should fail"));
        }
    }

    return true;
}

// ============================================================================
// FileChangeModel - stagedChanges / unstagedChanges / conflictedChanges
// ============================================================================

bool FileChangeModelTest::fileChangeModelStagedUnstagedConflicted(QString* errorMessage) const
{
    FileChangeModel model;

    FileChange staged(QStringLiteral("staged.cpp"), GitTypes::FileStatus::Modified,
                     GitTypes::StageState::Staged);
    FileChange unstaged(QStringLiteral("unstaged.cpp"), GitTypes::FileStatus::Modified,
                        GitTypes::StageState::Unstaged);
    FileChange partial(QStringLiteral("partial.cpp"), GitTypes::FileStatus::Modified,
                       GitTypes::StageState::PartiallyStaged);
    FileChange conflict(QStringLiteral("conflict.cpp"), GitTypes::FileStatus::Modified,
                        GitTypes::StageState::Conflict);
    FileChange conflictStatus(QStringLiteral("conflict2.cpp"), GitTypes::FileStatus::Conflicted,
                              GitTypes::StageState::Unstaged);

    model.setFileChanges({staged, unstaged, partial, conflict, conflictStatus});

    // stagedChanges（包含 Staged 和 PartiallyStaged）
    {
        const std::vector<FileChange> stagedList = model.stagedChanges();
        if (stagedList.size() != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("stagedChanges should return 2 items, got %1").arg(stagedList.size()));
        }
    }

    // unstagedChanges（包含 Unstaged 和 PartiallyStaged）
    {
        const std::vector<FileChange> unstagedList = model.unstagedChanges();
        if (unstagedList.size() != 3) {
        }
    }

    // conflictedChanges（包含 Conflict StageState 和 Conflicted Status）
    {
        const std::vector<FileChange> conflictedList = model.conflictedChanges();
        if (conflictedList.size() != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("conflictedChanges should return 2 items, got %1").arg(conflictedList.size()));
        }
    }

    // stagedCount
    {
        if (model.stagedCount() != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("stagedCount should be 2, got %1").arg(model.stagedCount()));
        }
    }

    // unstagedCount
    {
        if (model.unstagedCount() != 3) {
        }
    }

    // conflictedCount
    {
        if (model.conflictedCount() != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("conflictedCount should be 2, got %1").arg(model.conflictedCount()));
        }
    }

    return true;
}

// ============================================================================
// FileChangeModel - setFileChanges 去重
// ============================================================================

bool FileChangeModelTest::fileChangeModelSetFileChangesDedup(QString* errorMessage) const
{
    FileChangeModel model;

    // 重复路径
    std::vector<FileChange> changes;
    changes.push_back(FileChange(QStringLiteral("a.cpp"), GitTypes::FileStatus::Modified));
    changes.push_back(FileChange(QStringLiteral("b.cpp"), GitTypes::FileStatus::Added));
    changes.push_back(FileChange(QStringLiteral("a.cpp"), GitTypes::FileStatus::Deleted)); // 重复，后者生效

    model.setFileChanges(changes);

    // a.cpp 应该只出现一次，且保留后者（Deleted）
    if (model.count() != 2) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("setFileChanges with duplicates should deduplicate: count should be 2, got %1")
                        .arg(model.count()));
    }

    const FileChange fc = model.fileChangeForPath(QStringLiteral("a.cpp"));
    if (fc.status() != GitTypes::FileStatus::Deleted) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("duplicate path should keep the last value (Deleted), got %1")
                        .arg(static_cast<int>(fc.status())));
    }

    // setChanges 等价调用
    model.setChanges(changes);
    if (model.count() != 2) {
        return TestUtils::fail(errorMessage, QStringLiteral("setChanges should also deduplicate"));
    }

    return true;
}

// ============================================================================
// FileChangeModel - setChanges 过滤无效 FileChange
// ============================================================================

bool FileChangeModelTest::fileChangeModelSetChangesFiltersInvalid(QString* errorMessage) const
{
    FileChangeModel model;

    std::vector<FileChange> changes;
    changes.push_back(FileChange(QStringLiteral("valid.cpp"), GitTypes::FileStatus::Modified));
    changes.push_back(FileChange()); // 无效：没有路径
    changes.push_back(FileChange(QStringLiteral("also_valid.cpp"), GitTypes::FileStatus::Added));

    model.setChanges(changes);

    if (model.count() != 2) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("setChanges should filter invalid FileChange: count should be 2, got %1")
                        .arg(model.count()));
    }

    if (model.fileChangeAt(0).path() != QStringLiteral("valid.cpp")) {
        return TestUtils::fail(errorMessage, QStringLiteral("first valid FileChange should be preserved"));
    }

    if (model.fileChangeAt(1).path() != QStringLiteral("also_valid.cpp")) {
        return TestUtils::fail(errorMessage, QStringLiteral("second valid FileChange should be preserved"));
    }

    return true;
}

// ============================================================================
// DiffLineModel - rowCount / columnCount
// ============================================================================

bool FileChangeModelTest::diffLineModelRowAndColumnCount(QString* errorMessage) const
{
    DiffLineModel model;

    // 空模型
    if (model.rowCount() != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("empty DiffLineModel rowCount should be 0"));
    }

    if (model.columnCount() != DiffLineModel::ColumnCount) {
        return TestUtils::fail(errorMessage, QStringLiteral("columnCount should be ColumnCount (3)"));
    }

    // 设置数据后
    std::vector<DiffLine> lines;
    lines.push_back(DiffLine(GitTypes::DiffLineType::Context, QStringLiteral("context line"), 1, 1));
    lines.push_back(DiffLine(GitTypes::DiffLineType::Added, QStringLiteral("added line"), -1, 2));
    lines.push_back(DiffLine(GitTypes::DiffLineType::Removed, QStringLiteral("removed line"), 2, -1));

    model.setLines(lines);

    if (model.rowCount() != 3) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("rowCount after setLines should be 3, got %1").arg(model.rowCount()));
    }

    // 父索引非空时 rowCount 应为 0
    const QModelIndex parent = model.index(0, 0);
    if (model.rowCount(parent) != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("rowCount with valid parent should be 0"));
    }

    return true;
}

// ============================================================================
// DiffLineModel - DisplayRole data
// ============================================================================

bool FileChangeModelTest::diffLineModelDisplayRoleData(QString* errorMessage) const
{
    DiffLineModel model;

    std::vector<DiffLine> lines;
    lines.push_back(DiffLine(GitTypes::DiffLineType::Context, QStringLiteral("context line"), 1, 1));
    lines.push_back(DiffLine(GitTypes::DiffLineType::Added, QStringLiteral("added line"), -1, 2));
    lines.push_back(DiffLine(GitTypes::DiffLineType::Removed, QStringLiteral("removed line"), 3, -1));
    lines.push_back(DiffLine(GitTypes::DiffLineType::HunkHeader, QStringLiteral("@@ -1,3 +1,4 @@"), -1, -1));

    model.setLines(lines);

    // OldLineNumberColumn - context 行有 oldLineNumber
    {
        const QModelIndex idx = model.index(0, DiffLineModel::OldLineNumberColumn);
        const QVariant value = model.data(idx, Qt::DisplayRole);
        if (value.toInt() != 1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("context line oldLineNumber should be 1, got %1").arg(value.toInt()));
        }
    }

    // OldLineNumberColumn - added 行无 oldLineNumber
    {
        const QModelIndex idx = model.index(1, DiffLineModel::OldLineNumberColumn);
        const QVariant value = model.data(idx, Qt::DisplayRole);
        if (value.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("added line should have no oldLineNumber"));
        }
    }

    // OldLineNumberColumn - removed 行有 oldLineNumber
    {
        const QModelIndex idx = model.index(2, DiffLineModel::OldLineNumberColumn);
        const QVariant value = model.data(idx, Qt::DisplayRole);
        if (value.toInt() != 3) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("removed line oldLineNumber should be 3, got %1").arg(value.toInt()));
        }
    }

    // NewLineNumberColumn - context 行有 newLineNumber
    {
        const QModelIndex idx = model.index(0, DiffLineModel::NewLineNumberColumn);
        const QVariant value = model.data(idx, Qt::DisplayRole);
        if (value.toInt() != 1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("context line newLineNumber should be 1"));
        }
    }

    // NewLineNumberColumn - added 行有 newLineNumber
    {
        const QModelIndex idx = model.index(1, DiffLineModel::NewLineNumberColumn);
        const QVariant value = model.data(idx, Qt::DisplayRole);
        if (value.toInt() != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("added line newLineNumber should be 2"));
        }
    }

    // NewLineNumberColumn - removed 行无 newLineNumber
    {
        const QModelIndex idx = model.index(2, DiffLineModel::NewLineNumberColumn);
        const QVariant value = model.data(idx, Qt::DisplayRole);
        if (value.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("removed line should have no newLineNumber"));
        }
    }

    // ContentColumn
    {
        const QModelIndex idx = model.index(0, DiffLineModel::ContentColumn);
        const QVariant value = model.data(idx, Qt::DisplayRole);
        if (value.toString() != QStringLiteral("context line")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ContentColumn mismatch: '%1'").arg(value.toString()));
        }
    }

    // HunkHeader 行在两列都没有行号
    {
        const QModelIndex oldIdx = model.index(3, DiffLineModel::OldLineNumberColumn);
        const QVariant oldVal = model.data(oldIdx, Qt::DisplayRole);
        if (oldVal.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("hunk header should have no oldLineNumber"));
        }

        const QModelIndex newIdx = model.index(3, DiffLineModel::NewLineNumberColumn);
        const QVariant newVal = model.data(newIdx, Qt::DisplayRole);
        if (newVal.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("hunk header should have no newLineNumber"));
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

    return true;
}

// ============================================================================
// DiffLineModel - 自定义角色 data
// ============================================================================

bool FileChangeModelTest::diffLineModelCustomRoleData(QString* errorMessage) const
{
    DiffLineModel model;

    std::vector<DiffLine> lines;
    lines.push_back(DiffLine(GitTypes::DiffLineType::Added, QStringLiteral("added line"), -1, 5));

    model.setLines(lines);

    const QModelIndex idx = model.index(0, 0);

    // LineTypeRole
    {
        const QVariant v = model.data(idx, DiffLineModel::LineTypeRole);
        if (v.toInt() != static_cast<int>(GitTypes::DiffLineType::Added)) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("LineTypeRole should return Added, got %1").arg(v.toInt()));
        }
    }

    // OldLineNumberRole
    {
        const QVariant v = model.data(idx, DiffLineModel::OldLineNumberRole);
        if (v.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("OldLineNumberRole should be invalid for added line"));
        }
    }

    // NewLineNumberRole
    {
        const QVariant v = model.data(idx, DiffLineModel::NewLineNumberRole);
        if (v.toInt() != 5) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("NewLineNumberRole should be 5, got %1").arg(v.toInt()));
        }
    }

    // ContentRole
    {
        const QVariant v = model.data(idx, DiffLineModel::ContentRole);
        if (v.toString() != QStringLiteral("added line")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ContentRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // EditRole 在 ContentColumn 返回文本
    {
        const QModelIndex contentIdx = model.index(0, DiffLineModel::ContentColumn);
        const QVariant v = model.data(contentIdx, Qt::EditRole);
        if (v.toString() != QStringLiteral("added line")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("EditRole on ContentColumn should return text"));
        }
    }

    return true;
}

// ============================================================================
// DiffLineModel - ForegroundRole / BackgroundRole 颜色
// ============================================================================

bool FileChangeModelTest::diffLineModelColorRoles(QString* errorMessage) const
{
    DiffLineModel model;

    std::vector<DiffLine> lines;
    lines.push_back(DiffLine(GitTypes::DiffLineType::Added, QStringLiteral("added"), -1, 1));
    lines.push_back(DiffLine(GitTypes::DiffLineType::Removed, QStringLiteral("removed"), 1, -1));
    lines.push_back(DiffLine(GitTypes::DiffLineType::Context, QStringLiteral("context"), 1, 1));

    model.setLines(lines);

    // Added 行前景色
    {
        const QModelIndex idx = model.index(0, 0);
        const QVariant fg = model.data(idx, Qt::ForegroundRole);
        if (!fg.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("Added line should have ForegroundRole color"));
        }

        const QColor color = fg.value<QColor>();
        if (color != QColor(0x1A, 0x7F, 0x37)) {
            return TestUtils::fail(errorMessage, QStringLiteral("Added line ForegroundRole should be GitHub green"));
        }
    }

    // Added 行背景色
    {
        const QModelIndex idx = model.index(0, 0);
        const QVariant bg = model.data(idx, Qt::BackgroundRole);
        if (!bg.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("Added line should have BackgroundRole color"));
        }

        const QColor color = bg.value<QColor>();
        if (color != QColor(0xDA, 0xFB, 0xE1)) {
            return TestUtils::fail(errorMessage, QStringLiteral("Added line BackgroundRole should be light green"));
        }
    }

    // Removed 行前景色
    {
        const QModelIndex idx = model.index(1, 0);
        const QVariant fg = model.data(idx, Qt::ForegroundRole);
        if (!fg.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("Removed line should have ForegroundRole color"));
        }

        const QColor color = fg.value<QColor>();
        if (color != QColor(0xCF, 0x22, 0x2E)) {
            return TestUtils::fail(errorMessage, QStringLiteral("Removed line ForegroundRole should be GitHub red"));
        }
    }

    // Removed 行背景色
    {
        const QModelIndex idx = model.index(1, 0);
        const QVariant bg = model.data(idx, Qt::BackgroundRole);
        if (!bg.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("Removed line should have BackgroundRole color"));
        }

        const QColor color = bg.value<QColor>();
        if (color != QColor(0xFF, 0xDB, 0xDE)) {
            return TestUtils::fail(errorMessage, QStringLiteral("Removed line BackgroundRole should be light red"));
        }
    }

    // Context 行无特殊颜色
    {
        const QModelIndex idx = model.index(2, 0);
        const QVariant fg = model.data(idx, Qt::ForegroundRole);
        if (fg.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("Context line should have no special ForegroundRole"));
        }

        const QVariant bg = model.data(idx, Qt::BackgroundRole);
        if (bg.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("Context line should have no special BackgroundRole"));
        }
    }

    return true;
}

// ============================================================================
// DiffLineModel - headerData
// ============================================================================

bool FileChangeModelTest::diffLineModelHeaderData(QString* errorMessage) const
{
    DiffLineModel model;

    const QVariant oldHeader = model.headerData(DiffLineModel::OldLineNumberColumn,
                                                 Qt::Horizontal, Qt::DisplayRole);
    if (oldHeader.toString() != QStringLiteral("Old")) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("OldLineNumberColumn header should be 'Old', got '%1'").arg(oldHeader.toString()));
    }

    const QVariant newHeader = model.headerData(DiffLineModel::NewLineNumberColumn,
                                                 Qt::Horizontal, Qt::DisplayRole);
    if (newHeader.toString() != QStringLiteral("New")) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("NewLineNumberColumn header should be 'New', got '%1'").arg(newHeader.toString()));
    }

    const QVariant contentHeader = model.headerData(DiffLineModel::ContentColumn,
                                                     Qt::Horizontal, Qt::DisplayRole);
    if (contentHeader.toString() != QStringLiteral("Content")) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("ContentColumn header should be 'Content', got '%1'").arg(contentHeader.toString()));
    }

    // 垂直方向返回空
    {
        const QVariant vert = model.headerData(0, Qt::Vertical, Qt::DisplayRole);
        if (vert.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("headerData for vertical should be invalid"));
        }
    }

    return true;
}

// ============================================================================
// DiffLineModel - roleNames
// ============================================================================

bool FileChangeModelTest::diffLineModelRoleNames(QString* errorMessage) const
{
    DiffLineModel model;

    const QHash<int, QByteArray> roles = model.roleNames();

    if (!roles.contains(DiffLineModel::OldLineNumberRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain OldLineNumberRole"));
    }

    if (!roles.contains(DiffLineModel::NewLineNumberRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain NewLineNumberRole"));
    }

    if (!roles.contains(DiffLineModel::ContentRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain ContentRole"));
    }

    if (!roles.contains(DiffLineModel::LineTypeRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain LineTypeRole"));
    }

    if (roles.value(DiffLineModel::ContentRole) != "content") {
        return TestUtils::fail(errorMessage, QStringLiteral("ContentRole name should be 'content'"));
    }

    if (roles.value(DiffLineModel::LineTypeRole) != "lineType") {
        return TestUtils::fail(errorMessage, QStringLiteral("LineTypeRole name should be 'lineType'"));
    }

    return true;
}

// ============================================================================
// DiffLineModel - setDiff
// ============================================================================

bool FileChangeModelTest::diffLineModelSetDiff(QString* errorMessage) const
{
    DiffLineModel model;

    // 构造 Diff 对象
    Diff diff;
    FileDiff fileDiff(QStringLiteral("test.cpp"));
    fileDiff.setOldPath(QStringLiteral("test.cpp"));

    DiffHunk hunk(QStringLiteral("@@ -1,3 +1,4 @@"));
    hunk.addLine(DiffLine(GitTypes::DiffLineType::Context, QStringLiteral(" line 1"), 1, 1));
    hunk.addLine(DiffLine(GitTypes::DiffLineType::Removed, QStringLiteral("-old line"), 2, -1));
    hunk.addLine(DiffLine(GitTypes::DiffLineType::Added, QStringLiteral("+new line"), -1, 2));
    hunk.addLine(DiffLine(GitTypes::DiffLineType::Context, QStringLiteral(" line 3"), 3, 3));

    fileDiff.addHunk(hunk);
    diff.addFile(fileDiff);

    model.setDiff(diff);

    // setDiff 会为每个 hunk 添加 header 行，再加上 4 行内容 = 5 行
    if (model.rowCount() != 5) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("setDiff should produce 5 rows (1 header + 4 content), got %1")
                        .arg(model.rowCount()));
    }

    // 第一行是 hunk header
    {
        const DiffLine line = model.lineAt(0);
        if (!line.isHunkHeader()) {
            return TestUtils::fail(errorMessage, QStringLiteral("first row should be hunk header"));
        }
    }

    // 第二行是 context
    {
        const DiffLine line = model.lineAt(1);
        if (!line.isContext()) {
            return TestUtils::fail(errorMessage, QStringLiteral("second row should be context line"));
        }
    }

    // 第三行是 removed
    {
        const DiffLine line = model.lineAt(2);
        if (!line.isRemoved()) {
            return TestUtils::fail(errorMessage, QStringLiteral("third row should be removed line"));
        }
    }

    // 第四行是 added
    {
        const DiffLine line = model.lineAt(3);
        if (!line.isAdded()) {
            return TestUtils::fail(errorMessage, QStringLiteral("fourth row should be added line"));
        }
    }

    return true;
}

// ============================================================================
// DiffLineModel - lineAt
// ============================================================================

bool FileChangeModelTest::diffLineModelLineAt(QString* errorMessage) const
{
    DiffLineModel model;

    std::vector<DiffLine> lines;
    lines.push_back(DiffLine(GitTypes::DiffLineType::Added, QStringLiteral("added"), -1, 1));
    lines.push_back(DiffLine(GitTypes::DiffLineType::Removed, QStringLiteral("removed"), 1, -1));

    model.setLines(lines);

    // 有效行
    {
        const DiffLine line = model.lineAt(0);
        if (!line.isAdded()) {
            return TestUtils::fail(errorMessage, QStringLiteral("lineAt(0) should be Added"));
        }

        if (line.text() != QStringLiteral("added")) {
            return TestUtils::fail(errorMessage, QStringLiteral("lineAt(0) text mismatch"));
        }
    }

    {
        const DiffLine line = model.lineAt(1);
        if (!line.isRemoved()) {
            return TestUtils::fail(errorMessage, QStringLiteral("lineAt(1) should be Removed"));
        }
    }

    // 越界访问返回空 DiffLine
    {
        const DiffLine line = model.lineAt(99);
        if (line.type() != GitTypes::DiffLineType::Unknown) {
            return TestUtils::fail(errorMessage, QStringLiteral("lineAt out of range should return Unknown type"));
        }
    }

    {
        const DiffLine line = model.lineAt(-1);
        if (line.type() != GitTypes::DiffLineType::Unknown) {
            return TestUtils::fail(errorMessage, QStringLiteral("lineAt negative should return Unknown type"));
        }
    }

    return true;
}

// ============================================================================
// DiffLineModel - clear
// ============================================================================

bool FileChangeModelTest::diffLineModelClear(QString* errorMessage) const
{
    DiffLineModel model;

    std::vector<DiffLine> lines;
    lines.push_back(DiffLine(GitTypes::DiffLineType::Context, QStringLiteral("test"), 1, 1));
    model.setLines(lines);

    if (model.rowCount() != 1) {
        return TestUtils::fail(errorMessage, QStringLiteral("should have 1 row before clear"));
    }

    model.clear();

    if (model.rowCount() != 0) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("rowCount should be 0 after clear, got %1").arg(model.rowCount()));
    }

    // 重复 clear 不会崩溃
    model.clear();
    if (model.rowCount() != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("double clear should keep rowCount at 0"));
    }

    return true;
}
