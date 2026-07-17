#ifndef AISERVICETEST_H
#define AISERVICETEST_H

#include <QString>

// AIService 测试套件。
// 测试空指针保护、配置检查、API 调用等核心路径。
class AIServiceTest
{
public:
    AIServiceTest();

    // 运行全部测试；失败时 errorMessage 包含详细原因
    bool runAll(QString* errorMessage);

private:
    // 空指针保护
    bool completeWithNullClient(QString* errorMessage) const;
    bool completeWithNullSettings(QString* errorMessage) const;

    // 未配置时调用失败
    bool completeUnconfigured(QString* errorMessage) const;

    // 帮助函数
    bool fail(QString* errorMessage, const QString& message) const;
};

#endif // AISERVICETEST_H
