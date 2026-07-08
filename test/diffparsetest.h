#ifndef DIFFPARSETEST_H
#define DIFFPARSETEST_H

#include <QString>

class DiffParseTest
{
public:
    DiffParseTest();

    // 依次执行本测试类中的全部检查，全部通过返回 true
    bool runAll(QString* errorMessage = nullptr);

    // --- FileChange 状态测试 ---

    // 检查从 porcelain code 解析出的 FileChange 状态是否正确
    bool fileChangeStatusFromPorcelain(QString* errorMessage = nullptr) const;

    // 检查 FileChange 的 setter/getter 以及便捷判断方法
    bool fileChangeStatusGettersAndSetters(QString* errorMessage = nullptr) const;

    // 检查 FileChange 的 operator== / operator!=
    bool fileChangeEquality(QString* errorMessage = nullptr) const;

    // --- Commit 信息保存测试 ---

    // 检查 Commit 的基本字段（hash / summary / body）能否正确保存与读取
    bool commitBasicInfoPersistence(QString* errorMessage = nullptr) const;

    // 检查 Commit 的 setMessage 是否正确拆分 summary 与 body
    bool commitMessageParsing(QString* errorMessage = nullptr) const;

    // 检查 Commit 的作者与提交者信息能否正确保存
    bool commitAuthorInfoPersistence(QString* errorMessage = nullptr) const;

    // --- Branch 当前分支标记测试 ---

    // 检查 Branch 的 isCurrent / setCurrent 是否正确
    bool branchCurrentFlagCorrectness(QString* errorMessage = nullptr) const;

    // 检查 Branch 默认构造时 current 标记为 false
    bool branchDefaultNotCurrent(QString* errorMessage = nullptr) const;

    // --- DiffLine 类型表示测试 ---

    // 检查 DiffLine 能否正确表示新增 / 删除 / 上下文行
    bool diffLineTypeRepresentation(QString* errorMessage = nullptr) const;

    // 检查 GitTypes::diffLineTypeFromLine 函数能否从原始文本识别行类型
    bool diffLineTypeFromLine(QString* errorMessage = nullptr) const;

    // 检查 DiffLine::displayPrefix 返回值
    bool diffLineDisplayPrefix(QString* errorMessage = nullptr) const;

private:
    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // DIFFPARSETEST_H
