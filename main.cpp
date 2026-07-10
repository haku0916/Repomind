#include "app/application.h"
#include "infrastructure/logger.h"
#include "test/BranchListModelTest.h"
#include "test/BranchServiceTest.h"
#include "test/CommitHistoryModelTest.h"
#include "test/diffparsetest.h"
#include "test/FileChangeModelTest.h"
#include "test/gitcommandexecutortest.h"
#include "test/RepositoryServiceTest.h"
#include "test/SettingServiceTest.h"
#include "test/StashListModelTest.h"
#include "test/RemoteServiceTest.h"
#include "test/StashServiceTest.h"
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
const char* FileChangeModelTestArgument   = "--run-filechangemodeltest";
const char* CommitHistoryModelTestArgument = "--run-commithistorymodeltest";
const char* BranchListModelTestArgument    = "--run-branchlistmodeltest";
const char* StashServiceTestArgument       = "--run-stashservicetest";
const char* StashListModelTestArgument     = "--run-stashlistmodeltest";
const char* RemoteServiceTestArgument      = "--run-remoteservicetest";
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
    FileChangeModelTest,  // 运行 FileChangeModel / DiffLineModel 测试
    CommitHistoryModelTest, // 运行 CommitHistoryModel 测试
    BranchListModelTest,   // 运行 BranchListModel / RepositoryListModel 测试
    StashServiceTest,     // 运行 StashService 测试
    StashListModelTest,   // 运行 StashListModel 测试
    RemoteServiceTest,    // 运行 RemoteService 测试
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

    if (arguments.contains(QString::fromLatin1(FileChangeModelTestArgument))) {
        return RunMode::FileChangeModelTest;
    }

    if (arguments.contains(QString::fromLatin1(CommitHistoryModelTestArgument))) {
        return RunMode::CommitHistoryModelTest;
    }

    if (arguments.contains(QString::fromLatin1(BranchListModelTestArgument))) {
        return RunMode::BranchListModelTest;
    }

    if (arguments.contains(QString::fromLatin1(StashServiceTestArgument))) {
        return RunMode::StashServiceTest;
    }

    if (arguments.contains(QString::fromLatin1(StashListModelTestArgument))) {
        return RunMode::StashListModelTest;
    }

    if (arguments.contains(QString::fromLatin1(RemoteServiceTestArgument))) {
        return RunMode::RemoteServiceTest;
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
        << "  --run-filechangemodeltest         Run the FileChangeModel / DiffLineModel tests\n"
        << "  --run-commithistorymodeltest      Run the CommitHistoryModel tests\n"
        << "  --run-branchlistmodeltest         Run the BranchListModel / RepositoryListModel tests\n"
        << "  --run-stashservicetest            Run the StashService tests\n"
        << "  --run-stashlistmodeltest          Run the StashListModel tests\n"
        << "  --run-remoteservicetest          Run the RemoteService tests\n"
        << "  --run-all-tests                  Run all test suites\n"
        << "  --help                           Show this help message\n"
        << "\n"
        << "Without any test options, RepoMind launches the graphical interface.\n";
}

// 模板函数：运行单个测试类，消除 9 个几乎相同的 runXxxTest() 函数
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

// 模板函数：在 runAllTests 中运行并报告单个测试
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
        return runSingleTest<DiffParseTest>("DiffParseTest");
    }

    case RunMode::GitCommandTest: {
        QCoreApplication coreApp(argc, argv);
        return runSingleTest<GitCommandExecutorTest>("GitCommandExecutorTest");
    }

    case RunMode::RepositoryServiceTest: {
        QCoreApplication coreApp(argc, argv);
        return runSingleTest<RepositoryServiceTest>("RepositoryServiceTest");
    }

    case RunMode::BranchServiceTest: {
        QCoreApplication coreApp(argc, argv);
        return runSingleTest<BranchServiceTest>("BranchServiceTest");
    }

    case RunMode::SyncServiceTest: {
        QCoreApplication coreApp(argc, argv);
        return runSingleTest<SyncServiceTest>("SyncServiceTest");
    }

    case RunMode::SettingServiceTest: {
        QCoreApplication coreApp(argc, argv);
        return runSingleTest<SettingServiceTest>("SettingServiceTest");
    }

    case RunMode::FileChangeModelTest: {
        QCoreApplication coreApp(argc, argv);
        return runSingleTest<FileChangeModelTest>("FileChangeModelTest");
    }

    case RunMode::CommitHistoryModelTest: {
        QCoreApplication coreApp(argc, argv);
        return runSingleTest<CommitHistoryModelTest>("CommitHistoryModelTest");
    }

    case RunMode::BranchListModelTest: {
        QCoreApplication coreApp(argc, argv);
        return runSingleTest<BranchListModelTest>("BranchListModelTest");
    }

    case RunMode::StashServiceTest: {
        QCoreApplication coreApp(argc, argv);
        return runSingleTest<StashServiceTest>("StashServiceTest");
    }

    case RunMode::StashListModelTest: {
        QCoreApplication coreApp(argc, argv);
        return runSingleTest<StashListModelTest>("StashListModelTest");
    }

    case RunMode::RemoteServiceTest: {
        QCoreApplication coreApp(argc, argv);
        return runSingleTest<RemoteServiceTest>("RemoteServiceTest");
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
