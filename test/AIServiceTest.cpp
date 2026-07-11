#include "test/AIServiceTest.h"

#include "infrastructure/AIClient.h"
#include "services/AIService.h"
#include "services/settingsservice.h"

AIServiceTest::AIServiceTest() = default;

bool AIServiceTest::runAll(QString* errorMessage)
{
    if (!completeWithNullClient(errorMessage)) return false;
    if (!completeWithNullSettings(errorMessage)) return false;
    if (!completeUnconfigured(errorMessage)) return false;

    return true;
}

bool AIServiceTest::completeWithNullClient(QString* errorMessage) const
{
    SettingsService settings;
    AIService service(nullptr, &settings);

    const Result<QString> result = service.complete(
        QStringLiteral("system"),
        QStringLiteral("user"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("complete with null client should fail"));
    }

    return true;
}

bool AIServiceTest::completeWithNullSettings(QString* errorMessage) const
{
    AIClient client;
    AIService service(&client, nullptr);

    const Result<QString> result = service.complete(
        QStringLiteral("system"),
        QStringLiteral("user"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("complete with null settings should fail"));
    }

    return true;
}

bool AIServiceTest::completeUnconfigured(QString* errorMessage) const
{
    AIClient client;
    SettingsService settings;
    AIService service(&client, &settings);

    // 不设置任何 AI 配置 → 应该失败
    const Result<QString> result = service.complete(
        QStringLiteral("system"),
        QStringLiteral("user"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("complete without AI config should fail"));
    }

    // 验证错误信息包含 "not configured" 字样
    const QString errMsg = result.errorMessage().toLower();
    if (!errMsg.contains(QStringLiteral("not configured"))
        && !errMsg.contains(QStringLiteral("configure"))) {
        return fail(errorMessage,
                    QStringLiteral("error message should mention configuration, got: %1")
                        .arg(result.errorMessage()));
    }

    return true;
}

bool AIServiceTest::fail(QString* errorMessage, const QString& message) const
{
    if (errorMessage) {
        *errorMessage = message;
    }
    return false;
}
