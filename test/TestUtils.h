#ifndef TESTUTILS_H
#define TESTUTILS_H

#include <QString>

namespace TestUtils {

// 写入失败原因并返回 false，减少各测试类中重复的 fail 方法
inline bool fail(QString* errorMessage, const QString& message)
{
    if (errorMessage) {
        *errorMessage = message;
    }
    return false;
}

} // namespace TestUtils

#endif // TESTUTILS_H
