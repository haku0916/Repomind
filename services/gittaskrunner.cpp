#include "gittaskrunner.h"

#include <QMetaObject>
#include <QMetaType>
#include <QPointer>
#include <QtConcurrent/QtConcurrent>

GitTaskRunner::GitTaskRunner(QObject* parent)
    : QObject(parent),
    m_activeTaskCount(0)
{
    qRegisterMetaType<Repository>("Repository");
    qRegisterMetaType<Diff>("Diff");
    qRegisterMetaType<QList<FileChange>>("QList<FileChange>");
    qRegisterMetaType<QList<Commit>>("QList<Commit>");
    qRegisterMetaType<QList<Branch>>("QList<Branch>");
    qRegisterMetaType<QList<Stash>>("QList<Stash>");
    qRegisterMetaType<QList<Remote>>("QList<Remote>");
}

QString GitTaskRunner::gitExecutablePath() const
{
    return m_service.gitExecutablePath();
}

void GitTaskRunner::setGitExecutablePath(const QString& gitExecutablePath)
{
    m_service.setGitExecutablePath(gitExecutablePath);
}

int GitTaskRunner::timeoutMs() const
{
    return m_service.timeoutMs();
}

void GitTaskRunner::setTimeoutMs(int timeoutMs)
{
    m_service.setTimeoutMs(timeoutMs);
}

bool GitTaskRunner::isBusy() const
{
    return m_activeTaskCount > 0;
}

int GitTaskRunner::activeTaskCount() const
{
    return m_activeTaskCount;
}

void GitTaskRunner::checkGitAvailable()
{
    const QString taskName = QStringLiteral("checkGitAvailable");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, taskName]() {
        const Result<void> result = service.checkGitAvailable();

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, taskName]() {
            if (!self) {
                return;
            }

            emit self->gitAvailableChecked(result.isSuccess(), result.errorMessage());
            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::openRepository(const QString& repositoryPath)
{
    const QString taskName = QStringLiteral("openRepository");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, repositoryPath, taskName]() {
        const Result<Repository> result = service.openRepository(repositoryPath);

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, repositoryPath, taskName]() {
            if (!self) {
                return;
            }

            if (result.isSuccess()) {
                emit self->repositoryOpened(true, repositoryPath, result.value(), QString());
            } else {
                emit self->repositoryOpened(false, repositoryPath, Repository(), result.errorMessage());
            }

            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::loadStatus(const QString& repositoryPath)
{
    const QString taskName = QStringLiteral("loadStatus");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, repositoryPath, taskName]() {
        const Result<QList<FileChange>> result = service.status(repositoryPath);

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, repositoryPath, taskName]() {
            if (!self) {
                return;
            }

            if (result.isSuccess()) {
                emit self->statusLoaded(true, repositoryPath, result.value(), QString());
            } else {
                emit self->statusLoaded(false, repositoryPath, QList<FileChange>(), result.errorMessage());
            }

            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::loadRawDiff(const QString& repositoryPath, const QString& filePath)
{
    const QString taskName = QStringLiteral("loadRawDiff");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, repositoryPath, filePath, taskName]() {
        const Result<QString> result = service.rawDiff(repositoryPath, filePath);

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, repositoryPath, filePath, taskName]() {
            if (!self) {
                return;
            }

            if (result.isSuccess()) {
                emit self->rawDiffLoaded(true, repositoryPath, filePath, result.value(), QString());
            } else {
                emit self->rawDiffLoaded(false, repositoryPath, filePath, QString(), result.errorMessage());
            }

            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::loadDiff(const QString& repositoryPath, const QString& filePath)
{
    const QString taskName = QStringLiteral("loadDiff");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, repositoryPath, filePath, taskName]() {
        const Result<Diff> result = service.diff(repositoryPath, filePath);

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, repositoryPath, filePath, taskName]() {
            if (!self) {
                return;
            }

            if (result.isSuccess()) {
                emit self->diffLoaded(true, repositoryPath, filePath, result.value(), QString());
            } else {
                emit self->diffLoaded(false, repositoryPath, filePath, Diff(), result.errorMessage());
            }

            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::loadCommitHistory(const QString& repositoryPath, int maxCount)
{
    const QString taskName = QStringLiteral("loadCommitHistory");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, repositoryPath, maxCount, taskName]() {
        const Result<QList<Commit>> result = service.commitHistory(repositoryPath, maxCount);

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, repositoryPath, taskName]() {
            if (!self) {
                return;
            }

            if (result.isSuccess()) {
                emit self->commitHistoryLoaded(true, repositoryPath, result.value(), QString());
            } else {
                emit self->commitHistoryLoaded(false, repositoryPath, QList<Commit>(), result.errorMessage());
            }

            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::loadBranches(const QString& repositoryPath)
{
    const QString taskName = QStringLiteral("loadBranches");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, repositoryPath, taskName]() {
        const Result<QList<Branch>> result = service.branches(repositoryPath);

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, repositoryPath, taskName]() {
            if (!self) {
                return;
            }

            if (result.isSuccess()) {
                emit self->branchesLoaded(true, repositoryPath, result.value(), QString());
            } else {
                emit self->branchesLoaded(false, repositoryPath, QList<Branch>(), result.errorMessage());
            }

            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::loadCurrentBranch(const QString& repositoryPath)
{
    const QString taskName = QStringLiteral("loadCurrentBranch");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, repositoryPath, taskName]() {
        const Result<QString> result = service.currentBranch(repositoryPath);

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, repositoryPath, taskName]() {
            if (!self) {
                return;
            }

            if (result.isSuccess()) {
                emit self->currentBranchLoaded(true, repositoryPath, result.value(), QString());
            } else {
                emit self->currentBranchLoaded(false, repositoryPath, QString(), result.errorMessage());
            }

            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::stageFile(const QString& repositoryPath, const QString& filePath)
{
    const QString taskName = QStringLiteral("stageFile");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, repositoryPath, filePath, taskName]() {
        const Result<void> result = service.stageFile(repositoryPath, filePath);

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, repositoryPath, filePath, taskName]() {
            if (!self) {
                return;
            }

            emit self->fileStaged(result.isSuccess(), repositoryPath, filePath, result.errorMessage());
            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::unstageFile(const QString& repositoryPath, const QString& filePath)
{
    const QString taskName = QStringLiteral("unstageFile");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, repositoryPath, filePath, taskName]() {
        const Result<void> result = service.unstageFile(repositoryPath, filePath);

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, repositoryPath, filePath, taskName]() {
            if (!self) {
                return;
            }

            emit self->fileUnstaged(result.isSuccess(), repositoryPath, filePath, result.errorMessage());
            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::commit(const QString& repositoryPath, const QString& message)
{
    const QString taskName = QStringLiteral("commit");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, repositoryPath, message, taskName]() {
        const Result<void> result = service.commit(repositoryPath, message);

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, repositoryPath, taskName]() {
            if (!self) {
                return;
            }

            emit self->commitFinished(result.isSuccess(), repositoryPath, result.errorMessage());
            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::fetch(const QString& repositoryPath, const QString& remoteName)
{
    const QString taskName = QStringLiteral("fetch");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, repositoryPath, remoteName, taskName]() {
        const Result<void> result = service.fetch(repositoryPath, remoteName);

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, repositoryPath, remoteName, taskName]() {
            if (!self) {
                return;
            }

            emit self->fetchFinished(result.isSuccess(), repositoryPath, remoteName, result.errorMessage());
            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::pull(const QString& repositoryPath)
{
    const QString taskName = QStringLiteral("pull");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, repositoryPath, taskName]() {
        const Result<void> result = service.pull(repositoryPath);

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, repositoryPath, taskName]() {
            if (!self) {
                return;
            }

            emit self->pullFinished(result.isSuccess(), repositoryPath, result.errorMessage());
            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::push(const QString& repositoryPath,
                         const QString& remoteName,
                         const QString& branchName)
{
    const QString taskName = QStringLiteral("push");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, repositoryPath, remoteName, branchName, taskName]() {
        const Result<void> result = service.push(repositoryPath, remoteName, branchName);

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, repositoryPath, remoteName, branchName, taskName]() {
            if (!self) {
                return;
            }

            emit self->pushFinished(result.isSuccess(),
                                    repositoryPath,
                                    remoteName,
                                    branchName,
                                    result.errorMessage());

            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::checkoutBranch(const QString& repositoryPath, const QString& branchName)
{
    const QString taskName = QStringLiteral("checkoutBranch");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, repositoryPath, branchName, taskName]() {
        const Result<void> result = service.checkoutBranch(repositoryPath, branchName);

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, repositoryPath, branchName, taskName]() {
            if (!self) {
                return;
            }

            emit self->branchCheckoutFinished(result.isSuccess(),
                                              repositoryPath,
                                              branchName,
                                              result.errorMessage());
            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::loadStashes(const QString& repositoryPath)
{
    const QString taskName = QStringLiteral("loadStashes");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, repositoryPath, taskName]() {
        const Result<std::vector<Stash>> result = service.listStashes(repositoryPath);

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, repositoryPath, taskName]() {
            if (!self) {
                return;
            }

            if (result.isSuccess()) {
                const std::vector<Stash>& v = result.value();
                const QList<Stash> stashes(v.begin(), v.end());
                emit self->stashesLoaded(true, repositoryPath, stashes, QString());
            } else {
                emit self->stashesLoaded(false, repositoryPath, QList<Stash>(), result.errorMessage());
            }

            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::loadRemotes(const QString& repositoryPath)
{
    const QString taskName = QStringLiteral("loadRemotes");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, repositoryPath, taskName]() {
        const Result<std::vector<Remote>> result = service.remoteDetails(repositoryPath);

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, repositoryPath, taskName]() {
            if (!self) {
                return;
            }

            if (result.isSuccess()) {
                const std::vector<Remote>& v = result.value();
                const QList<Remote> remotes(v.begin(), v.end());
                emit self->remotesLoaded(true, repositoryPath, remotes, QString());
            } else {
                emit self->remotesLoaded(false, repositoryPath, QList<Remote>(), result.errorMessage());
            }

            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::loadCommitGraph(const QString& repositoryPath)
{
    const QString taskName = QStringLiteral("loadCommitGraph");
    startTask(taskName);

    const GitService service = m_service;
    QPointer<GitTaskRunner> self(this);

    QtConcurrent::run([self, service, repositoryPath, taskName]() {
        const Result<QList<Commit>> result = service.commitGraph(repositoryPath);

        if (!self) {
            return;
        }

        QMetaObject::invokeMethod(self.data(), [self, result, repositoryPath, taskName]() {
            if (!self) {
                return;
            }

            if (result.isSuccess()) {
                emit self->commitGraphLoaded(true, repositoryPath, result.value(), QString());
            } else {
                emit self->commitGraphLoaded(false, repositoryPath, QList<Commit>(), result.errorMessage());
            }

            self->finishTask(taskName);
        }, Qt::QueuedConnection);
    });
}

void GitTaskRunner::startTask(const QString& taskName)
{
    const bool wasBusy = isBusy();

    ++m_activeTaskCount;

    emit taskStarted(taskName);

    if (!wasBusy && isBusy()) {
        emit busyChanged(true);
    }
}

void GitTaskRunner::finishTask(const QString& taskName)
{
    if (m_activeTaskCount > 0) {
        --m_activeTaskCount;
    }

    emit taskFinished(taskName);

    if (!isBusy()) {
        emit busyChanged(false);
    }
}
