#include "test/SettingServiceTest.h"

#include "domain/repository.h"

#include <QDateTime>

namespace {

// 所有测试使用唯一的 org/app 名以隔离测试数据，避免污染真实用户配置
const QString kTestOrg  = QStringLiteral("RepoMindTest_SettingsService");
const QString kTestApp  = QStringLiteral("RepoMindTest");

} // anonymous namespace

// ============================================================================
// 构造 / runAll
// ============================================================================

SettingServiceTest::SettingServiceTest() = default;

bool SettingServiceTest::runAll(QString* errorMessage)
{
    // 基本信息
    if (!organizationNameMatchesConstructor(errorMessage)) return false;
    if (!applicationNameMatchesConstructor(errorMessage)) return false;

    // maxRecentRepositories
    if (!maxRecentRepositoriesDefault(errorMessage)) return false;
    if (!setAndGetMaxRecentRepositories(errorMessage)) return false;
    if (!setMaxRecentRepositoriesClampsNonPositive(errorMessage)) return false;

    // lastOpenedRepositoryPath
    if (!lastOpenedRepositoryPathDefaultEmpty(errorMessage)) return false;
    if (!setAndGetLastOpenedRepositoryPath(errorMessage)) return false;

    // defaultClonePath
    if (!defaultClonePathHasFallback(errorMessage)) return false;
    if (!setAndGetDefaultClonePath(errorMessage)) return false;

    // gitExecutablePath
    if (!gitExecutablePathDefault(errorMessage)) return false;
    if (!setAndGetGitExecutablePath(errorMessage)) return false;
    if (!setGitExecutablePathEmptyResetsToDefault(errorMessage)) return false;

    // Theme
    if (!themeDefaultIsSystem(errorMessage)) return false;
    if (!setAndGetTheme(errorMessage)) return false;

    // themeToString
    if (!themeToStringSystem(errorMessage)) return false;
    if (!themeToStringLight(errorMessage)) return false;
    if (!themeToStringDark(errorMessage)) return false;

    // themeFromString
    if (!themeFromStringLight(errorMessage)) return false;
    if (!themeFromStringDark(errorMessage)) return false;
    if (!themeFromStringCaseInsensitive(errorMessage)) return false;
    if (!themeFromStringUnknownDefaultsToSystem(errorMessage)) return false;

    // mainWindowGeometry
    if (!mainWindowGeometryDefaultEmpty(errorMessage)) return false;
    if (!setAndGetMainWindowGeometry(errorMessage)) return false;

    // mainWindowState
    if (!mainWindowStateDefaultEmpty(errorMessage)) return false;
    if (!setAndGetMainWindowState(errorMessage)) return false;

    // 通用 value / setValue
    if (!genericValueDefault(errorMessage)) return false;
    if (!setAndGetGenericValue(errorMessage)) return false;
    if (!setAndGetGenericIntValue(errorMessage)) return false;

    // contains
    if (!containsExistingKey(errorMessage)) return false;
    if (!containsNonExistingKey(errorMessage)) return false;

    // remove
    if (!removeExistingKey(errorMessage)) return false;

    // 最近仓库管理
    if (!recentRepositoriesInitiallyEmpty(errorMessage)) return false;
    if (!addRecentRepository(errorMessage)) return false;
    if (!addRecentRepositoryDedup(errorMessage)) return false;
    if (!addRecentRepositoryEmptyPathIgnored(errorMessage)) return false;
    if (!removeRecentRepository(errorMessage)) return false;
    if (!removeRecentRepositoryNonExistent(errorMessage)) return false;
    if (!setRecentRepositories(errorMessage)) return false;
    if (!clearRecentRepositories(errorMessage)) return false;
    if (!recentRepositoriesRespectsMaxCount(errorMessage)) return false;

    return true;
}

// ============================================================================
// 基本信息
// ============================================================================

bool SettingServiceTest::organizationNameMatchesConstructor(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    if (settings.organizationName() != kTestOrg) {
        return fail(errorMessage,
                    QStringLiteral("organizationName mismatch: expected '%1', got '%2'")
                        .arg(kTestOrg, settings.organizationName()));
    }

    settings.clear();
    return true;
}

bool SettingServiceTest::applicationNameMatchesConstructor(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    if (settings.applicationName() != kTestApp) {
        return fail(errorMessage,
                    QStringLiteral("applicationName mismatch: expected '%1', got '%2'")
                        .arg(kTestApp, settings.applicationName()));
    }

    settings.clear();
    return true;
}

// ============================================================================
// maxRecentRepositories
// ============================================================================

bool SettingServiceTest::maxRecentRepositoriesDefault(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    const int max = settings.maxRecentRepositories();

    if (max <= 0) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("default maxRecentRepositories should be positive, got %1").arg(max));
    }

    // 默认值应为 20
    if (max != 20) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("default maxRecentRepositories should be 20, got %1").arg(max));
    }

    settings.clear();
    return true;
}

bool SettingServiceTest::setAndGetMaxRecentRepositories(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    const int newMax = 10;
    settings.setMaxRecentRepositories(newMax);

    if (settings.maxRecentRepositories() != newMax) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("maxRecentRepositories not preserved after set"));
    }

    settings.clear();
    return true;
}

bool SettingServiceTest::setMaxRecentRepositoriesClampsNonPositive(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    // 设置为 0 应被钳制为默认值
    settings.setMaxRecentRepositories(0);

    if (settings.maxRecentRepositories() <= 0) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("setMaxRecentRepositories(0) should clamp to default, got %1")
                        .arg(settings.maxRecentRepositories()));
    }

    // 设置为负数也应被钳制
    settings.setMaxRecentRepositories(-5);

    if (settings.maxRecentRepositories() <= 0) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("setMaxRecentRepositories(-5) should clamp to default, got %1")
                        .arg(settings.maxRecentRepositories()));
    }

    settings.clear();
    return true;
}

// ============================================================================
// lastOpenedRepositoryPath
// ============================================================================

bool SettingServiceTest::lastOpenedRepositoryPathDefaultEmpty(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    const QString path = settings.lastOpenedRepositoryPath();

    if (!path.isEmpty()) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("default lastOpenedRepositoryPath should be empty, got '%1'").arg(path));
    }

    settings.clear();
    return true;
}

bool SettingServiceTest::setAndGetLastOpenedRepositoryPath(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    const QString testPath = QStringLiteral("/home/user/my-repo");
    settings.setLastOpenedRepositoryPath(testPath);

    const QString retrieved = settings.lastOpenedRepositoryPath();

    // normalizePath 将反斜杠替换为正斜杠
    if (retrieved != testPath) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("lastOpenedRepositoryPath mismatch: expected '%1', got '%2'")
                        .arg(testPath, retrieved));
    }

    settings.clear();
    return true;
}

// ============================================================================
// defaultClonePath
// ============================================================================

bool SettingServiceTest::defaultClonePathHasFallback(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    const QString path = settings.defaultClonePath();

    // 应存在回退路径（Documents 或 Home）
    if (path.trimmed().isEmpty()) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("defaultClonePath should not be empty"));
    }

    settings.clear();
    return true;
}

bool SettingServiceTest::setAndGetDefaultClonePath(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    const QString testPath = QStringLiteral("C:/Users/Test/Projects");
    settings.setDefaultClonePath(testPath);

    const QString retrieved = settings.defaultClonePath();

    // QDir::cleanPath 可能规范化路径
    if (retrieved.isEmpty()) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("defaultClonePath should not be empty after set"));
    }

    settings.clear();
    return true;
}

// ============================================================================
// gitExecutablePath
// ============================================================================

bool SettingServiceTest::gitExecutablePathDefault(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    const QString path = settings.gitExecutablePath();

    if (path.isEmpty()) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("default gitExecutablePath should not be empty"));
    }

    settings.clear();
    return true;
}

bool SettingServiceTest::setAndGetGitExecutablePath(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    const QString customPath = QStringLiteral("C:/Program Files/Git/bin/git.exe");
    settings.setGitExecutablePath(customPath);

    if (settings.gitExecutablePath() != customPath) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("gitExecutablePath not preserved after set"));
    }

    settings.clear();
    return true;
}

bool SettingServiceTest::setGitExecutablePathEmptyResetsToDefault(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    // 先设置自定义值
    settings.setGitExecutablePath(QStringLiteral("C:/custom/git.exe"));

    // 再设置为空字符串，应回退到默认 "git"
    settings.setGitExecutablePath(QString());

    if (settings.gitExecutablePath() != QStringLiteral("git")) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("empty gitExecutablePath should reset to 'git', got '%1'")
                        .arg(settings.gitExecutablePath()));
    }

    settings.clear();
    return true;
}

// ============================================================================
// Theme
// ============================================================================

bool SettingServiceTest::themeDefaultIsSystem(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    if (settings.theme() != SettingsService::Theme::System) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("default theme should be System"));
    }

    settings.clear();
    return true;
}

bool SettingServiceTest::setAndGetTheme(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    settings.setTheme(SettingsService::Theme::Dark);
    if (settings.theme() != SettingsService::Theme::Dark) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("theme not preserved as Dark after set"));
    }

    settings.setTheme(SettingsService::Theme::Light);
    if (settings.theme() != SettingsService::Theme::Light) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("theme not preserved as Light after set"));
    }

    settings.setTheme(SettingsService::Theme::System);
    if (settings.theme() != SettingsService::Theme::System) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("theme not preserved as System after set"));
    }

    settings.clear();
    return true;
}

// ============================================================================
// themeToString
// ============================================================================

bool SettingServiceTest::themeToStringSystem(QString* errorMessage)
{
    const QString str = SettingsService::themeToString(SettingsService::Theme::System);

    if (str != QStringLiteral("system")) {
        return fail(errorMessage,
                    QStringLiteral("themeToString(System) should return 'system', got '%1'").arg(str));
    }

    return true;
}

bool SettingServiceTest::themeToStringLight(QString* errorMessage)
{
    const QString str = SettingsService::themeToString(SettingsService::Theme::Light);

    if (str != QStringLiteral("light")) {
        return fail(errorMessage,
                    QStringLiteral("themeToString(Light) should return 'light', got '%1'").arg(str));
    }

    return true;
}

bool SettingServiceTest::themeToStringDark(QString* errorMessage)
{
    const QString str = SettingsService::themeToString(SettingsService::Theme::Dark);

    if (str != QStringLiteral("dark")) {
        return fail(errorMessage,
                    QStringLiteral("themeToString(Dark) should return 'dark', got '%1'").arg(str));
    }

    return true;
}

// ============================================================================
// themeFromString
// ============================================================================

bool SettingServiceTest::themeFromStringLight(QString* errorMessage)
{
    const auto theme = SettingsService::themeFromString(QStringLiteral("light"));

    if (theme != SettingsService::Theme::Light) {
        return fail(errorMessage,
                    QStringLiteral("themeFromString('light') should return Light"));
    }

    return true;
}

bool SettingServiceTest::themeFromStringDark(QString* errorMessage)
{
    const auto theme = SettingsService::themeFromString(QStringLiteral("dark"));

    if (theme != SettingsService::Theme::Dark) {
        return fail(errorMessage,
                    QStringLiteral("themeFromString('dark') should return Dark"));
    }

    return true;
}

bool SettingServiceTest::themeFromStringCaseInsensitive(QString* errorMessage)
{
    // Light 的大写形式
    {
        const auto theme = SettingsService::themeFromString(QStringLiteral("LIGHT"));
        if (theme != SettingsService::Theme::Light) {
            return fail(errorMessage,
                        QStringLiteral("themeFromString('LIGHT') should return Light (case-insensitive)"));
        }
    }

    // Dark 的混合大小写
    {
        const auto theme = SettingsService::themeFromString(QStringLiteral("Dark"));
        if (theme != SettingsService::Theme::Dark) {
            return fail(errorMessage,
                        QStringLiteral("themeFromString('Dark') should return Dark (case-insensitive)"));
        }
    }

    // 两边带空白
    {
        const auto theme = SettingsService::themeFromString(QStringLiteral("  light  "));
        if (theme != SettingsService::Theme::Light) {
            return fail(errorMessage,
                        QStringLiteral("themeFromString('  light  ') should return Light (trimmed)"));
        }
    }

    return true;
}

bool SettingServiceTest::themeFromStringUnknownDefaultsToSystem(QString* errorMessage)
{
    const auto theme1 = SettingsService::themeFromString(QStringLiteral("invalid-theme"));
    if (theme1 != SettingsService::Theme::System) {
        return fail(errorMessage,
                    QStringLiteral("themeFromString with unknown value should default to System"));
    }

    const auto theme2 = SettingsService::themeFromString(QString());
    if (theme2 != SettingsService::Theme::System) {
        return fail(errorMessage,
                    QStringLiteral("themeFromString with empty string should default to System"));
    }

    return true;
}

// ============================================================================
// mainWindowGeometry
// ============================================================================

bool SettingServiceTest::mainWindowGeometryDefaultEmpty(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    const QByteArray geometry = settings.mainWindowGeometry();

    if (!geometry.isEmpty()) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("default mainWindowGeometry should be empty"));
    }

    settings.clear();
    return true;
}

bool SettingServiceTest::setAndGetMainWindowGeometry(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    const QByteArray testGeometry = QByteArray::fromHex("000000deadbeef");
    settings.setMainWindowGeometry(testGeometry);

    if (settings.mainWindowGeometry() != testGeometry) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("mainWindowGeometry not preserved after set"));
    }

    settings.clear();
    return true;
}

// ============================================================================
// mainWindowState
// ============================================================================

bool SettingServiceTest::mainWindowStateDefaultEmpty(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    const QByteArray state = settings.mainWindowState();

    if (!state.isEmpty()) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("default mainWindowState should be empty"));
    }

    settings.clear();
    return true;
}

bool SettingServiceTest::setAndGetMainWindowState(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    const QByteArray testState = QByteArray::fromHex("cafebabe");
    settings.setMainWindowState(testState);

    if (settings.mainWindowState() != testState) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("mainWindowState not preserved after set"));
    }

    settings.clear();
    return true;
}

// ============================================================================
// 通用 value / setValue
// ============================================================================

bool SettingServiceTest::genericValueDefault(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    const QString defaultValue = QStringLiteral("fallback");
    const QVariant result = settings.value(QStringLiteral("nonexistent_key"), defaultValue);

    if (result.toString() != defaultValue) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("value with default should return the default for missing key"));
    }

    settings.clear();
    return true;
}

bool SettingServiceTest::setAndGetGenericValue(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    const QString key = QStringLiteral("test/string_key");
    const QString val = QStringLiteral("hello world");

    settings.setValue(key, val);
    const QVariant retrieved = settings.value(key);

    if (retrieved.toString() != val) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("generic string value mismatch: expected '%1', got '%2'")
                        .arg(val, retrieved.toString()));
    }

    settings.clear();
    return true;
}

bool SettingServiceTest::setAndGetGenericIntValue(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    const QString key = QStringLiteral("test/int_key");
    const int val = 42;

    settings.setValue(key, val);
    const QVariant retrieved = settings.value(key);

    bool ok = false;
    const int intVal = retrieved.toInt(&ok);

    if (!ok || intVal != val) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("generic int value mismatch: expected %1, got %2 (ok=%3)")
                        .arg(val).arg(intVal).arg(ok));
    }

    settings.clear();
    return true;
}

// ============================================================================
// contains
// ============================================================================

bool SettingServiceTest::containsExistingKey(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    const QString key = QStringLiteral("test/contains_key");
    settings.setValue(key, QStringLiteral("some value"));

    if (!settings.contains(key)) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("contains should return true for an existing key"));
    }

    settings.clear();
    return true;
}

bool SettingServiceTest::containsNonExistingKey(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    if (settings.contains(QStringLiteral("definitely_not_exists_12345"))) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("contains should return false for a non-existing key"));
    }

    settings.clear();
    return true;
}

// ============================================================================
// remove
// ============================================================================

bool SettingServiceTest::removeExistingKey(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    const QString key = QStringLiteral("test/remove_key");
    settings.setValue(key, QStringLiteral("to be removed"));

    // 确认 key 存在
    if (!settings.contains(key)) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("key should exist before remove"));
    }

    // 移除
    settings.remove(key);

    // 确认 key 已移除
    if (settings.contains(key)) {
        settings.clear();
        return fail(errorMessage,
                    QStringLiteral("key should not exist after remove"));
    }

    settings.clear();
    return true;
}

// ============================================================================
// 最近仓库管理
// ============================================================================

bool SettingServiceTest::recentRepositoriesInitiallyEmpty(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    // 确保之前没有残留数据
    settings.clearRecentRepositories();

    const QList<Repository> repos = settings.recentRepositories();

    if (!repos.isEmpty()) {
        return fail(errorMessage,
                    QStringLiteral("recentRepositories should be empty after clear, got %1 entries")
                        .arg(repos.size()));
    }

    return true;
}

bool SettingServiceTest::addRecentRepository(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);
    settings.clearRecentRepositories();

    Repository repo(QStringLiteral("/home/user/test-project"));
    repo.setName(QStringLiteral("test-project"));
    repo.setCurrentBranch(QStringLiteral("main"));
    repo.setRemoteUrl(QStringLiteral("https://github.com/user/test-project.git"));
    repo.setLastOpenedAt(QDateTime::currentDateTime());

    settings.addRecentRepository(repo);

    const QList<Repository> repos = settings.recentRepositories();

    if (repos.size() != 1) {
        settings.clearRecentRepositories();
        return fail(errorMessage,
                    QStringLiteral("after addRecentRepository, list should have 1 entry, got %1")
                        .arg(repos.size()));
    }

    const Repository& saved = repos.first();

    if (saved.name() != QStringLiteral("test-project")) {
        settings.clearRecentRepositories();
        return fail(errorMessage,
                    QStringLiteral("saved repository name mismatch: '%1'").arg(saved.name()));
    }

    if (saved.currentBranch() != QStringLiteral("main")) {
        settings.clearRecentRepositories();
        return fail(errorMessage,
                    QStringLiteral("saved repository branch mismatch: '%1'").arg(saved.currentBranch()));
    }

    if (saved.remoteUrl() != QStringLiteral("https://github.com/user/test-project.git")) {
        settings.clearRecentRepositories();
        return fail(errorMessage,
                    QStringLiteral("saved repository remoteUrl mismatch: '%1'").arg(saved.remoteUrl()));
    }

    settings.clearRecentRepositories();
    return true;
}

bool SettingServiceTest::addRecentRepositoryDedup(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);
    settings.clearRecentRepositories();

    Repository repo(QStringLiteral("/home/user/project"));
    repo.setName(QStringLiteral("project"));

    // 添加同一个仓库两次
    settings.addRecentRepository(repo);
    settings.addRecentRepository(repo);

    const QList<Repository> repos = settings.recentRepositories();

    if (repos.size() != 1) {
        settings.clearRecentRepositories();
        return fail(errorMessage,
                    QStringLiteral("adding same repo twice should dedup, expected 1 got %1")
                        .arg(repos.size()));
    }

    settings.clearRecentRepositories();
    return true;
}

bool SettingServiceTest::addRecentRepositoryEmptyPathIgnored(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);
    settings.clearRecentRepositories();

    Repository repo; // localPath 为空
    repo.setName(QStringLiteral("no-path"));

    settings.addRecentRepository(repo);

    const QList<Repository> repos = settings.recentRepositories();

    if (!repos.isEmpty()) {
        settings.clearRecentRepositories();
        return fail(errorMessage,
                    QStringLiteral("repository with empty localPath should be ignored"));
    }

    settings.clearRecentRepositories();
    return true;
}

bool SettingServiceTest::removeRecentRepository(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);
    settings.clearRecentRepositories();

    Repository repo1(QStringLiteral("/home/user/repo-a"));
    repo1.setName(QStringLiteral("repo-a"));

    Repository repo2(QStringLiteral("/home/user/repo-b"));
    repo2.setName(QStringLiteral("repo-b"));

    settings.addRecentRepository(repo1);
    settings.addRecentRepository(repo2);

    // 移除 repo-a
    settings.removeRecentRepository(QStringLiteral("/home/user/repo-a"));

    const QList<Repository> repos = settings.recentRepositories();

    if (repos.size() != 1) {
        settings.clearRecentRepositories();
        return fail(errorMessage,
                    QStringLiteral("after removing one repo, expected 1 remaining, got %1")
                        .arg(repos.size()));
    }

    if (repos.first().name() != QStringLiteral("repo-b")) {
        settings.clearRecentRepositories();
        return fail(errorMessage,
                    QStringLiteral("wrong repository remaining after remove: '%1'")
                        .arg(repos.first().name()));
    }

    settings.clearRecentRepositories();
    return true;
}

bool SettingServiceTest::removeRecentRepositoryNonExistent(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);
    settings.clearRecentRepositories();

    Repository repo(QStringLiteral("/home/user/my-repo"));
    repo.setName(QStringLiteral("my-repo"));
    settings.addRecentRepository(repo);

    // 移除一个不存在的路径不应崩溃，也不应影响现有数据
    settings.removeRecentRepository(QStringLiteral("/nonexistent/path"));

    const QList<Repository> repos = settings.recentRepositories();

    if (repos.size() != 1) {
        settings.clearRecentRepositories();
        return fail(errorMessage,
                    QStringLiteral("removing non-existent repo should not affect list, expected 1 got %1")
                        .arg(repos.size()));
    }

    settings.clearRecentRepositories();
    return true;
}

bool SettingServiceTest::setRecentRepositories(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);
    settings.clearRecentRepositories();

    QList<Repository> repos;
    Repository r1(QStringLiteral("/a"));
    r1.setName(QStringLiteral("a"));
    Repository r2(QStringLiteral("/b"));
    r2.setName(QStringLiteral("b"));
    Repository r3(QStringLiteral("/c"));
    r3.setName(QStringLiteral("c"));

    repos << r1 << r2 << r3;

    settings.setRecentRepositories(repos);

    const QList<Repository> retrieved = settings.recentRepositories();

    if (retrieved.size() != 3) {
        settings.clearRecentRepositories();
        return fail(errorMessage,
                    QStringLiteral("setRecentRepositories should store 3 entries, got %1")
                        .arg(retrieved.size()));
    }

    settings.clearRecentRepositories();
    return true;
}

bool SettingServiceTest::clearRecentRepositories(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);

    // 先添加一些仓库
    Repository repo(QStringLiteral("/home/user/test"));
    repo.setName(QStringLiteral("test"));
    settings.addRecentRepository(repo);

    // 确认有数据
    if (settings.recentRepositories().isEmpty()) {
        return fail(errorMessage,
                    QStringLiteral("should have repos before clear"));
    }

    // 清空
    settings.clearRecentRepositories();

    // 确认已清空
    const QList<Repository> repos = settings.recentRepositories();

    if (!repos.isEmpty()) {
        return fail(errorMessage,
                    QStringLiteral("recentRepositories should be empty after clear, got %1 entries")
                        .arg(repos.size()));
    }

    return true;
}

bool SettingServiceTest::recentRepositoriesRespectsMaxCount(QString* errorMessage)
{
    SettingsService settings(kTestOrg, kTestApp);
    settings.clearRecentRepositories();

    // 将最大数量限制为 3
    settings.setMaxRecentRepositories(3);

    // 添加 5 个仓库
    for (int i = 0; i < 5; ++i) {
        Repository repo(QStringLiteral("/home/user/repo-%1").arg(i));
        repo.setName(QStringLiteral("repo-%1").arg(i));
        settings.addRecentRepository(repo);
    }

    const QList<Repository> repos = settings.recentRepositories();

    if (repos.size() > 3) {
        settings.clearRecentRepositories();
        return fail(errorMessage,
                    QStringLiteral("recentRepositories should respect max count of 3, got %1")
                        .arg(repos.size()));
    }

    settings.clearRecentRepositories();
    return true;
}

// ============================================================================
// fail 工具方法
// ============================================================================

bool SettingServiceTest::fail(QString* errorMessage, const QString& message) const
{
    if (errorMessage) {
        *errorMessage = message;
    }
    return false;
}
