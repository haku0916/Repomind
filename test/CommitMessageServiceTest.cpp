#include "test/CommitMessageServiceTest.h"

#include "domain/CommitMessageSuggestion.h"
#include "infrastructure/AIClient.h"
#include "infrastructure/gitcommandexecutor.h"
#include "services/AIService.h"
#include "services/CommitMessageService.h"
#include "services/gitservice.h"
#include "services/settingsservice.h"

#include <QDir>
#include <QTemporaryDir>

namespace {

bool initTempRepo(const QString& path, QString* errorMessage)
{
    GitCommandExecutor executor;
    executor.setTimeoutMs(10000);

    const auto result = executor.run(
        QStringList() << QStringLiteral("init"), path);

    if (result.isFailure() || !result.value().isSuccess()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("git init failed in temp repo");
        }
        return false;
    }

    // 创建初始提交
    {
        const auto commitResult = executor.run(
            QStringList() << QStringLiteral("-c") << QStringLiteral("user.name=Test")
                          << QStringLiteral("-c") << QStringLiteral("user.email=test@test.com")
                          << QStringLiteral("commit")
                          << QStringLiteral("--allow-empty")
                          << QStringLiteral("-m") << QStringLiteral("initial commit"),
            path);

        if (commitResult.isFailure() || !commitResult.value().isSuccess()) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("git commit failed in temp repo");
            }
            return false;
        }
    }

    return true;
}

} // anonymous namespace

CommitMessageServiceTest::CommitMessageServiceTest() = default;

bool CommitMessageServiceTest::runAll(QString* errorMessage)
{
    if (!generateWithNullGitService(errorMessage)) return false;
    if (!generateWithNullAIService(errorMessage)) return false;
    if (!generateWithNoStagedChanges(errorMessage)) return false;
    if (!generateFromEmptyDiff(errorMessage)) return false;

    return true;
}

bool CommitMessageServiceTest::generateWithNullGitService(QString* errorMessage) const
{
    AIClient aiClient;
    SettingsService settings;
    AIService aiService(&aiClient, &settings);
    CommitMessageService service(nullptr, &aiService);

    const Result<CommitMessageSuggestion> result =
        service.generateFromStagedDiff(QStringLiteral("/some/repo"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("generate with null GitService should fail"));
    }

    return true;
}

bool CommitMessageServiceTest::generateWithNullAIService(QString* errorMessage) const
{
    GitService gitService;
    CommitMessageService service(&gitService, nullptr);

    const Result<CommitMessageSuggestion> result =
        service.generateFromStagedDiff(QStringLiteral("/some/repo"));

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("generate with null AIService should fail"));
    }

    return true;
}

bool CommitMessageServiceTest::generateWithNoStagedChanges(QString* errorMessage) const
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return fail(errorMessage, QStringLiteral("failed to create temp directory"));
    }

    if (!initTempRepo(tempDir.path(), errorMessage)) {
        return false;
    }

    GitService gitService;
    AIClient aiClient;
    SettingsService settings;
    AIService aiService(&aiClient, &settings);
    CommitMessageService service(&gitService, &aiService);

    // 没有暂存任何文件
    const Result<CommitMessageSuggestion> result =
        service.generateFromStagedDiff(tempDir.path());

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("generate with no staged changes should fail"));
    }

    const QString errMsg = result.errorMessage().toLower();
    if (!errMsg.contains(QStringLiteral("no staged"))
        && !errMsg.contains(QStringLiteral("nothing"))) {
        return fail(errorMessage,
                    QStringLiteral("error should mention no staged changes, got: %1")
                        .arg(result.errorMessage()));
    }

    return true;
}

bool CommitMessageServiceTest::generateFromEmptyDiff(QString* errorMessage) const
{
    GitService gitService;
    AIClient aiClient;
    SettingsService settings;
    AIService aiService(&aiClient, &settings);
    CommitMessageService service(&gitService, &aiService);

    const Result<CommitMessageSuggestion> result =
        service.generateFromDiff(QString());

    if (result.isSuccess()) {
        return fail(errorMessage,
                    QStringLiteral("generateFromDiff with empty diff should fail"));
    }

    return true;
}

bool CommitMessageServiceTest::fail(QString* errorMessage,
                                      const QString& message) const
{
    if (errorMessage) {
        *errorMessage = message;
    }
    return false;
}
