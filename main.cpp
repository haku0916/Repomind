#include "app/application.h"
#include "infrastructure/logger.h"
#include "test/diffparsetest.h"
#include "test/gitcommandexecutortest.h"

#include <QApplication>
#include <QTextStream>

namespace {
const char* GitCommandExecutorTestArgument = "--run-gitcommandexecutortest";
const char* DiffParseTestArgument = "--run-diffparsetest";

bool shouldRunGitCommandExecutorTest(const QStringList& arguments)
{
    return arguments.contains(QString::fromLatin1(GitCommandExecutorTestArgument));
}

bool shouldRunDiffParseTest(const QStringList& arguments)
{
    return arguments.contains(QString::fromLatin1(DiffParseTestArgument));
}

int runGitCommandExecutorTest()
{
    QTextStream out(stdout);
    QTextStream err(stderr);

    out << "Running GitCommandExecutorTest..." << Qt::endl;

    GitCommandExecutorTest test;
    QString errorMessage;

    if (!test.runAll(&errorMessage)) {
        err << "GitCommandExecutorTest failed: " << errorMessage << Qt::endl;
        return 1;
    }

    out << "GitCommandExecutorTest passed." << Qt::endl;
    return 0;
}

int runDiffParseTest()
{
    QTextStream out(stdout);
    QTextStream err(stderr);

    out << "Running DiffParseTest..." << Qt::endl;

    DiffParseTest test;
    QString errorMessage;

    if (!test.runAll(&errorMessage)) {
        err << "DiffParseTest failed: " << errorMessage << Qt::endl;
        return 1;
    }

    out << "DiffParseTest passed." << Qt::endl;
    return 0;
}
}

int main(int argc, char* argv[])
{
    QApplication qtApplication(argc, argv);

    if (shouldRunGitCommandExecutorTest(qtApplication.arguments())) {
        return runGitCommandExecutorTest();
    }

    if (shouldRunDiffParseTest(qtApplication.arguments())) {
        return runDiffParseTest();
    }

    Application application(qtApplication);

    const int exitCode = application.run();

    if (exitCode != 0 && !application.lastError().isEmpty()) {
        Logger::instance().error(application.lastError(), QStringLiteral("Main"));
    }

    return exitCode;
}
