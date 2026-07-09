#include "BranchListModelTest.h"
#include "test/TestUtils.h"

#include "domain/branch.h"
#include "domain/gittypes.h"
#include "domain/repository.h"
#include "models/branchlistmodel.h"
#include "models/repositorylistmodel.h"

#include <QDateTime>
#include <QModelIndex>

// ============================================================================
// 辅助函数
// ============================================================================

namespace {

Repository makeRepository(const QString& localPath, const QString& name = QString())
{
    Repository repo;
    repo.setLocalPath(localPath);
    if (!name.isEmpty()) {
        repo.setName(name);
    }
    repo.setState(GitTypes::RepositoryState::Ready);
    return repo;
}

} // anonymous namespace

// ============================================================================
// 构造
// ============================================================================

BranchListModelTest::BranchListModelTest() = default;

// ============================================================================
// runAll
// ============================================================================

bool BranchListModelTest::runAll(QString* errorMessage)
{
    // --- BranchListModel 测试 ---
    if (!branchListModelRowCount(errorMessage)) {
        return false;
    }

    if (!branchListModelData(errorMessage)) {
        return false;
    }

    if (!branchListModelRoleNames(errorMessage)) {
        return false;
    }

    if (!branchListModelBranchAt(errorMessage)) {
        return false;
    }

    if (!branchListModelClear(errorMessage)) {
        return false;
    }

    if (!branchListModelSetBranchesReplaces(errorMessage)) {
        return false;
    }

    // --- RepositoryListModel 测试 ---
    if (!repositoryListModelRowCount(errorMessage)) {
        return false;
    }

    if (!repositoryListModelData(errorMessage)) {
        return false;
    }

    if (!repositoryListModelCustomRoleData(errorMessage)) {
        return false;
    }

    if (!repositoryListModelRoleNames(errorMessage)) {
        return false;
    }

    if (!repositoryListModelSetData(errorMessage)) {
        return false;
    }

    if (!repositoryListModelFlags(errorMessage)) {
        return false;
    }

    if (!repositoryListModelClearAndCount(errorMessage)) {
        return false;
    }

    if (!repositoryListModelAddRepository(errorMessage)) {
        return false;
    }

    if (!repositoryListModelUpdateAndUpsert(errorMessage)) {
        return false;
    }

    if (!repositoryListModelRemove(errorMessage)) {
        return false;
    }

    if (!repositoryListModelRepositoryAt(errorMessage)) {
        return false;
    }

    if (!repositoryListModelPathLookup(errorMessage)) {
        return false;
    }

    if (!repositoryListModelSetFavorite(errorMessage)) {
        return false;
    }

    if (!repositoryListModelRepositoriesGetter(errorMessage)) {
        return false;
    }

    if (!repositoryListModelSetRepositoriesFiltersInvalid(errorMessage)) {
        return false;
    }

    return true;
}

// ============================================================================
// BranchListModel - rowCount
// ============================================================================

bool BranchListModelTest::branchListModelRowCount(QString* errorMessage) const
{
    BranchListModel model;

    // 空模型
    if (model.rowCount() != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("empty BranchListModel rowCount should be 0"));
    }

    // 设置数据后
    std::vector<Branch> branches;
    branches.push_back(Branch(QStringLiteral("main")));
    branches.push_back(Branch(QStringLiteral("develop")));
    branches.push_back(Branch(QStringLiteral("feature/test"), GitTypes::BranchType::Local));

    model.setBranches(branches);

    if (model.rowCount() != 3) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("rowCount after setBranches should be 3, got %1").arg(model.rowCount()));
    }

    // 父索引非空时 rowCount 应为 0
    const QModelIndex parent = model.index(0);
    if (model.rowCount(parent) != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("rowCount with valid parent should be 0"));
    }

    return true;
}

// ============================================================================
// BranchListModel - data
// ============================================================================

bool BranchListModelTest::branchListModelData(QString* errorMessage) const
{
    BranchListModel model;

    Branch localBranch(QStringLiteral("main"), GitTypes::BranchType::Local);
    localBranch.setCurrent(true);

    Branch remoteBranch(QStringLiteral("origin/develop"), GitTypes::BranchType::Remote);

    model.setBranches({localBranch, remoteBranch});

    // --- 本地分支 ---
    const QModelIndex localIdx = model.index(0);

    // DisplayRole 返回 displayName
    {
        const QVariant v = model.data(localIdx, Qt::DisplayRole);
        if (v.toString() != QStringLiteral("main")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("local branch DisplayRole should be 'main', got '%1'")
                            .arg(v.toString()));
        }
    }

    // NameRole 返回 displayName
    {
        const QVariant v = model.data(localIdx, BranchListModel::NameRole);
        if (v.toString() != QStringLiteral("main")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("local branch NameRole should be 'main', got '%1'")
                            .arg(v.toString()));
        }
    }

    // IsCurrentRole
    {
        const QVariant v = model.data(localIdx, BranchListModel::IsCurrentRole);
        if (v.toBool() != true) {
            return TestUtils::fail(errorMessage, QStringLiteral("current branch should have IsCurrentRole == true"));
        }
    }

    // IsRemoteRole
    {
        const QVariant v = model.data(localIdx, BranchListModel::IsRemoteRole);
        if (v.toBool() != false) {
            return TestUtils::fail(errorMessage, QStringLiteral("local branch should have IsRemoteRole == false"));
        }
    }

    // ToolTipRole 返回 fullName，若无则返回 name
    {
        const QVariant v = model.data(localIdx, Qt::ToolTipRole);
        if (v.toString() != QStringLiteral("main")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ToolTipRole for local branch mismatch: '%1'").arg(v.toString()));
        }
    }

    // --- 远程分支 ---
    const QModelIndex remoteIdx = model.index(1);

    // DisplayRole
    {
        const QVariant v = model.data(remoteIdx, Qt::DisplayRole);
        if (v.toString() != QStringLiteral("origin/develop")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("remote branch DisplayRole should be 'origin/develop', got '%1'")
                            .arg(v.toString()));
        }
    }

    // IsCurrentRole - 远程分支默认不是当前分支
    {
        const QVariant v = model.data(remoteIdx, BranchListModel::IsCurrentRole);
        if (v.toBool() != false) {
            return TestUtils::fail(errorMessage, QStringLiteral("remote branch should default to not current"));
        }
    }

    // IsRemoteRole
    {
        const QVariant v = model.data(remoteIdx, BranchListModel::IsRemoteRole);
        if (v.toBool() != true) {
            return TestUtils::fail(errorMessage, QStringLiteral("remote branch should have IsRemoteRole == true"));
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
        const QVariant v = model.data(localIdx, Qt::UserRole + 9999);
        if (v.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("data() with unsupported role should return invalid QVariant"));
        }
    }

    return true;
}

// ============================================================================
// BranchListModel - roleNames
// ============================================================================

bool BranchListModelTest::branchListModelRoleNames(QString* errorMessage) const
{
    BranchListModel model;

    const QHash<int, QByteArray> roles = model.roleNames();

    if (!roles.contains(BranchListModel::NameRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain NameRole"));
    }

    if (!roles.contains(BranchListModel::IsCurrentRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain IsCurrentRole"));
    }

    if (!roles.contains(BranchListModel::IsRemoteRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain IsRemoteRole"));
    }

    if (roles.value(BranchListModel::NameRole) != "name") {
        return TestUtils::fail(errorMessage, QStringLiteral("NameRole name should be 'name'"));
    }

    if (roles.value(BranchListModel::IsCurrentRole) != "isCurrent") {
        return TestUtils::fail(errorMessage, QStringLiteral("IsCurrentRole name should be 'isCurrent'"));
    }

    if (roles.value(BranchListModel::IsRemoteRole) != "isRemote") {
        return TestUtils::fail(errorMessage, QStringLiteral("IsRemoteRole name should be 'isRemote'"));
    }

    return true;
}

// ============================================================================
// BranchListModel - branchAt / branchNameAt
// ============================================================================

bool BranchListModelTest::branchListModelBranchAt(QString* errorMessage) const
{
    BranchListModel model;

    Branch b1(QStringLiteral("main"), GitTypes::BranchType::Local);
    b1.setCurrent(true);

    Branch b2(QStringLiteral("origin/develop"), GitTypes::BranchType::Remote);

    model.setBranches({b1, b2});

    // branchAt 有效行
    {
        const Branch branch = model.branchAt(0);
        if (branch.name() != QStringLiteral("main")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("branchAt(0) name mismatch: '%1'").arg(branch.name()));
        }

        if (!branch.isCurrent()) {
            return TestUtils::fail(errorMessage, QStringLiteral("branchAt(0) should be current"));
        }

        if (!branch.isLocal()) {
            return TestUtils::fail(errorMessage, QStringLiteral("branchAt(0) should be local"));
        }
    }

    {
        const Branch branch = model.branchAt(1);
        if (branch.name() != QStringLiteral("origin/develop")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("branchAt(1) name mismatch: '%1'").arg(branch.name()));
        }

        if (!branch.isRemote()) {
            return TestUtils::fail(errorMessage, QStringLiteral("branchAt(1) should be remote"));
        }
    }

    // branchNameAt
    {
        const QString name = model.branchNameAt(0);
        if (name != QStringLiteral("main")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("branchNameAt(0) should be 'main', got '%1'").arg(name));
        }
    }

    // 越界访问
    {
        const Branch branch = model.branchAt(99);
        if (branch.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("branchAt out of range should return invalid Branch"));
        }

        const QString name = model.branchNameAt(99);
        if (!name.isEmpty()) {
            return TestUtils::fail(errorMessage, QStringLiteral("branchNameAt out of range should return empty string"));
        }
    }

    {
        const Branch branch = model.branchAt(-1);
        if (branch.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("branchAt negative should return invalid Branch"));
        }
    }

    return true;
}

// ============================================================================
// BranchListModel - clear
// ============================================================================

bool BranchListModelTest::branchListModelClear(QString* errorMessage) const
{
    BranchListModel model;

    model.setBranches({
        Branch(QStringLiteral("main")),
        Branch(QStringLiteral("develop")),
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
// BranchListModel - setBranches 替换
// ============================================================================

bool BranchListModelTest::branchListModelSetBranchesReplaces(QString* errorMessage) const
{
    BranchListModel model;

    model.setBranches({
        Branch(QStringLiteral("old1")),
        Branch(QStringLiteral("old2")),
    });

    // 完全替换
    model.setBranches({
        Branch(QStringLiteral("new1")),
        Branch(QStringLiteral("new2")),
        Branch(QStringLiteral("new3")),
    });

    if (model.rowCount() != 3) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("setBranches should completely replace: count should be 3, got %1")
                        .arg(model.rowCount()));
    }

    if (model.branchNameAt(0) != QStringLiteral("new1")) {
        return TestUtils::fail(errorMessage, QStringLiteral("first branch after replace mismatch"));
    }

    if (model.branchNameAt(2) != QStringLiteral("new3")) {
        return TestUtils::fail(errorMessage, QStringLiteral("third branch after replace mismatch"));
    }

    // 设置为空列表
    model.setBranches({});
    if (model.rowCount() != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("setBranches with empty list should clear model"));
    }

    return true;
}

// ============================================================================
// RepositoryListModel - rowCount
// ============================================================================

bool BranchListModelTest::repositoryListModelRowCount(QString* errorMessage) const
{
    RepositoryListModel model;

    // 空模型
    if (model.rowCount() != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("empty RepositoryListModel rowCount should be 0"));
    }

    // 设置数据后
    model.setRepositories({
        makeRepository(QStringLiteral("C:/projects/repo1"), QStringLiteral("repo1")),
        makeRepository(QStringLiteral("C:/projects/repo2"), QStringLiteral("repo2")),
    });

    if (model.rowCount() != 2) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("rowCount after setRepositories should be 2, got %1").arg(model.rowCount()));
    }

    // 父索引非空时 rowCount 应为 0
    const QModelIndex parent = model.index(0);
    if (model.rowCount(parent) != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("rowCount with valid parent should be 0"));
    }

    return true;
}

// ============================================================================
// RepositoryListModel - DisplayRole / 基本自定义角色 data
// ============================================================================

bool BranchListModelTest::repositoryListModelData(QString* errorMessage) const
{
    RepositoryListModel model;

    Repository repo(QStringLiteral("C:/projects/my-repo"), QStringLiteral("my-repo"));
    repo.setCurrentBranch(QStringLiteral("main"));
    repo.setState(GitTypes::RepositoryState::Ready);

    model.setRepositories({repo});

    const QModelIndex idx = model.index(0);

    // DisplayRole 返回 displayName
    {
        const QVariant v = model.data(idx, Qt::DisplayRole);
        if (v.toString() != QStringLiteral("my-repo")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("DisplayRole should be 'my-repo', got '%1'").arg(v.toString()));
        }
    }

    // NameRole 返回 displayName
    {
        const QVariant v = model.data(idx, RepositoryListModel::NameRole);
        if (v.toString() != QStringLiteral("my-repo")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("NameRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // DisplayNameRole 返回 displayName
    {
        const QVariant v = model.data(idx, RepositoryListModel::DisplayNameRole);
        if (v.toString() != QStringLiteral("my-repo")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("DisplayNameRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // EditRole 返回 name
    {
        const QVariant v = model.data(idx, Qt::EditRole);
        if (v.toString() != QStringLiteral("my-repo")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("EditRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // ToolTipRole 返回 localPath
    {
        const QVariant v = model.data(idx, Qt::ToolTipRole);
        if (!v.toString().contains(QStringLiteral("my-repo"))) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ToolTipRole should contain path, got '%1'").arg(v.toString()));
        }
    }

    // PathRole 返回 localPath
    {
        const QVariant v = model.data(idx, RepositoryListModel::PathRole);
        if (!v.toString().contains(QStringLiteral("my-repo"))) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("PathRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // CurrentBranchRole
    {
        const QVariant v = model.data(idx, RepositoryListModel::CurrentBranchRole);
        if (v.toString() != QStringLiteral("main")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("CurrentBranchRole should be 'main', got '%1'").arg(v.toString()));
        }
    }

    // CheckStateRole（FavoriteRole 对应的 Qt 角色）
    {
        const QVariant v = model.data(idx, Qt::CheckStateRole);
        if (v.toInt() != Qt::Unchecked) {
            return TestUtils::fail(errorMessage, QStringLiteral("default CheckStateRole should be Unchecked"));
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

    return true;
}

// ============================================================================
// RepositoryListModel - 扩展角色 data
// ============================================================================

bool BranchListModelTest::repositoryListModelCustomRoleData(QString* errorMessage) const
{
    RepositoryListModel model;

    Repository repo(QStringLiteral("C:/projects/my-repo"), QStringLiteral("my-repo"));
    repo.setId(QStringLiteral("custom-id-123"));
    repo.setCurrentBranch(QStringLiteral("develop"));
    repo.setDefaultBranch(QStringLiteral("main"));
    repo.setRemoteName(QStringLiteral("origin"));
    repo.setRemoteUrl(QStringLiteral("https://github.com/user/my-repo.git"));
    repo.setState(GitTypes::RepositoryState::Ready);
    repo.setLastOpenedAt(QDateTime(QDate(2025, 6, 1), QTime(12, 0, 0)));
    repo.setFavorite(true);

    model.setRepositories({repo});

    const QModelIndex idx = model.index(0);

    // RepositoryRole
    {
        const QVariant v = model.data(idx, RepositoryListModel::RepositoryRole);
        if (!v.canConvert<Repository>()) {
            return TestUtils::fail(errorMessage, QStringLiteral("RepositoryRole should return a Repository"));
        }
        const Repository retrieved = v.value<Repository>();
        if (retrieved.name() != QStringLiteral("my-repo")) {
            return TestUtils::fail(errorMessage, QStringLiteral("RepositoryRole returned wrong repository"));
        }
    }

    // IdRole
    {
        const QVariant v = model.data(idx, RepositoryListModel::IdRole);
        if (v.toString() != QStringLiteral("custom-id-123")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("IdRole mismatch: '%1'").arg(v.toString()));
        }
    }

    // DefaultBranchRole
    {
        const QVariant v = model.data(idx, RepositoryListModel::DefaultBranchRole);
        if (v.toString() != QStringLiteral("main")) {
            return TestUtils::fail(errorMessage, QStringLiteral("DefaultBranchRole mismatch"));
        }
    }

    // RemoteNameRole
    {
        const QVariant v = model.data(idx, RepositoryListModel::RemoteNameRole);
        if (v.toString() != QStringLiteral("origin")) {
            return TestUtils::fail(errorMessage, QStringLiteral("RemoteNameRole mismatch"));
        }
    }

    // RemoteUrlRole
    {
        const QVariant v = model.data(idx, RepositoryListModel::RemoteUrlRole);
        if (v.toString() != QStringLiteral("https://github.com/user/my-repo.git")) {
            return TestUtils::fail(errorMessage, QStringLiteral("RemoteUrlRole mismatch"));
        }
    }

    // ProviderRole
    {
        const QVariant v = model.data(idx, RepositoryListModel::ProviderRole);
        if (v.toInt() != static_cast<int>(GitTypes::RemoteProvider::GitHub)) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ProviderRole should be GitHub (%1), got %2")
                            .arg(static_cast<int>(GitTypes::RemoteProvider::GitHub)).arg(v.toInt()));
        }
    }

    // ProviderTextRole
    {
        const QVariant v = model.data(idx, RepositoryListModel::ProviderTextRole);
        if (v.toString() != QStringLiteral("GitHub")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ProviderTextRole should be 'GitHub', got '%1'").arg(v.toString()));
        }
    }

    // StateRole
    {
        const QVariant v = model.data(idx, RepositoryListModel::StateRole);
        if (v.toInt() != static_cast<int>(GitTypes::RepositoryState::Ready)) {
            return TestUtils::fail(errorMessage, QStringLiteral("StateRole mismatch"));
        }
    }

    // StateTextRole
    {
        const QVariant v = model.data(idx, RepositoryListModel::StateTextRole);
        if (v.toString() != QStringLiteral("Ready")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("StateTextRole should be 'Ready', got '%1'").arg(v.toString()));
        }
    }

    // LastOpenedAtRole
    {
        const QVariant v = model.data(idx, RepositoryListModel::LastOpenedAtRole);
        if (!v.canConvert<QDateTime>()) {
            return TestUtils::fail(errorMessage, QStringLiteral("LastOpenedAtRole should return QDateTime"));
        }
    }

    // FavoriteRole
    {
        const QVariant v = model.data(idx, RepositoryListModel::FavoriteRole);
        if (v.toBool() != true) {
            return TestUtils::fail(errorMessage, QStringLiteral("FavoriteRole should be true"));
        }
    }

    // ValidRole - Ready 状态的仓库是有效的
    {
        const QVariant v = model.data(idx, RepositoryListModel::ValidRole);
        if (v.toBool() != true) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ValidRole should be true for Ready repository"));
        }
    }

    // MissingRole
    {
        const QVariant v = model.data(idx, RepositoryListModel::MissingRole);
        if (v.toBool() != false) {
            return TestUtils::fail(errorMessage, QStringLiteral("MissingRole should be false for Ready repository"));
        }
    }

    // HasRemoteRole
    {
        const QVariant v = model.data(idx, RepositoryListModel::HasRemoteRole);
        if (v.toBool() != true) {
            return TestUtils::fail(errorMessage, QStringLiteral("HasRemoteRole should be true when remoteUrl is set"));
        }
    }

    // 无远程的仓库
    {
        Repository localRepo(QStringLiteral("C:/projects/local-only"), QStringLiteral("local"));
        localRepo.setState(GitTypes::RepositoryState::Ready);
        model.setRepositories({localRepo});

        const QModelIndex localIdx = model.index(0);
        const QVariant v = model.data(localIdx, RepositoryListModel::HasRemoteRole);
        if (v.toBool() != false) {
            return TestUtils::fail(errorMessage, QStringLiteral("HasRemoteRole should be false without remote"));
        }

        const QVariant validV = model.data(localIdx, RepositoryListModel::ValidRole);
        if (validV.toBool() != true) {
            return TestUtils::fail(errorMessage, QStringLiteral("ValidRole should be true for Ready repo"));
        }
    }

    // 无效仓库（State 不是 Ready）
    {
        Repository badRepo(QStringLiteral("C:/projects/bad"), QStringLiteral("bad"));
        badRepo.setState(GitTypes::RepositoryState::NotGitRepository);
        model.setRepositories({badRepo});

        const QModelIndex badIdx = model.index(0);
        const QVariant v = model.data(badIdx, RepositoryListModel::ValidRole);
        if (v.toBool() != false) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("ValidRole should be false for NotGitRepository state"));
        }
    }

    // Missing 状态
    {
        Repository missingRepo(QStringLiteral("C:/projects/gone"), QStringLiteral("gone"));
        missingRepo.setState(GitTypes::RepositoryState::Missing);
        model.setRepositories({missingRepo});

        const QModelIndex missingIdx = model.index(0);
        const QVariant v = model.data(missingIdx, RepositoryListModel::MissingRole);
        if (v.toBool() != true) {
            return TestUtils::fail(errorMessage, QStringLiteral("MissingRole should be true for Missing state"));
        }
    }

    return true;
}

// ============================================================================
// RepositoryListModel - roleNames
// ============================================================================

bool BranchListModelTest::repositoryListModelRoleNames(QString* errorMessage) const
{
    RepositoryListModel model;

    const QHash<int, QByteArray> roles = model.roleNames();

    if (!roles.contains(RepositoryListModel::NameRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain NameRole"));
    }

    if (!roles.contains(RepositoryListModel::PathRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain PathRole"));
    }

    if (!roles.contains(RepositoryListModel::CurrentBranchRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain CurrentBranchRole"));
    }

    if (!roles.contains(RepositoryListModel::RepositoryRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain RepositoryRole"));
    }

    if (!roles.contains(RepositoryListModel::FavoriteRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain FavoriteRole"));
    }

    if (!roles.contains(RepositoryListModel::ValidRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain ValidRole"));
    }

    if (!roles.contains(RepositoryListModel::HasRemoteRole)) {
        return TestUtils::fail(errorMessage, QStringLiteral("roleNames should contain HasRemoteRole"));
    }

    if (roles.value(RepositoryListModel::NameRole) != "name") {
        return TestUtils::fail(errorMessage, QStringLiteral("NameRole name should be 'name'"));
    }

    if (roles.value(RepositoryListModel::PathRole) != "path") {
        return TestUtils::fail(errorMessage, QStringLiteral("PathRole name should be 'path'"));
    }

    return true;
}

// ============================================================================
// RepositoryListModel - setData
// ============================================================================

bool BranchListModelTest::repositoryListModelSetData(QString* errorMessage) const
{
    RepositoryListModel model;

    Repository repo(QStringLiteral("C:/projects/test-repo"), QStringLiteral("test-repo"));
    repo.setState(GitTypes::RepositoryState::Ready);
    model.setRepositories({repo});

    const QModelIndex idx = model.index(0);

    // 通过 NameRole 修改名称
    {
        const bool ok = model.setData(idx, QStringLiteral("renamed-repo"),
                                       RepositoryListModel::NameRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with NameRole should succeed"));
        }

        const QVariant name = model.data(idx, RepositoryListModel::NameRole);
        if (name.toString() != QStringLiteral("renamed-repo")) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("setData NameRole not applied: '%1'").arg(name.toString()));
        }
    }

    // EditRole 等同于 NameRole
    {
        const bool ok = model.setData(idx, QStringLiteral("edit-name"), Qt::EditRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with EditRole should succeed"));
        }
    }

    // 通过 FavoriteRole 设置收藏
    {
        const bool ok = model.setData(idx, true, RepositoryListModel::FavoriteRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with FavoriteRole should succeed"));
        }

        const QVariant fav = model.data(idx, RepositoryListModel::FavoriteRole);
        if (fav.toBool() != true) {
            return TestUtils::fail(errorMessage, QStringLiteral("FavoriteRole setData not applied"));
        }
    }

    // CheckStateRole 设置收藏（先重置为 false，确保变化有意义）
    {
        // 先取消收藏，再通过 CheckStateRole 设置
        model.setData(idx, false, RepositoryListModel::FavoriteRole);

        const bool ok = model.setData(idx, Qt::Checked, Qt::CheckStateRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with CheckStateRole should succeed"));
        }

        const QVariant fav = model.data(idx, RepositoryListModel::FavoriteRole);
        if (fav.toBool() != true) {
            return TestUtils::fail(errorMessage, QStringLiteral("CheckStateRole should set favorite"));
        }

        // Uncheck 取消收藏
        model.setData(idx, Qt::Unchecked, Qt::CheckStateRole);
        const QVariant unfav = model.data(idx, RepositoryListModel::FavoriteRole);
        if (unfav.toBool() != false) {
            return TestUtils::fail(errorMessage, QStringLiteral("Uncheck should unset favorite"));
        }
    }

    // 通过 CurrentBranchRole 修改当前分支
    {
        const bool ok = model.setData(idx, QStringLiteral("develop"),
                                       RepositoryListModel::CurrentBranchRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with CurrentBranchRole should succeed"));
        }

        const QVariant branch = model.data(idx, RepositoryListModel::CurrentBranchRole);
        if (branch.toString() != QStringLiteral("develop")) {
            return TestUtils::fail(errorMessage, QStringLiteral("CurrentBranchRole setData not applied"));
        }
    }

    // 通过 DefaultBranchRole 修改默认分支
    {
        const bool ok = model.setData(idx, QStringLiteral("main"),
                                       RepositoryListModel::DefaultBranchRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with DefaultBranchRole should succeed"));
        }
    }

    // 通过 RemoteNameRole 修改远程名
    {
        const bool ok = model.setData(idx, QStringLiteral("upstream"),
                                       RepositoryListModel::RemoteNameRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with RemoteNameRole should succeed"));
        }
    }

    // 通过 RemoteUrlRole 修改远程 URL（会自动设置 provider）
    {
        const bool ok = model.setData(idx, QStringLiteral("https://gitlab.com/group/repo.git"),
                                       RepositoryListModel::RemoteUrlRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with RemoteUrlRole should succeed"));
        }

        const QVariant provider = model.data(idx, RepositoryListModel::ProviderRole);
        if (provider.toInt() != static_cast<int>(GitTypes::RemoteProvider::GitLab)) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("RemoteUrlRole should auto-detect provider as GitLab, got %1")
                            .arg(provider.toInt()));
        }
    }

    // 通过 ProviderRole 直接设置
    {
        const bool ok = model.setData(idx,
                                       static_cast<int>(GitTypes::RemoteProvider::Bitbucket),
                                       RepositoryListModel::ProviderRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with ProviderRole should succeed"));
        }
    }

    // 通过 StateRole 修改状态
    {
        const bool ok = model.setData(idx,
                                       static_cast<int>(GitTypes::RepositoryState::BareRepository),
                                       RepositoryListModel::StateRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with StateRole should succeed"));
        }
    }

    // 通过 LastOpenedAtRole 修改最近打开时间
    {
        const QDateTime dt(QDate(2026, 7, 9), QTime(15, 30, 0));
        const bool ok = model.setData(idx, dt, RepositoryListModel::LastOpenedAtRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with LastOpenedAtRole should succeed"));
        }
    }

    // 通过 RepositoryRole 整体替换
    {
        Repository replacement(QStringLiteral("C:/projects/replaced"), QStringLiteral("replaced"));
        replacement.setState(GitTypes::RepositoryState::Ready);

        const QVariant var = QVariant::fromValue(replacement);
        const bool ok = model.setData(idx, var, RepositoryListModel::RepositoryRole);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with RepositoryRole should succeed"));
        }

        const QVariant name = model.data(idx, RepositoryListModel::NameRole);
        if (name.toString() != QStringLiteral("replaced")) {
            return TestUtils::fail(errorMessage, QStringLiteral("RepositoryRole replacement not applied"));
        }
    }

    // 无效索引
    {
        const QModelIndex invalidIdx;
        const bool ok = model.setData(invalidIdx, QStringLiteral("x"),
                                       RepositoryListModel::NameRole);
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

    // 无变化不触发更新
    {
        const QVariant currentName = model.data(idx, RepositoryListModel::NameRole);
        const bool ok = model.setData(idx, currentName, RepositoryListModel::NameRole);
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setData with no change should return false"));
        }
    }

    return true;
}

// ============================================================================
// RepositoryListModel - flags
// ============================================================================

bool BranchListModelTest::repositoryListModelFlags(QString* errorMessage) const
{
    RepositoryListModel model;

    Repository repo(QStringLiteral("C:/projects/test"), QStringLiteral("test"));
    model.setRepositories({repo});

    const QModelIndex idx = model.index(0);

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

    if (!(f & Qt::ItemIsUserCheckable)) {
        return TestUtils::fail(errorMessage, QStringLiteral("flags should include ItemIsUserCheckable"));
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
        const QModelIndex outOfRange = model.index(99);
        if (model.flags(outOfRange) != Qt::NoItemFlags) {
            return TestUtils::fail(errorMessage, QStringLiteral("flags for out-of-range row should be NoItemFlags"));
        }
    }

    return true;
}

// ============================================================================
// RepositoryListModel - clear / isEmpty / count
// ============================================================================

bool BranchListModelTest::repositoryListModelClearAndCount(QString* errorMessage) const
{
    RepositoryListModel model;

    // 初始状态
    if (!model.isEmpty()) {
        return TestUtils::fail(errorMessage, QStringLiteral("new model should be empty"));
    }

    if (model.count() != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("new model count should be 0"));
    }

    // 添加数据
    model.setRepositories({
        makeRepository(QStringLiteral("C:/r1")),
        makeRepository(QStringLiteral("C:/r2")),
        makeRepository(QStringLiteral("C:/r3")),
    });

    if (model.isEmpty()) {
        return TestUtils::fail(errorMessage, QStringLiteral("model with data should not be empty"));
    }

    if (model.count() != 3) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("count should be 3, got %1").arg(model.count()));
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

    // 再次 clear 不崩溃
    model.clear();
    if (model.count() != 0) {
        return TestUtils::fail(errorMessage, QStringLiteral("double clear should keep count at 0"));
    }

    return true;
}

// ============================================================================
// RepositoryListModel - addRepository
// ============================================================================

bool BranchListModelTest::repositoryListModelAddRepository(QString* errorMessage) const
{
    RepositoryListModel model;

    // 新增
    {
        Repository repo = makeRepository(QStringLiteral("C:/projects/new-repo"), QStringLiteral("new-repo"));
        model.addRepository(repo);

        if (model.rowCount() != 1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("rowCount after addRepository should be 1, got %1").arg(model.rowCount()));
        }

        if (model.repositoryAt(0).name() != QStringLiteral("new-repo")) {
            return TestUtils::fail(errorMessage, QStringLiteral("addRepository name mismatch"));
        }
    }

    // 路径重复则更新
    {
        Repository updated = makeRepository(QStringLiteral("C:/projects/new-repo"), QStringLiteral("updated-name"));
        updated.setCurrentBranch(QStringLiteral("develop"));
        model.addRepository(updated);

        if (model.rowCount() != 1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("rowCount should still be 1 after updating existing, got %1")
                            .arg(model.rowCount()));
        }

        const Repository retrieved = model.repositoryAt(0);
        if (retrieved.name() != QStringLiteral("updated-name")) {
            return TestUtils::fail(errorMessage, QStringLiteral("addRepository should update existing by path"));
        }

        if (retrieved.currentBranch() != QStringLiteral("develop")) {
            return TestUtils::fail(errorMessage, QStringLiteral("addRepository should update currentBranch"));
        }
    }

    // 添加第二个
    {
        Repository repo2 = makeRepository(QStringLiteral("C:/projects/second"), QStringLiteral("second"));
        model.addRepository(repo2);

        if (model.rowCount() != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("rowCount should be 2 after second add, got %1").arg(model.rowCount()));
        }
    }

    // 添加空路径的仓库应被忽略
    {
        const int previousCount = model.count();
        Repository empty;
        model.addRepository(empty);

        if (model.count() != previousCount) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("addRepository with empty path should be ignored"));
        }
    }

    return true;
}

// ============================================================================
// RepositoryListModel - updateRepository / upsertRepository
// ============================================================================

bool BranchListModelTest::repositoryListModelUpdateAndUpsert(QString* errorMessage) const
{
    RepositoryListModel model;

    model.setRepositories({
        makeRepository(QStringLiteral("C:/a"), QStringLiteral("Repo A")),
        makeRepository(QStringLiteral("C:/b"), QStringLiteral("Repo B")),
    });

    // updateRepository 成功
    {
        Repository updated = makeRepository(QStringLiteral("C:/a"), QStringLiteral("Repo A Updated"));
        const bool ok = model.updateRepository(updated);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("updateRepository should return true for existing path"));
        }

        if (model.repositoryAt(0).name() != QStringLiteral("Repo A Updated")) {
            return TestUtils::fail(errorMessage, QStringLiteral("updateRepository did not update name"));
        }
    }

    // updateRepository 失败（路径不存在）
    {
        Repository nonexistent = makeRepository(QStringLiteral("C:/z"), QStringLiteral("Z"));
        const bool ok = model.updateRepository(nonexistent);
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("updateRepository should return false for nonexistent path"));
        }
    }

    // upsertRepository 更新已有路径
    {
        Repository upserted = makeRepository(QStringLiteral("C:/b"), QStringLiteral("Repo B Upserted"));
        const bool ok = model.upsertRepository(upserted);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("upsertRepository should return true when updating existing"));
        }

        if (model.repositoryAt(1).name() != QStringLiteral("Repo B Upserted")) {
            return TestUtils::fail(errorMessage, QStringLiteral("upsertRepository did not update existing"));
        }
    }

    // upsertRepository 新增不存在的路径
    {
        Repository newOne = makeRepository(QStringLiteral("C:/c"), QStringLiteral("Repo C"));
        const int previousCount = model.count();
        const bool ok = model.upsertRepository(newOne);
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("upsertRepository should return false when inserting new"));
        }

        if (model.count() != previousCount + 1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("upsertRepository should have inserted new: count %1, expected %2")
                            .arg(model.count()).arg(previousCount + 1));
        }
    }

    return true;
}

// ============================================================================
// RepositoryListModel - removeRepository / removeRepositoryAt
// ============================================================================

bool BranchListModelTest::repositoryListModelRemove(QString* errorMessage) const
{
    RepositoryListModel model;

    model.setRepositories({
        makeRepository(QStringLiteral("C:/r1"), QStringLiteral("R1")),
        makeRepository(QStringLiteral("C:/r2"), QStringLiteral("R2")),
        makeRepository(QStringLiteral("C:/r3"), QStringLiteral("R3")),
    });

    // removeRepository 成功
    {
        model.removeRepository(QStringLiteral("C:/r2"));

        if (model.count() != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("count after remove should be 2, got %1").arg(model.count()));
        }

        // 验证剩余元素
        if (model.repositoryAt(0).name() != QStringLiteral("R1")) {
            return TestUtils::fail(errorMessage, QStringLiteral("first element should remain R1"));
        }

        if (model.repositoryAt(1).name() != QStringLiteral("R3")) {
            return TestUtils::fail(errorMessage, QStringLiteral("third element should shift to index 1"));
        }
    }

    // removeRepository 失败（路径不存在）
    {
        model.removeRepository(QStringLiteral("C:/nonexistent"));
        if (model.count() != 2) {
            return TestUtils::fail(errorMessage, QStringLiteral("removing nonexistent path should not change count"));
        }
    }

    // removeRepositoryAt 成功
    {
        const bool ok = model.removeRepositoryAt(1);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("removeRepositoryAt(1) should succeed"));
        }

        if (model.count() != 1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("count after removeRepositoryAt should be 1, got %1").arg(model.count()));
        }
    }

    // removeRepositoryAt 失败（越界）
    {
        const bool ok = model.removeRepositoryAt(99);
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("removeRepositoryAt out of range should fail"));
        }

        const bool okNeg = model.removeRepositoryAt(-1);
        if (okNeg) {
            return TestUtils::fail(errorMessage, QStringLiteral("removeRepositoryAt negative should fail"));
        }
    }

    return true;
}

// ============================================================================
// RepositoryListModel - repositoryAt
// ============================================================================

bool BranchListModelTest::repositoryListModelRepositoryAt(QString* errorMessage) const
{
    RepositoryListModel model;

    Repository r1 = makeRepository(QStringLiteral("C:/r1"), QStringLiteral("R1"));
    r1.setCurrentBranch(QStringLiteral("main"));

    Repository r2 = makeRepository(QStringLiteral("C:/r2"), QStringLiteral("R2"));

    model.setRepositories({r1, r2});

    // 有效行
    {
        const Repository repo = model.repositoryAt(0);
        if (repo.name() != QStringLiteral("R1")) {
            return TestUtils::fail(errorMessage, QStringLiteral("repositoryAt(0) name mismatch"));
        }

        if (repo.currentBranch() != QStringLiteral("main")) {
            return TestUtils::fail(errorMessage, QStringLiteral("repositoryAt(0) currentBranch mismatch"));
        }
    }

    {
        const Repository repo = model.repositoryAt(1);
        if (repo.name() != QStringLiteral("R2")) {
            return TestUtils::fail(errorMessage, QStringLiteral("repositoryAt(1) name mismatch"));
        }
    }

    // 越界访问
    {
        const Repository repo = model.repositoryAt(99);
        if (repo.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("repositoryAt out of range should return invalid Repository"));
        }
    }

    {
        const Repository repo = model.repositoryAt(-1);
        if (repo.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("repositoryAt negative should return invalid Repository"));
        }
    }

    return true;
}

// ============================================================================
// RepositoryListModel - indexOfPath / containsPath / indexForPath / repositoryForPath
// ============================================================================

bool BranchListModelTest::repositoryListModelPathLookup(QString* errorMessage) const
{
    RepositoryListModel model;

    model.setRepositories({
        makeRepository(QStringLiteral("C:/projects/alpha"), QStringLiteral("Alpha")),
        makeRepository(QStringLiteral("C:/projects/beta"), QStringLiteral("Beta")),
        makeRepository(QStringLiteral("C:/projects/gamma"), QStringLiteral("Gamma")),
    });

    // indexOfPath
    {
        const int row = model.indexOfPath(QStringLiteral("C:/projects/alpha"));
        if (row != 0) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("indexOfPath for alpha should be 0, got %1").arg(row));
        }
    }

    {
        const int row = model.indexOfPath(QStringLiteral("C:/projects/gamma"));
        if (row != 2) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("indexOfPath for gamma should be 2, got %1").arg(row));
        }
    }

    // indexOfPath 不存在
    {
        const int row = model.indexOfPath(QStringLiteral("C:/nonexistent"));
        if (row != -1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("indexOfPath for nonexistent path should return -1"));
        }
    }

    // indexOfPath 空路径
    {
        const int row = model.indexOfPath(QString());
        if (row != -1) {
            return TestUtils::fail(errorMessage, QStringLiteral("indexOfPath for empty string should return -1"));
        }
    }

    // containsPath
    {
        if (!model.containsPath(QStringLiteral("C:/projects/beta"))) {
            return TestUtils::fail(errorMessage, QStringLiteral("containsPath should return true for existing path"));
        }

        if (model.containsPath(QStringLiteral("C:/nonexistent"))) {
            return TestUtils::fail(errorMessage, QStringLiteral("containsPath should return false for nonexistent path"));
        }
    }

    // indexForPath
    {
        const QModelIndex idx = model.indexForPath(QStringLiteral("C:/projects/beta"));
        if (!idx.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("indexForPath should return valid index"));
        }

        if (idx.row() != 1) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("indexForPath wrong row: %1").arg(idx.row()));
        }
    }

    {
        const QModelIndex idx = model.indexForPath(QStringLiteral("C:/nonexistent"));
        if (idx.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("indexForPath for nonexistent path should be invalid"));
        }
    }

    // repositoryForPath
    {
        const Repository repo = model.repositoryForPath(QStringLiteral("C:/projects/gamma"));
        if (!repo.isValid()) {
            return TestUtils::fail(errorMessage, QStringLiteral("repositoryForPath should return valid Repository"));
        }

        if (repo.name() != QStringLiteral("Gamma")) {
            return TestUtils::fail(errorMessage, QStringLiteral("repositoryForPath returned wrong Repository"));
        }
    }

    {
        const Repository repo = model.repositoryForPath(QStringLiteral("C:/nonexistent"));
        if (repo.isValid()) {
            return TestUtils::fail(errorMessage,
                        QStringLiteral("repositoryForPath for nonexistent path should be invalid"));
        }
    }

    return true;
}

// ============================================================================
// RepositoryListModel - setFavorite
// ============================================================================

bool BranchListModelTest::repositoryListModelSetFavorite(QString* errorMessage) const
{
    RepositoryListModel model;

    model.setRepositories({
        makeRepository(QStringLiteral("C:/r1"), QStringLiteral("R1")),
    });

    // 设置为收藏
    {
        const bool ok = model.setFavorite(QStringLiteral("C:/r1"), true);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setFavorite(true) should succeed"));
        }

        const QModelIndex idx = model.index(0);
        const QVariant fav = model.data(idx, RepositoryListModel::FavoriteRole);
        if (fav.toBool() != true) {
            return TestUtils::fail(errorMessage, QStringLiteral("setFavorite(true) did not persist"));
        }
    }

    // 取消收藏
    {
        const bool ok = model.setFavorite(QStringLiteral("C:/r1"), false);
        if (!ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setFavorite(false) should succeed"));
        }

        const QModelIndex idx = model.index(0);
        const QVariant fav = model.data(idx, RepositoryListModel::FavoriteRole);
        if (fav.toBool() != false) {
            return TestUtils::fail(errorMessage, QStringLiteral("setFavorite(false) did not persist"));
        }
    }

    // 无变化不触发更新
    {
        const bool ok = model.setFavorite(QStringLiteral("C:/r1"), false);
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setFavorite with no change should return false"));
        }
    }

    // 路径不存在
    {
        const bool ok = model.setFavorite(QStringLiteral("C:/nonexistent"), true);
        if (ok) {
            return TestUtils::fail(errorMessage, QStringLiteral("setFavorite for nonexistent path should fail"));
        }
    }

    return true;
}

// ============================================================================
// RepositoryListModel - repositories() getter
// ============================================================================

bool BranchListModelTest::repositoryListModelRepositoriesGetter(QString* errorMessage) const
{
    RepositoryListModel model;

    QList<Repository> input;
    input.append(makeRepository(QStringLiteral("C:/r1"), QStringLiteral("R1")));
    input.append(makeRepository(QStringLiteral("C:/r2"), QStringLiteral("R2")));

    model.setRepositories(input);

    const QList<Repository> output = model.repositories();

    if (output.size() != 2) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("repositories() should return 2 items, got %1").arg(output.size()));
    }

    if (output[0].name() != QStringLiteral("R1")) {
        return TestUtils::fail(errorMessage, QStringLiteral("repositories() first item mismatch"));
    }

    if (output[1].name() != QStringLiteral("R2")) {
        return TestUtils::fail(errorMessage, QStringLiteral("repositories() second item mismatch"));
    }

    return true;
}

// ============================================================================
// RepositoryListModel - setRepositories 过滤空路径和去重
// ============================================================================

bool BranchListModelTest::repositoryListModelSetRepositoriesFiltersInvalid(QString* errorMessage) const
{
    RepositoryListModel model;

    QList<Repository> repos;
    repos.append(makeRepository(QStringLiteral("C:/valid"), QStringLiteral("Valid")));
    repos.append(Repository()); // 空路径
    repos.append(makeRepository(QStringLiteral("C:/also-valid"), QStringLiteral("Also Valid")));

    model.setRepositories(repos);

    // 空路径的仓库应该被过滤
    if (model.count() != 2) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("setRepositories should filter empty-path repos: count should be 2, got %1")
                        .arg(model.count()));
    }

    // 重复路径去重
    QList<Repository> withDups;
    withDups.append(makeRepository(QStringLiteral("C:/dup"), QStringLiteral("First")));
    withDups.append(makeRepository(QStringLiteral("C:/unique"), QStringLiteral("Unique")));
    withDups.append(makeRepository(QStringLiteral("C:/dup"), QStringLiteral("First - Updated")));

    model.setRepositories(withDups);

    if (model.count() != 2) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("setRepositories should deduplicate by path: count should be 2, got %1")
                        .arg(model.count()));
    }

    // 重复路径应保留后者
    const Repository dup = model.repositoryForPath(QStringLiteral("C:/dup"));
    if (dup.name() != QStringLiteral("First - Updated")) {
        return TestUtils::fail(errorMessage,
                    QStringLiteral("deduplication should keep last value, got '%1'").arg(dup.name()));
    }

    return true;
}
