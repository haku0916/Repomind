#include "app/application.h"
#include "infrastructure/logger.h"

// ============================================================================
// [TEST_INCLUDES_BEGIN] — 删除此区块可移除所有测试功能
// ============================================================================
#include "test/AIServiceTest.h"
#include "test/AuthServiceTest.h"
#include "test/BranchListModelTest.h"
#include "test/BranchServiceTest.h"
#include "test/CliCommandParserTest.h"
#include "test/CodeReviewServiceTest.h"
#include "test/CommitHistoryModelTest.h"
#include "test/CommitMessageServiceTest.h"
#include "test/CredentialStoreTest.h"
#include "test/diffparsetest.h"
#include "test/FileChangeModelTest.h"
#include "test/GenerateCommitCommandTest.h"
#include "test/gitcommandexecutortest.h"
#include "test/PullRequestModelTest.h"
#include "test/PullRequestServiceTest.h"
#include "test/RemoteServiceTest.h"
#include "test/RepositoryServiceTest.h"
#include "test/ReviewCommandTest.h"
#include "test/ReviewFindingModelTest.h"
#include "test/SettingServiceTest.h"
#include "test/StashListModelTest.h"
#include "test/StashServiceTest.h"
#include "test/SyncServiceTest.h"
// ============================================================================
// [TEST_INCLUDES_END]
// ============================================================================

#include <QApplication>
#include <QCoreApplication>
#include <QTextStream>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {

// ============================================================================
// [TEST_CONSTANTS_BEGIN] — 删除此区块可移除所有测试功能
// ============================================================================
const char* GitCommandExecutorTestArgument  = "--run-gitcommandexecutortest";
const char* DiffParseTestArgument          = "--run-diffparsetest";
const char* RepositoryServiceTestArgument  = "--run-repositoryservicetest";
const char* BranchServiceTestArgument      = "--run-branchservicetest";
const char* SyncServiceTestArgument        = "--run-syncservicetest";
const char* SettingServiceTestArgument     = "--run-settingsservicetest";
const char* FileChangeModelTestArgument    = "--run-filechangemodeltest";
const char* CommitHistoryModelTestArgument = "--run-commithistorymodeltest";
const char* BranchListModelTestArgument    = "--run-branchlistmodeltest";
const char* StashServiceTestArgument       = "--run-stashservicetest";
const char* StashListModelTestArgument     = "--run-stashlistmodeltest";
const char* RemoteServiceTestArgument      = "--run-remoteservicetest";
const char* AIServiceTestArgument          = "--run-aiservicetest";
const char* CommitMessageServiceTestArgument = "--run-commitmessageservicetest";
const char* AuthServiceTestArgument        = "--run-authservicetest";
const char* CredentialStoreTestArgument    = "--run-credentialstoretest";
const char* PullRequestServiceTestArgument = "--run-pullrequestservicetest";
const char* PullRequestModelTestArgument   = "--run-pullrequestmodeltest";
const char* CodeReviewServiceTestArgument    = "--run-codereviewservicetest";
const char* ReviewFindingModelTestArgument   = "--run-reviewfindingmodeltest";
const char* CliCommandParserTestArgument     = "--run-clicommandparsertest";
const char* GenerateCommitCommandTestArgument = "--run-generatecommitcommandtest";
const char* ReviewCommandTestArgument         = "--run-reviewcommandtest";
const char* RunAllTestsArgument            = "--run-all-tests";
const char* HelpArgument                   = "--help";
// ============================================================================
// [TEST_CONSTANTS_END]
// ============================================================================

enum class RunMode {
    Normal,                  // 正常运行图形界面
    Cli,                     // CLI 模式（commit-message / review 子命令）
    Help,                    // 显示帮助信息
    // ========================================================================
    // [TEST_RUNMODES_BEGIN] — 删除此区块可移除所有测试功能
    // ========================================================================
    GitCommandExecutorTest,  // 运行 Git 命令执行器测试
    DiffParseTest,           // 运行 Diff 解析测试
    RepositoryServiceTest,   // 运行 RepositoryService 测试
    BranchServiceTest,       // 运行 BranchService 测试
    SyncServiceTest,         // 运行 SyncService 测试
    SettingServiceTest,      // 运行 SettingService 测试
    FileChangeModelTest,     // 运行 FileChangeModel / DiffLineModel 测试
    CommitHistoryModelTest,  // 运行 CommitHistoryModel 测试
    BranchListModelTest,     // 运行 BranchListModel / RepositoryListModel 测试
    StashServiceTest,        // 运行 StashService 测试
    StashListModelTest,      // 运行 StashListModel 测试
    RemoteServiceTest,       // 运行 RemoteService 测试
    AIServiceTest,           // 运行 AIService 测试
    CommitMessageServiceTest,// 运行 CommitMessageService 测试
    AuthServiceTest,         // 运行 AuthService 测试
    CredentialStoreTest,     // 运行 CredentialStore 测试
    PullRequestServiceTest,  // 运行 PullRequestService 测试
    PullRequestModelTest,    // 运行 PullRequestModel 测试
    CodeReviewServiceTest,   // 运行 CodeReviewService 测试
    ReviewFindingModelTest,  // 运行 ReviewFindingModel 测试
    CliCommandParserTest,    // 运行 CliCommandParser 测试
    GenerateCommitCommandTest,// 运行 GenerateCommitCommand 测试
    ReviewCommandTest,       // 运行 ReviewCommand 测试
    AllTests,                // 运行所有测试
    // ========================================================================
    // [TEST_RUNMODES_END]
    // ========================================================================
};

RunMode detectRunMode(const QStringList& arguments)
{
    // =========================================================================
    // CLI 子命令检测（生产代码，勿删）
    // =========================================================================
    if (arguments.size() >= 2) {
        const QString firstArg = arguments.at(1);
        if (!firstArg.startsWith(QLatin1Char('-'))) {
            return RunMode::Cli;
        }
    }

    if (arguments.contains(QString::fromLatin1(HelpArgument))) {
        return RunMode::Help;
    }

    // =========================================================================
    // [TEST_DETECT_BEGIN] — 删除此区块可移除所有测试功能
    // =========================================================================
    if (arguments.contains(QString::fromLatin1(RunAllTestsArgument))) {
        return RunMode::AllTests;
    }

    struct ArgEntry {
        const char* argument;
        RunMode mode;
    };
    static const ArgEntry entries[] = {
        {GitCommandExecutorTestArgument,  RunMode::GitCommandExecutorTest},
        {DiffParseTestArgument,           RunMode::DiffParseTest},
        {RepositoryServiceTestArgument,   RunMode::RepositoryServiceTest},
        {BranchServiceTestArgument,       RunMode::BranchServiceTest},
        {SyncServiceTestArgument,         RunMode::SyncServiceTest},
        {SettingServiceTestArgument,      RunMode::SettingServiceTest},
        {FileChangeModelTestArgument,     RunMode::FileChangeModelTest},
        {CommitHistoryModelTestArgument,  RunMode::CommitHistoryModelTest},
        {BranchListModelTestArgument,     RunMode::BranchListModelTest},
        {StashServiceTestArgument,        RunMode::StashServiceTest},
        {StashListModelTestArgument,      RunMode::StashListModelTest},
        {AIServiceTestArgument,           RunMode::AIServiceTest},
        {CommitMessageServiceTestArgument, RunMode::CommitMessageServiceTest},
        {CodeReviewServiceTestArgument,    RunMode::CodeReviewServiceTest},
        {ReviewFindingModelTestArgument,   RunMode::ReviewFindingModelTest},
        {CliCommandParserTestArgument,     RunMode::CliCommandParserTest},
        {GenerateCommitCommandTestArgument, RunMode::GenerateCommitCommandTest},
        {ReviewCommandTestArgument,        RunMode::ReviewCommandTest},
    };

    for (const auto& entry : entries) {
        if (arguments.contains(QString::fromLatin1(entry.argument))) {
            return entry.mode;
        }
    }

    if (arguments.contains(QString::fromLatin1(RemoteServiceTestArgument))) {
        return RunMode::RemoteServiceTest;
    }
    if (arguments.contains(QString::fromLatin1(AuthServiceTestArgument))) {
        return RunMode::AuthServiceTest;
    }
    if (arguments.contains(QString::fromLatin1(CredentialStoreTestArgument))) {
        return RunMode::CredentialStoreTest;
    }
    if (arguments.contains(QString::fromLatin1(PullRequestServiceTestArgument))) {
        return RunMode::PullRequestServiceTest;
    }
    if (arguments.contains(QString::fromLatin1(PullRequestModelTestArgument))) {
        return RunMode::PullRequestModelTest;
    }
    // =========================================================================
    // [TEST_DETECT_END]
    // =========================================================================

    return RunMode::Normal;
}

void printHelp()
{
    QTextStream out(stdout);
    out << "SakiGit - Git Repository Analysis Tool\n"
        << "\n"
        << "Usage: SakiGit [options]\n"
        << "       SakiGit <command> [command-options]\n"
        << "\n"
        << "Commands:\n"
        << "  commit-message    Generate AI commit message from staged changes\n"
        << "  review            AI code review on staged or working tree changes\n"
        << "\n"
        << "Options:\n"
        << "  --help                           Show this help message\n"
        // ====================================================================
        // [TEST_HELP_BEGIN] — 删除此区块可移除所有测试功能
        // ====================================================================
        << "  --run-diffparsetest              Run the diff parse unit tests\n"
        << "  --run-gitcommandexecutortest     Run the Git command executor tests\n"
        << "  --run-repositoryservicetest      Run the RepositoryService tests\n"
        << "  --run-branchservicetest          Run the BranchService tests\n"
        << "  --run-syncservicetest            Run the SyncService tests\n"
        << "  --run-settingsservicetest        Run the SettingService tests\n"
        << "  --run-filechangemodeltest         Run the FileChangeModel / DiffLineModel tests\n"
        << "  --run-commithistorymodeltest      Run the CommitHistoryModel tests\n"
        << "  --run-branchlistmodeltest         Run the BranchListModel / RepositoryListModel tests\n"
        << "  --run-stashservicetest            Run the StashService tests\n"
        << "  --run-stashlistmodeltest          Run the StashListModel tests\n"
        << "  --run-remoteservicetest          Run the RemoteService tests\n"
        << "  --run-aiservicetest              Run the AIService tests\n"
        << "  --run-commitmessageservicetest    Run the CommitMessageService tests\n"
        << "  --run-authservicetest            Run the AuthService tests\n"
        << "  --run-credentialstoretest        Run the CredentialStore tests\n"
        << "  --run-pullrequestservicetest     Run the PullRequestService tests\n"
        << "  --run-pullrequestmodeltest       Run the PullRequestModel tests\n"
        << "  --run-codereviewservicetest       Run the CodeReviewService tests\n"
        << "  --run-reviewfindingmodeltest      Run the ReviewFindingModel tests\n"
        << "  --run-clicommandparsertest        Run the CliCommandParser tests\n"
        << "  --run-generatecommitcommandtest   Run the GenerateCommitCommand tests\n"
        << "  --run-reviewcommandtest           Run the ReviewCommand tests\n"
        << "  --run-all-tests                  Run all test suites\n"
        // ====================================================================
        // [TEST_HELP_END]
        // ====================================================================
        << "\n"
        << "Without any test options, SakiGit launches the graphical interface.\n";
}

// ============================================================================
// [TEST_FUNCTIONS_BEGIN] — 删除此区块可移除所有测试功能
// ============================================================================

template<typename TestClass>
int runSingleTest(const char* testName)
{
    QTextStream out(stdout);
    QTextStream err(stderr);

    out << "=== " << testName << " ===\n"
        << "Running " << testName << "..." << Qt::endl;

    TestClass test;
    QString errorMessage;

    if (!test.runAll(&errorMessage)) {
        err << "FAIL: " << testName << " failed: " << errorMessage << Qt::endl;
        return 1;
    }

    out << "PASS: " << testName << " passed." << Qt::endl;
    return 0;
}

template<typename TestClass>
bool runAndReport(QTextStream& out, QTextStream& err, const char* name)
{
    out << "--- " << name << " ---" << Qt::endl;
    TestClass test;
    QString errorMessage;

    if (!test.runAll(&errorMessage)) {
        err << "FAIL: " << name << ": " << errorMessage << Qt::endl;
        return false;
    }

    out << "PASS: " << name << " passed." << Qt::endl;
    return true;
}

int runAllTests()
{
    QTextStream out(stdout);
    QTextStream err(stderr);

    out << "=== Running All Tests ===\n" << Qt::endl;

    int failedCount = 0;

    if (!runAndReport<DiffParseTest>(out, err, "DiffParseTest"))                   ++failedCount;
    if (!runAndReport<GitCommandExecutorTest>(out, err, "GitCommandExecutorTest")) ++failedCount;
    if (!runAndReport<RepositoryServiceTest>(out, err, "RepositoryServiceTest"))   ++failedCount;
    if (!runAndReport<BranchServiceTest>(out, err, "BranchServiceTest"))           ++failedCount;
    if (!runAndReport<SyncServiceTest>(out, err, "SyncServiceTest"))               ++failedCount;
    if (!runAndReport<SettingServiceTest>(out, err, "SettingServiceTest"))         ++failedCount;
    if (!runAndReport<FileChangeModelTest>(out, err, "FileChangeModelTest"))       ++failedCount;
    if (!runAndReport<CommitHistoryModelTest>(out, err, "CommitHistoryModelTest")) ++failedCount;
    if (!runAndReport<BranchListModelTest>(out, err, "BranchListModelTest"))       ++failedCount;
    if (!runAndReport<StashServiceTest>(out, err, "StashServiceTest"))             ++failedCount;
    if (!runAndReport<StashListModelTest>(out, err, "StashListModelTest"))         ++failedCount;
    if (!runAndReport<RemoteServiceTest>(out, err, "RemoteServiceTest"))           ++failedCount;
    if (!runAndReport<AIServiceTest>(out, err, "AIServiceTest"))                   ++failedCount;
    if (!runAndReport<CommitMessageServiceTest>(out, err, "CommitMessageServiceTest")) ++failedCount;
    if (!runAndReport<AuthServiceTest>(out, err, "AuthServiceTest"))               ++failedCount;
    if (!runAndReport<CredentialStoreTest>(out, err, "CredentialStoreTest"))       ++failedCount;
    if (!runAndReport<PullRequestServiceTest>(out, err, "PullRequestServiceTest")) ++failedCount;
    if (!runAndReport<PullRequestModelTest>(out, err, "PullRequestModelTest"))     ++failedCount;
    if (!runAndReport<CodeReviewServiceTest>(out, err, "CodeReviewServiceTest"))       ++failedCount;
    if (!runAndReport<ReviewFindingModelTest>(out, err, "ReviewFindingModelTest"))     ++failedCount;
    if (!runAndReport<CliCommandParserTest>(out, err, "CliCommandParserTest"))         ++failedCount;
    if (!runAndReport<GenerateCommitCommandTest>(out, err, "GenerateCommitCommandTest")) ++failedCount;
    if (!runAndReport<ReviewCommandTest>(out, err, "ReviewCommandTest"))               ++failedCount;

    out << "\n=== Test Summary: ";

    if (failedCount == 0) {
        out << "All tests passed." << Qt::endl;
        return 0;
    }

    out << failedCount << " test suite(s) failed." << Qt::endl;
    return 1;
}

// ============================================================================
// [TEST_FUNCTIONS_END]
// ============================================================================

} // anonymous namespace

int main(int argc, char* argv[])
{
    // 在创建 QApplication 之前检查运行模式，
    // 测试模式使用 QCoreApplication（无需 GUI 支持），
    // 正常模式使用 QApplication（完整图形界面）。
    // 直接从 argv 构建参数列表（不能在 QApplication 创建前调用 arguments()）
    QStringList arguments;
    arguments.reserve(argc);
    for (int i = 0; i < argc; ++i) {
        arguments.append(QString::fromLocal8Bit(argv[i]));
    }

    const RunMode mode = detectRunMode(arguments);

    // Windows GUI 子系统默认无控制台，CLI/Help/Test 模式需要附加到父控制台
#ifdef Q_OS_WIN
    if (mode != RunMode::Normal) {
        AttachConsole(ATTACH_PARENT_PROCESS);
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
    }
#endif

    switch (mode) {

    // =========================================================================
    // Production modes（生产代码，勿删）
    // =========================================================================

    case RunMode::Help: {
        QCoreApplication coreApp(argc, argv);
        printHelp();
        return 0;
    }

    case RunMode::Cli: {
        extern int cliMain(int argc, char* argv[]);
        return cliMain(argc, argv);
    }

    // =========================================================================
    // [TEST_SWITCH_BEGIN] — 删除此区块可移除所有测试功能
    // =========================================================================

    case RunMode::AllTests: {
        QCoreApplication coreApp(argc, argv);
        return runAllTests();
    }

    // 测试模式统一通过模板宏展开
#define SAKIGIT_RUN_TEST(TestClass, TestName) \
    case RunMode::TestClass: { \
        QCoreApplication coreApp(argc, argv); \
        return runSingleTest<TestClass>(TestName); \
    }

    SAKIGIT_RUN_TEST(DiffParseTest,           "DiffParseTest")
    SAKIGIT_RUN_TEST(GitCommandExecutorTest,   "GitCommandExecutorTest")
    SAKIGIT_RUN_TEST(RepositoryServiceTest,    "RepositoryServiceTest")
    SAKIGIT_RUN_TEST(BranchServiceTest,        "BranchServiceTest")
    SAKIGIT_RUN_TEST(SyncServiceTest,          "SyncServiceTest")
    SAKIGIT_RUN_TEST(SettingServiceTest,       "SettingServiceTest")
    SAKIGIT_RUN_TEST(FileChangeModelTest,      "FileChangeModelTest")
    SAKIGIT_RUN_TEST(CommitHistoryModelTest,   "CommitHistoryModelTest")
    SAKIGIT_RUN_TEST(BranchListModelTest,      "BranchListModelTest")
    SAKIGIT_RUN_TEST(StashServiceTest,         "StashServiceTest")
    SAKIGIT_RUN_TEST(StashListModelTest,       "StashListModelTest")
    SAKIGIT_RUN_TEST(RemoteServiceTest,        "RemoteServiceTest")
    SAKIGIT_RUN_TEST(AIServiceTest,            "AIServiceTest")
    SAKIGIT_RUN_TEST(CommitMessageServiceTest,  "CommitMessageServiceTest")
    SAKIGIT_RUN_TEST(AuthServiceTest,          "AuthServiceTest")
    SAKIGIT_RUN_TEST(CredentialStoreTest,      "CredentialStoreTest")
    SAKIGIT_RUN_TEST(PullRequestServiceTest,   "PullRequestServiceTest")
    SAKIGIT_RUN_TEST(PullRequestModelTest,     "PullRequestModelTest")
    SAKIGIT_RUN_TEST(CodeReviewServiceTest,      "CodeReviewServiceTest")
    SAKIGIT_RUN_TEST(ReviewFindingModelTest,     "ReviewFindingModelTest")
    SAKIGIT_RUN_TEST(CliCommandParserTest,       "CliCommandParserTest")
    SAKIGIT_RUN_TEST(GenerateCommitCommandTest,   "GenerateCommitCommandTest")
    SAKIGIT_RUN_TEST(ReviewCommandTest,           "ReviewCommandTest")

#undef SAKIGIT_RUN_TEST

    // =========================================================================
    // [TEST_SWITCH_END]
    // =========================================================================

    case RunMode::Normal:
    default:
        break;
    }

    // Production: 启动图形界面
    {
        QApplication qtApplication(argc, argv);
        Application application(qtApplication);

        const int exitCode = application.run();

        if (exitCode != 0 && !application.lastError().isEmpty()) {
            Logger::instance().error(application.lastError(), QStringLiteral("Main"));
        }

        return exitCode;
    }
}
