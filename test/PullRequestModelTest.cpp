#include "test/PullRequestModelTest.h"

#include "domain/PullRequest.h"
#include "models/PullRequestModel.h"

#include <QModelIndex>

PullRequestModelTest::PullRequestModelTest() = default;

bool PullRequestModelTest::runAll(QString* errorMessage)
{
    if (!modelRowCountTest(errorMessage)) return false;
    if (!modelDataTest(errorMessage)) return false;
    if (!modelClearTest(errorMessage)) return false;
    return true;
}

bool PullRequestModelTest::modelRowCountTest(QString* errorMessage)
{
    PullRequestModel model;

    if (model.rowCount() != 0) {
        return fail(errorMessage, QStringLiteral("empty model rowCount should be 0"));
    }

    PullRequest pr1;
    pr1.setNumber(1);
    pr1.setTitle(QStringLiteral("Fix bug"));

    PullRequest pr2;
    pr2.setNumber(2);
    pr2.setTitle(QStringLiteral("Add feature"));

    model.setPullRequests({pr1, pr2});

    if (model.rowCount() != 2) {
        return fail(errorMessage, QStringLiteral("rowCount should be 2, got %1").arg(model.rowCount()));
    }

    const QModelIndex parent = model.index(0);
    if (model.rowCount(parent) != 0) {
        return fail(errorMessage, QStringLiteral("rowCount with valid parent should be 0"));
    }

    return true;
}

bool PullRequestModelTest::modelDataTest(QString* errorMessage)
{
    PullRequestModel model;

    PullRequest pr;
    pr.setNumber(42);
    pr.setTitle(QStringLiteral("Test PR"));
    pr.setAuthor(QStringLiteral("tester"));
    pr.setState(QStringLiteral("open"));
    pr.setHead(QStringLiteral("feature/branch"));
    pr.setBase(QStringLiteral("main"));

    model.setPullRequests({pr});

    const QModelIndex idx = model.index(0);

    if (model.data(idx, PullRequestModel::NumberRole).toInt() != 42) {
        return fail(errorMessage, QStringLiteral("NumberRole mismatch"));
    }

    if (model.data(idx, PullRequestModel::TitleRole).toString() != QStringLiteral("#42 Test PR")) {
        return fail(errorMessage, QStringLiteral("TitleRole mismatch: %1")
                        .arg(model.data(idx, PullRequestModel::TitleRole).toString()));
    }

    if (model.data(idx, PullRequestModel::AuthorRole).toString() != QStringLiteral("tester")) {
        return fail(errorMessage, QStringLiteral("AuthorRole mismatch"));
    }

    if (model.data(idx, PullRequestModel::StateRole).toString() != QStringLiteral("Open")) {
        return fail(errorMessage, QStringLiteral("StateRole mismatch: %1")
                        .arg(model.data(idx, PullRequestModel::StateRole).toString()));
    }

    // 越界
    const QModelIndex bad = model.index(99);
    if (model.data(bad, Qt::DisplayRole).isValid()) {
        return fail(errorMessage, QStringLiteral("out-of-range data should be invalid"));
    }

    return true;
}

bool PullRequestModelTest::modelClearTest(QString* errorMessage)
{
    PullRequestModel model;

    PullRequest pr;
    pr.setNumber(1);
    model.setPullRequests({pr});

    if (model.rowCount() != 1) {
        return fail(errorMessage, QStringLiteral("should have 1 row before clear"));
    }

    model.clear();
    if (model.rowCount() != 0) {
        return fail(errorMessage, QStringLiteral("rowCount should be 0 after clear"));
    }

    // 重复 clear 不崩溃
    model.clear();
    return true;
}

bool PullRequestModelTest::fail(QString* errorMessage, const QString& message) const
{
    if (errorMessage) {
        *errorMessage = message;
    }
    return false;
}
