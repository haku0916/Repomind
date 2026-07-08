#include "app/application.h"
#include "infrastructure/logger.h"
#include "test/BranchServiceTest.h"
#include "test/diffparsetest.h"
#include "test/gitcommandexecutortest.h"
#include "test/RepositoryServiceTest.h"
#include "test/SettingServiceTest.h"
#include "test/SyncServiceTest.h"

#include <QApplication>
#include <QCoreApplication>
#include <QTextStream>

namespace {

// 命令行参数常量
const char* GitCommandExecutorTestArgument = "--run-gitcommandexecutortest";
const char* DiffParseTestArgument         = "--run-diffparsetest";
const char* RepositoryServiceTestArgument = "--run-repositoryservicetest";
const char* BranchServiceTestArgument     = "--run-branchservicetest";
const char* SyncServiceTestArgument       = "--run-syncservicetest";
const char* SettingServiceTestArgument    = "--run-settingsservicetest";
const char* RunAllTestsArgument           = "--run-all-tests";
const char* HelpArgument                  = "--help";

// 测试模式：不需要完整 GUI 支持
enum class RunMode {
    Normal,              // 正常运行图形界面
    GitCommandTest,      // 运行 Git 命令执行器测试
    DiffParseTest,       // 运行 Diff 解析测试
    RepositoryServiceTest, // 运行 RepositoryService 测试
    BranchServiceTest,   // 运行 BranchService 测试
    SyncServiceTest,     // 运行 SyncService 测试
    SettingServiceTest,  // 运行 SettingService 测试
    AllTests,            // 运行所有测试
    Help                 // 显示帮助信息
};

RunMode detectRunMode(const QStringList& arguments)
{
    if (arguments.contains(QString::fromLatin1(HelpArgument))) {
        return RunMode::Help;
    }

    if (arguments.contains(QString::fromLatin1(RunAllTestsArgument))) {
        return RunMode::AllTests;
    }

    if (arguments.contains(QString::fromLatin1(GitCommandExecutorTestArgument))) {
        return RunMode::GitCommandTest;
    }

    if (arguments.contains(QString::fromLatin1(DiffParseTestArgument))) {
        return RunMode::DiffParseTest;
    }

    if (arguments.contains(QString::fromLatin1(RepositoryServiceTestArgument))) {
        return RunMode::RepositoryServiceTest;
    }

    if (arguments.contains(QString::fromLatin1(BranchServiceTestArgument))) {
        return RunMode::BranchServiceTest;
    }

    if (arguments.contains(QString::fromLatin1(SyncServiceTestArgument))) {
        return RunMode::SyncServiceTest;
    }

    if (arguments.contains(QString::fromLatin1(SettingServiceTestArgument))) {
        return RunMode::SettingServiceTest;
    }

    return RunMode::Normal;
}

void printHelp()
{
    QTextStream out(stdout);
    out << "RepoMind - Git Repository Analysis Tool\n"
        << "\n"
        << "Usage: RepoMind [options]\n"
        << "\n"
        << "Options:\n"
        << "  --run-diffparsetest              Run the diff parse unit tests\n"
        << "  --run-gitcommandexecutortest     Run the Git command executor tests\n"
        << "  --run-repositoryservicetest      Run the RepositoryService tests\n"
        << "  --run-branchservicetest          Run the BranchService tests\n"
        << "  --run-syncservicetest            Run the SyncService tests\n"
        << "  --run-settingsservicetest        Run the SettingService tests\n"
        << "  --run-all-tests                  Run all test suites\n"
        << "  --help                           Show this help message\n"
        << "\n"
        << "Without any test options, RepoMind launches the graphical interface.\n";
}

int runGitCommandExecutorTest()
{
    QTextStream out(stdout);
    QTextStream err(stderr);

    out << "=== GitCommandExecutorTest ===\n"
        << "Running GitCommandExecutorTest..." << Qt::endl;

    GitCommandExecutorTest test;
    QString errorMessage;

    if (!test.runAll(&errorMessage)) {
        err << "FAIL: GitCommandExecutorTest failed: " << errorMessage << Qt::endl;
        return 1;
    }

    out << "PASS: GitCommandExecutorTest passed." << Qt::endl;
    return 0;
}

int runDiffParseTest()
{
    QTextStream out(stdout);
    QTextStream err(stderr);

    out << "=== DiffParseTest ===\n"
        << "Running DiffParseTest..." << Qt::endl;

    DiffParseTest test;
    QString errorMessage;

    if (!test.runAll(&errorMessage)) {
        err << "FAIL: DiffParseTest failed: " << errorMessage << Qt::endl;
        return 1;
    }

    out << "PASS: DiffParseTest passed." << Qt::endl;
    return 0;
}

int runRepositoryServiceTest()
{
    QTextStream out(stdout);
    QTextStream err(stderr);

    out << "=== RepositoryServiceTest ===\n"
        << "Running RepositoryServiceTest..." << Qt::endl;

    RepositoryServiceTest test;
    QString errorMessage;

    if (!test.runAll(&errorMessage)) {
        err << "FAIL: RepositoryServiceTest failed: " << errorMessage << Qt::endl;
        return 1;
    }

    out << "PASS: RepositoryServiceTest passed." << Qt::endl;
    return 0;
}

int runBranchServiceTest()
{
    QTextStream out(stdout);
    QTextStream err(stderr);

    out << "=== BranchServiceTest ===\n"
        << "Running BranchServiceTest..." << Qt::endl;

    BranchServiceTest test;
    QString errorMessage;

    if (!test.runAll(&errorMessage)) {
        err << "FAIL: BranchServiceTest failed: " << errorMessage << Qt::endl;
        return 1;
    }

    out << "PASS: BranchServiceTest passed." << Qt::endl;
    return 0;
}

int runSyncServiceTest()
{
    QTextStream out(stdout);
    QTextStream err(stderr);

    out << "=== SyncServiceTest ===\n"
        << "Running SyncServiceTest..." << Qt::endl;

    SyncServiceTest test;
    QString errorMessage;

    if (!test.runAll(&errorMessage)) {
        err << "FAIL: SyncServiceTest failed: " << errorMessage << Qt::endl;
        return 1;
    }

    out << "PASS: SyncServiceTest passed." << Qt::endl;
    return 0;
}

int runSettingServiceTest()
{
    QTextStream out(stdout);
    QTextStream err(stderr);

    out << "=== SettingServiceTest ===\n"
        << "Running SettingServiceTest..." << Qt::endl;

    SettingServiceTest test;
    QString errorMessage;

    if (!test.runAll(&errorMessage)) {
        err << "FAIL: SettingServiceTest failed: " << errorMessage << Qt::endl;
        return 1;
    }

    out << "PASS: SettingServiceTest passed." << Qt::endl;
    return 0;
}

int runAllTests()
{
    QTextStream out(stdout);
    QTextStream err(stderr);

    out << "=== Running All Tests ===\n" << Qt::endl;

    int failedCount = 0;

    // 运行 DiffParseTest
    {
        out << "--- DiffParseTest ---" << Qt::endl;
        DiffParseTest diffTest;
        QString errorMessage;

        if (!diffTest.runAll(&errorMessage)) {
            err << "FAIL: DiffParseTest: " << errorMessage << Qt::endl;
            ++failedCount;
        } else {
            out << "PASS: DiffParseTest passed." << Qt::endl;
        }
    }

    // 运行 GitCommandExecutorTest
    {
        out << "--- GitCommandExecutorTest ---" << Qt::endl;
        GitCommandExecutorTest gitTest;
        QString errorMessage;

        if (!gitTest.runAll(&errorMessage)) {
            err << "FAIL: GitCommandExecutorTest: " << errorMessage << Qt::endl;
            ++failedCount;
        } else {
            out << "PASS: GitCommandExecutorTest passed." << Qt::endl;
        }
    }

    // 运行 RepositoryServiceTest
    {
        out << "--- RepositoryServiceTest ---" << Qt::endl;
        RepositoryServiceTest repoTest;
        QString errorMessage;

        if (!repoTest.runAll(&errorMessage)) {
            err << "FAIL: RepositoryServiceTest: " << errorMessage << Qt::endl;
            ++failedCount;
        } else {
            out << "PASS: RepositoryServiceTest passed." << Qt::endl;
        }
    }

    // 运行 BranchServiceTest
    {
        out << "--- BranchServiceTest ---" << Qt::endl;
        BranchServiceTest branchTest;
        QString errorMessage;

        if (!branchTest.runAll(&errorMessage)) {
            err << "FAIL: BranchServiceTest: " << errorMessage << Qt::endl;
            ++failedCount;
        } else {
            out << "PASS: BranchServiceTest passed." << Qt::endl;
        }
    }

    // 运行 SyncServiceTest
    {
        out << "--- SyncServiceTest ---" << Qt::endl;
        SyncServiceTest syncTest;
        QString errorMessage;

        if (!syncTest.runAll(&errorMessage)) {
            err << "FAIL: SyncServiceTest: " << errorMessage << Qt::endl;
            ++failedCount;
        } else {
            out << "PASS: SyncServiceTest passed." << Qt::endl;
        }
    }

    // 运行 SettingServiceTest
    {
        out << "--- SettingServiceTest ---" << Qt::endl;
        SettingServiceTest settingsTest;
        QString errorMessage;

        if (!settingsTest.runAll(&errorMessage)) {
            err << "FAIL: SettingServiceTest: " << errorMessage << Qt::endl;
            ++failedCount;
        } else {
            out << "PASS: SettingServiceTest passed." << Qt::endl;
        }
    }

    out << "\n=== Test Summary: ";

    if (failedCount == 0) {
        out << "All tests passed." << Qt::endl;
        return 0;
    }

    out << failedCount << " test suite(s) failed." << Qt::endl;
    return 1;
}

} // anonymous namespace

int main(int argc, char* argv[])
{
    // 在创建 QApplication 之前检查运行模式，
    // 测试模式使用 QCoreApplication（无需 GUI 支持），
    // 正常模式使用 QApplication（完整图形界面）。
    const QStringList rawArguments = QCoreApplication::arguments();

    // QCoreApplication::arguments() 在构造前调用时可能为空，
    // 这里直接从 argv 构建参数列表
    QStringList arguments;
    arguments.reserve(argc);
    for (int i = 0; i < argc; ++i) {
        arguments.append(QString::fromLocal8Bit(argv[i]));
    }

    const RunMode mode = detectRunMode(arguments);

    switch (mode) {
    case RunMode::Help: {
        QCoreApplication coreApp(argc, argv);
        printHelp();
        return 0;
    }

    case RunMode::DiffParseTest: {
        QCoreApplication coreApp(argc, argv);
        return runDiffParseTest();
    }

    case RunMode::GitCommandTest: {
        QCoreApplication coreApp(argc, argv);
        return runGitCommandExecutorTest();
    }

    case RunMode::RepositoryServiceTest: {
        QCoreApplication coreApp(argc, argv);
        return runRepositoryServiceTest();
    }

    case RunMode::BranchServiceTest: {
        QCoreApplication coreApp(argc, argv);
        return runBranchServiceTest();
    }

    case RunMode::SyncServiceTest: {
        QCoreApplication coreApp(argc, argv);
        return runSyncServiceTest();
    }

    case RunMode::SettingServiceTest: {
        QCoreApplication coreApp(argc, argv);
        return runSettingServiceTest();
    }

    case RunMode::AllTests: {
        QCoreApplication coreApp(argc, argv);
        return runAllTests();
    }

    case RunMode::Normal:
    default: {
        QApplication qtApplication(argc, argv);

        // 运行正常的图形界面应用
        Application application(qtApplication);

        const int exitCode = application.run();

        if (exitCode != 0 && !application.lastError().isEmpty()) {
            Logger::instance().error(application.lastError(), QStringLiteral("Main"));
        }

        return exitCode;
    }
    }
}
