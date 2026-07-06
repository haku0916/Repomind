#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QTextStream>
#include <QTimer>

#include "services/gitservice.h"
#include "services/gittaskrunner.h"
#include "infrastructure/gitcommandexecutor.h"
#include "infrastructure/logger.h"
#include "services/settingsservice.h"

static void printTitle(QTextStream& out, const QString& title)
{
    out << "\n========== " << title << " ==========\n";
}

static void printError(QTextStream& out, const QString& message)
{
    out << "[ERROR] " << message << "\n";
}

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    QTextStream out(stdout);

    Logger::instance().setConsoleEnabled(true);
    Logger::instance().info(QStringLiteral("Smoke test started"), QStringLiteral("Main"));

    printTitle(out, QStringLiteral("SettingsService"));

    SettingsService settings;
    settings.setValue(QStringLiteral("test/lastRun"),
                      QDateTime::currentDateTime().toString(Qt::ISODate));
    settings.setTheme(SettingsService::Theme::System);
    settings.sync();

    out << "organizationName: " << settings.organizationName() << "\n";
    out << "applicationName: " << settings.applicationName() << "\n";
    out << "gitExecutablePath: " << settings.gitExecutablePath() << "\n";
    out << "defaultClonePath: " << settings.defaultClonePath() << "\n";

    printTitle(out, QStringLiteral("GitCommandExecutor"));

    GitCommandExecutor executor;
    executor.setGitExecutablePath(settings.gitExecutablePath());

    const Result<void> gitAvailable = executor.checkGitAvailable();

    if (gitAvailable.isFailure()) {
        printError(out, QStringLiteral("Git is not available: ") + gitAvailable.errorMessage());
        return 1;
    }

    out << "Git is available.\n";

    const QString inputPath = app.arguments().value(1, QDir::currentPath());
    const QString repositoryPath = QDir::cleanPath(inputPath);

    out << "test repository path: " << repositoryPath << "\n";

    printTitle(out, QStringLiteral("GitService"));

    GitService gitService;
    gitService.setGitExecutablePath(settings.gitExecutablePath());

    const Result<Repository> openResult = gitService.openRepository(repositoryPath);

    if (openResult.isFailure()) {
        printError(out, QStringLiteral("Open repository failed: ") + openResult.errorMessage());
        out << "\n提示：如果当前运行目录不是 Git 仓库，可以在 Qt Creator 的运行参数中传入仓库路径。\n";
        return 1;
    }

    const Repository repository = openResult.value();

    settings.addRecentRepository(repository);

    out << "repository name: " << repository.displayName() << "\n";
    out << "local path: " << repository.localPath() << "\n";
    out << "current branch: " << repository.currentBranch() << "\n";
    out << "default branch: " << repository.defaultBranch() << "\n";
    out << "remote url: " << repository.remoteUrl() << "\n";
    out << "provider: " << Repository::providerToString(repository.provider()) << "\n";

    printTitle(out, QStringLiteral("Status"));

    const Result<QList<FileChange>> statusResult = gitService.status(repository.localPath());

    if (statusResult.isFailure()) {
        printError(out, statusResult.errorMessage());
    } else {
        const QList<FileChange> changes = statusResult.value();
        out << "changed files: " << changes.size() << "\n";

        for (const FileChange& change : changes) {
            out << " - " << change.displayPath()
            << " [" << change.statusText()
            << ", " << change.stageStateText()
            << "]\n";
        }
    }

    printTitle(out, QStringLiteral("Branches"));

    const Result<QList<Branch>> branchesResult = gitService.branches(repository.localPath());

    if (branchesResult.isFailure()) {
        printError(out, branchesResult.errorMessage());
    } else {
        const QList<Branch> branches = branchesResult.value();
        out << "branch count: " << branches.size() << "\n";

        for (const Branch& branch : branches) {
            out << " - " << branch.displayName();

            if (branch.isCurrent()) {
                out << " [current]";
            }

            out << " [" << Branch::typeToString(branch.type()) << "]"
                << " " << branch.syncStatusText()
                << "\n";
        }
    }

    printTitle(out, QStringLiteral("Commit History"));

    const Result<QList<Commit>> commitsResult = gitService.commitHistory(repository.localPath(), 5);

    if (commitsResult.isFailure()) {
        printError(out, commitsResult.errorMessage());
    } else {
        const QList<Commit> commits = commitsResult.value();
        out << "commit count: " << commits.size() << "\n";

        for (const Commit& commit : commits) {
            out << " - " << commit.shortHash()
            << " " << commit.displayTitle()
            << " by " << commit.displayAuthor()
            << " at " << commit.displayDate()
            << "\n";
        }
    }

    printTitle(out, QStringLiteral("Diff"));

    const Result<Diff> diffResult = gitService.diff(repository.localPath());

    if (diffResult.isFailure()) {
        printError(out, diffResult.errorMessage());
    } else {
        const Diff diff = diffResult.value();

        out << "diff files: " << diff.fileCount() << "\n";
        out << "added lines: " << diff.addedLineCount() << "\n";
        out << "removed lines: " << diff.removedLineCount() << "\n";
    }

    printTitle(out, QStringLiteral("GitTaskRunner Async Test"));

    GitTaskRunner runner;
    runner.setGitExecutablePath(settings.gitExecutablePath());

    QObject::connect(&runner, &GitTaskRunner::taskStarted, &app, [&out](const QString& taskName) {
        out << "async task started: " << taskName << "\n";
    });

    QObject::connect(&runner, &GitTaskRunner::taskFinished, &app, [&out](const QString& taskName) {
        out << "async task finished: " << taskName << "\n";
    });

    QObject::connect(&runner,
                     &GitTaskRunner::statusLoaded,
                     &app,
                     [&app, &out](bool success,
                                  const QString& repositoryPath,
                                  const QList<FileChange>& changes,
                                  const QString& errorMessage) {
                         out << "async status repository: " << repositoryPath << "\n";

                         if (!success) {
                             printError(out, errorMessage);
                         } else {
                             out << "async changed files: " << changes.size() << "\n";
                         }

                         out << "\nAll smoke tests finished.\n";
                         app.quit();
                     });

    QTimer::singleShot(60000, &app, [&app, &out]() {
        printError(out, QStringLiteral("Async test timed out."));
        app.quit();
    });

    runner.loadStatus(repository.localPath());

    return app.exec();
}
