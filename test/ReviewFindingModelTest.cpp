#include "ReviewFindingModelTest.h"
#include "domain/ReviewFinding.h"
#include "models/ReviewFindingModel.h"

#include <QString>

ReviewFindingModelTest::ReviewFindingModelTest() = default;

bool ReviewFindingModelTest::runAll(QString* errorMessage)
{
    if (!modelRowCountAfterSetFindings(errorMessage)) return false;
    if (!modelDataRoles(errorMessage)) return false;
    if (!modelRoleNames(errorMessage)) return false;
    if (!modelFindingAt(errorMessage)) return false;
    if (!modelClear(errorMessage)) return false;
    if (!modelSetFindingsReplaces(errorMessage)) return false;
    if (!modelSeverityCounts(errorMessage)) return false;
    if (!modelIsEmpty(errorMessage)) return false;
    return true;
}

bool ReviewFindingModelTest::modelRowCountAfterSetFindings(QString* errorMessage) const
{
    ReviewFindingModel model;

    // 初始为空
    if (model.rowCount() != 0) {
        if (errorMessage) *errorMessage = QStringLiteral("Initial model should have 0 rows");
        return false;
    }

    // 设置 3 个发现
    std::vector<ReviewFinding> findings;
    for (int i = 0; i < 3; ++i) {
        ReviewFinding f;
        f.setFilePath(QStringLiteral("file%1.cpp").arg(i));
        f.setTitle(QStringLiteral("Issue %1").arg(i));
        f.setSeverity(QStringLiteral("medium"));
        findings.push_back(f);
    }
    model.setFindings(findings);

    if (model.rowCount() != 3) {
        if (errorMessage)
            *errorMessage = QStringLiteral("Model should have 3 rows, got %1").arg(model.rowCount());
        return false;
    }

    return true;
}

bool ReviewFindingModelTest::modelDataRoles(QString* errorMessage) const
{
    ReviewFindingModel model;

    std::vector<ReviewFinding> findings;
    ReviewFinding f;
    f.setFilePath(QStringLiteral("src/test.cpp"));
    f.setLineNumber(42);
    f.setSeverity(QStringLiteral("high"));
    f.setCategory(QStringLiteral("bug"));
    f.setTitle(QStringLiteral("Test title"));
    f.setMessage(QStringLiteral("Test message"));
    f.setSuggestion(QStringLiteral("Test suggestion"));
    findings.push_back(f);
    model.setFindings(findings);

    const QModelIndex idx = model.index(0);

    // 验证各角色
    if (idx.data(ReviewFindingModel::FilePathRole).toString() != QStringLiteral("src/test.cpp")) {
        if (errorMessage) *errorMessage = QStringLiteral("FilePathRole mismatch");
        return false;
    }

    if (idx.data(ReviewFindingModel::LineNumberRole).toInt() != 42) {
        if (errorMessage) *errorMessage = QStringLiteral("LineNumberRole mismatch");
        return false;
    }

    if (idx.data(ReviewFindingModel::SeverityRole).toString() != QStringLiteral("high")) {
        if (errorMessage) *errorMessage = QStringLiteral("SeverityRole mismatch");
        return false;
    }

    if (idx.data(Qt::DisplayRole).toString() != QStringLiteral("Test title")) {
        if (errorMessage) *errorMessage = QStringLiteral("DisplayRole should return title");
        return false;
    }

    // SeverityWeightRole
    if (idx.data(ReviewFindingModel::SeverityWeightRole).toInt() != 4) { // high = 4
        if (errorMessage)
            *errorMessage = QStringLiteral("SeverityWeightRole mismatch: got %1")
                                .arg(idx.data(ReviewFindingModel::SeverityWeightRole).toInt());
        return false;
    }

    return true;
}

bool ReviewFindingModelTest::modelRoleNames(QString* errorMessage) const
{
    ReviewFindingModel model;
    const QHash<int, QByteArray> names = model.roleNames();

    if (names.isEmpty()) {
        if (errorMessage) *errorMessage = QStringLiteral("Role names should not be empty");
        return false;
    }

    if (!names.contains(ReviewFindingModel::FilePathRole)) {
        if (errorMessage) *errorMessage = QStringLiteral("Role names should contain FilePathRole");
        return false;
    }

    return true;
}

bool ReviewFindingModelTest::modelFindingAt(QString* errorMessage) const
{
    ReviewFindingModel model;

    std::vector<ReviewFinding> findings;
    ReviewFinding f;
    f.setFilePath(QStringLiteral("first.cpp"));
    f.setTitle(QStringLiteral("First"));
    findings.push_back(f);
    model.setFindings(findings);

    // 有效索引
    ReviewFinding retrieved = model.findingAt(0);
    if (retrieved.filePath() != QStringLiteral("first.cpp")) {
        if (errorMessage) *errorMessage = QStringLiteral("findingAt(0) mismatch");
        return false;
    }

    // 无效索引
    ReviewFinding invalid = model.findingAt(999);
    if (invalid.isValid()) {
        if (errorMessage) *errorMessage = QStringLiteral("findingAt(999) should return invalid");
        return false;
    }

    // 负索引
    ReviewFinding negative = model.findingAt(-1);
    if (negative.isValid()) {
        if (errorMessage) *errorMessage = QStringLiteral("findingAt(-1) should return invalid");
        return false;
    }

    return true;
}

bool ReviewFindingModelTest::modelClear(QString* errorMessage) const
{
    ReviewFindingModel model;

    std::vector<ReviewFinding> findings;
    ReviewFinding f;
    f.setFilePath(QStringLiteral("test.cpp"));
    f.setTitle(QStringLiteral("Test"));
    findings.push_back(f);
    model.setFindings(findings);

    model.clear();

    if (model.rowCount() != 0) {
        if (errorMessage)
            *errorMessage = QStringLiteral("After clear(), rowCount should be 0, got %1")
                                .arg(model.rowCount());
        return false;
    }

    if (!model.isEmpty()) {
        if (errorMessage) *errorMessage = QStringLiteral("After clear(), model should be empty");
        return false;
    }

    return true;
}

bool ReviewFindingModelTest::modelSetFindingsReplaces(QString* errorMessage) const
{
    ReviewFindingModel model;

    // 第一组数据
    {
        std::vector<ReviewFinding> findings;
        ReviewFinding f;
        f.setFilePath(QStringLiteral("a.cpp"));
        f.setTitle(QStringLiteral("A"));
        findings.push_back(f);
        model.setFindings(findings);
    }

    // 第二组数据（替换）
    {
        std::vector<ReviewFinding> findings;
        for (int i = 0; i < 5; ++i) {
            ReviewFinding f;
            f.setFilePath(QStringLiteral("file%1.cpp").arg(i));
            f.setTitle(QStringLiteral("Issue %1").arg(i));
            findings.push_back(f);
        }
        model.setFindings(findings);
    }

    if (model.rowCount() != 5) {
        if (errorMessage)
            *errorMessage = QStringLiteral("After replace, rowCount should be 5, got %1")
                                .arg(model.rowCount());
        return false;
    }

    if (model.findingAt(0).filePath() != QStringLiteral("file0.cpp")) {
        if (errorMessage) *errorMessage = QStringLiteral("After replace, first item mismatch");
        return false;
    }

    return true;
}

bool ReviewFindingModelTest::modelSeverityCounts(QString* errorMessage) const
{
    ReviewFindingModel model;

    std::vector<ReviewFinding> findings;
    // 2 critical, 1 high, 0 medium, 1 low, 0 info
    for (int i = 0; i < 2; ++i) {
        ReviewFinding f;
        f.setFilePath(QStringLiteral("critical%1.cpp").arg(i));
        f.setTitle(QStringLiteral("Critical %1").arg(i));
        f.setSeverity(QStringLiteral("critical"));
        findings.push_back(f);
    }
    {
        ReviewFinding f;
        f.setFilePath(QStringLiteral("high.cpp"));
        f.setTitle(QStringLiteral("High"));
        f.setSeverity(QStringLiteral("high"));
        findings.push_back(f);
    }
    {
        ReviewFinding f;
        f.setFilePath(QStringLiteral("low.cpp"));
        f.setTitle(QStringLiteral("Low"));
        f.setSeverity(QStringLiteral("low"));
        findings.push_back(f);
    }
    model.setFindings(findings);

    if (model.totalCount() != 4) {
        if (errorMessage) *errorMessage = QStringLiteral("totalCount mismatch");
        return false;
    }
    if (model.criticalCount() != 2) {
        if (errorMessage) *errorMessage = QStringLiteral("criticalCount mismatch");
        return false;
    }
    if (model.highCount() != 1) {
        if (errorMessage) *errorMessage = QStringLiteral("highCount mismatch");
        return false;
    }
    if (model.mediumCount() != 0) {
        if (errorMessage) *errorMessage = QStringLiteral("mediumCount mismatch");
        return false;
    }
    if (model.lowCount() != 1) {
        if (errorMessage) *errorMessage = QStringLiteral("lowCount mismatch");
        return false;
    }
    if (model.infoCount() != 0) {
        if (errorMessage) *errorMessage = QStringLiteral("infoCount mismatch");
        return false;
    }

    return true;
}

bool ReviewFindingModelTest::modelIsEmpty(QString* errorMessage) const
{
    ReviewFindingModel model;

    if (!model.isEmpty()) {
        if (errorMessage) *errorMessage = QStringLiteral("New model should be empty");
        return false;
    }

    std::vector<ReviewFinding> findings;
    ReviewFinding f;
    f.setFilePath(QStringLiteral("test.cpp"));
    f.setTitle(QStringLiteral("Test"));
    findings.push_back(f);
    model.setFindings(findings);

    if (model.isEmpty()) {
        if (errorMessage) *errorMessage = QStringLiteral("Model with findings should not be empty");
        return false;
    }

    return true;
}
