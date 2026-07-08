#ifndef SETTINGSERVICETEST_H
#define SETTINGSERVICETEST_H

#include <QString>
#include "services/settingsservice.h"
class SettingServiceTest
{
public:
    SettingServiceTest();

    bool runAll(QString* errorMessage = nullptr);

    // --- 基本信息 ---
    bool organizationNameMatchesConstructor(QString* errorMessage = nullptr);
    bool applicationNameMatchesConstructor(QString* errorMessage = nullptr);

    // --- maxRecentRepositories ---
    bool maxRecentRepositoriesDefault(QString* errorMessage = nullptr);
    bool setAndGetMaxRecentRepositories(QString* errorMessage = nullptr);
    bool setMaxRecentRepositoriesClampsNonPositive(QString* errorMessage = nullptr);

    // --- lastOpenedRepositoryPath ---
    bool lastOpenedRepositoryPathDefaultEmpty(QString* errorMessage = nullptr);
    bool setAndGetLastOpenedRepositoryPath(QString* errorMessage = nullptr);

    // --- defaultClonePath ---
    bool defaultClonePathHasFallback(QString* errorMessage = nullptr);
    bool setAndGetDefaultClonePath(QString* errorMessage = nullptr);

    // --- gitExecutablePath ---
    bool gitExecutablePathDefault(QString* errorMessage = nullptr);
    bool setAndGetGitExecutablePath(QString* errorMessage = nullptr);
    bool setGitExecutablePathEmptyResetsToDefault(QString* errorMessage = nullptr);

    // --- Theme ---
    bool themeDefaultIsSystem(QString* errorMessage = nullptr);
    bool setAndGetTheme(QString* errorMessage = nullptr);

    // --- themeToString ---
    bool themeToStringSystem(QString* errorMessage = nullptr);
    bool themeToStringLight(QString* errorMessage = nullptr);
    bool themeToStringDark(QString* errorMessage = nullptr);

    // --- themeFromString ---
    bool themeFromStringLight(QString* errorMessage = nullptr);
    bool themeFromStringDark(QString* errorMessage = nullptr);
    bool themeFromStringCaseInsensitive(QString* errorMessage = nullptr);
    bool themeFromStringUnknownDefaultsToSystem(QString* errorMessage = nullptr);

    // --- mainWindowGeometry ---
    bool mainWindowGeometryDefaultEmpty(QString* errorMessage = nullptr);
    bool setAndGetMainWindowGeometry(QString* errorMessage = nullptr);

    // --- mainWindowState ---
    bool mainWindowStateDefaultEmpty(QString* errorMessage = nullptr);
    bool setAndGetMainWindowState(QString* errorMessage = nullptr);

    // --- 通用 value / setValue ---
    bool genericValueDefault(QString* errorMessage = nullptr);
    bool setAndGetGenericValue(QString* errorMessage = nullptr);
    bool setAndGetGenericIntValue(QString* errorMessage = nullptr);

    // --- contains ---
    bool containsExistingKey(QString* errorMessage = nullptr);
    bool containsNonExistingKey(QString* errorMessage = nullptr);

    // --- remove ---
    bool removeExistingKey(QString* errorMessage = nullptr);

    // --- 最近仓库管理 ---
    bool recentRepositoriesInitiallyEmpty(QString* errorMessage = nullptr);
    bool addRecentRepository(QString* errorMessage = nullptr);
    bool addRecentRepositoryDedup(QString* errorMessage = nullptr);
    bool addRecentRepositoryEmptyPathIgnored(QString* errorMessage = nullptr);
    bool removeRecentRepository(QString* errorMessage = nullptr);
    bool removeRecentRepositoryNonExistent(QString* errorMessage = nullptr);
    bool setRecentRepositories(QString* errorMessage = nullptr);
    bool clearRecentRepositories(QString* errorMessage = nullptr);
    bool recentRepositoriesRespectsMaxCount(QString* errorMessage = nullptr);

private:
    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // SETTINGSERVICETEST_H
