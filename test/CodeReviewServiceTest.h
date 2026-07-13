#ifndef CODEREVIEWSERVICETEST_H
#define CODEREVIEWSERVICETEST_H

#include <QString>

// CodeReviewService 测试套件。
// 测试空指针保护、空 diff、AI 响应解析等核心路径。
class CodeReviewServiceTest
{
public:
    CodeReviewServiceTest();

    // 运行全部测试；失败时 errorMessage 包含详细原因
    bool runAll(QString* errorMessage);

private:
    // 空指针保护
    bool reviewWithNullGitService(QString* errorMessage) const;
    bool reviewWithNullAIService(QString* errorMessage) const;

    // 空 diff 处理
    bool reviewWithEmptyDiffText(QString* errorMessage) const;

    // ReviewFinding JSON 解析
    bool parseEmptyFindingsArray(QString* errorMessage) const;
    bool parseSingleFinding(QString* errorMessage) const;
    bool parseMultipleFindings(QString* errorMessage) const;
    bool parseInvalidJson(QString* errorMessage) const;
    bool parseMarkdownWrappedJson(QString* errorMessage) const;
    bool parseJsonObjectWrapper(QString* errorMessage) const;

    // 严重度排序验证
    bool verifySeveritySorting(QString* errorMessage) const;

    // 帮助函数
    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // CODEREVIEWSERVICETEST_H
