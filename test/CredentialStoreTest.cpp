#include "test/CredentialStoreTest.h"

#include "services/CredentialStore.h"
#include "services/settingsservice.h"

#include <QCoreApplication>

CredentialStoreTest::CredentialStoreTest() = default;

bool CredentialStoreTest::runAll(QString* errorMessage)
{
    if (!saveTokenTest(errorMessage)) return false;
    if (!loadTokenTest(errorMessage)) return false;
    return true;
}

// 测试 3: token 保存
bool CredentialStoreTest::saveTokenTest(QString* errorMessage)
{
    QCoreApplication::setOrganizationName(QStringLiteral("RepoMindTest"));
    QCoreApplication::setApplicationName(QStringLiteral("RepoMindTest_Save"));

    SettingsService settings(QCoreApplication::organizationName(),
                             QCoreApplication::applicationName());
    CredentialStore store(&settings);

    // 确保初始无 token
    store.deleteToken();

    const Result<void> saveResult = store.saveToken(QStringLiteral("ghp_testtoken_save123"));
    if (saveResult.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("saveToken failed: %1").arg(saveResult.errorMessage()));
    }

    // 验证 hasToken
    const Result<bool> hasResult = store.hasToken();
    if (hasResult.isFailure() || !hasResult.value()) {
        return fail(errorMessage, QStringLiteral("hasToken should return true after save"));
    }

    // 清理
    store.deleteToken();

    return true;
}

// 测试 4: token 读取
bool CredentialStoreTest::loadTokenTest(QString* errorMessage)
{
    QCoreApplication::setOrganizationName(QStringLiteral("RepoMindTest"));
    QCoreApplication::setApplicationName(QStringLiteral("RepoMindTest_Load"));

    SettingsService settings(QCoreApplication::organizationName(),
                             QCoreApplication::applicationName());
    CredentialStore store(&settings);

    // 确保初始无 token
    store.deleteToken();

    const QString testToken = QStringLiteral("ghp_testtoken_read456");
    const Result<void> saveResult = store.saveToken(testToken);
    if (saveResult.isFailure()) {
        return fail(errorMessage, QStringLiteral("saveToken for load test failed"));
    }

    const Result<QString> loadResult = store.loadToken();
    if (loadResult.isFailure()) {
        return fail(errorMessage,
                    QStringLiteral("loadToken failed: %1").arg(loadResult.errorMessage()));
    }

    if (loadResult.value() != testToken) {
        return fail(errorMessage,
                    QStringLiteral("loaded token mismatch: '%1' vs '%2'")
                        .arg(loadResult.value(), testToken));
    }

    // 清理
    store.deleteToken();

    // 删除后再读应失败
    const Result<QString> afterDelete = store.loadToken();
    if (afterDelete.isSuccess()) {
        return fail(errorMessage, QStringLiteral("loadToken after delete should fail"));
    }

    return true;
}

bool CredentialStoreTest::fail(QString* errorMessage, const QString& message) const
{
    if (errorMessage) {
        *errorMessage = message;
    }
    return false;
}
