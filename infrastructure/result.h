#ifndef RESULT_H
#define RESULT_H

#include <QString>
#include <QtGlobal>

#include <optional>
#include <utility>

template <typename T>
class Result
{
public:
    // 创建一个默认失败的结果对象
    Result()
        : m_success(false)
    {
    }

    // 创建一个成功结果，并复制保存返回值
    static Result<T> success(const T& value)
    {
        Result<T> result;
        result.m_success = true;
        result.m_value = value;
        return result;
    }

    // 创建一个成功结果，并移动保存返回值
    static Result<T> success(T&& value)
    {
        Result<T> result;
        result.m_success = true;
        result.m_value = std::move(value);
        return result;
    }

    // 创建一个失败结果，并保存错误信息
    static Result<T> failure(const QString& errorMessage)
    {
        Result<T> result;
        result.m_success = false;
        result.m_errorMessage = errorMessage;
        return result;
    }

    // 判断操作是否成功
    bool isSuccess() const
    {
        return m_success;
    }

    // 判断操作是否失败
    bool isFailure() const
    {
        return !m_success;
    }

    // 判断结果中是否包含返回值
    bool hasValue() const
    {
        return m_value.has_value();
    }

    // 以只读方式获取返回值
    const T& value() const
    {
        Q_ASSERT(m_value.has_value());
        return *m_value;
    }

    // 以可修改方式获取返回值
    T& value()
    {
        Q_ASSERT(m_value.has_value());
        return *m_value;
    }

    // 获取返回值；如果没有值，则返回默认值
    T valueOr(const T& defaultValue) const
    {
        if (m_value.has_value()) {
            return *m_value;
        }

        return defaultValue;
    }

    // 获取失败时的错误信息
    QString errorMessage() const
    {
        return m_errorMessage;
    }

private:
    bool m_success;
    std::optional<T> m_value;
    QString m_errorMessage;
};

template <>
class Result<void>
{
public:
    // 创建一个默认失败的无返回值结果对象
    Result()
        : m_success(false)
    {
    }

    // 创建一个成功的无返回值结果
    static Result<void> success()
    {
        Result<void> result;
        result.m_success = true;
        return result;
    }

    // 创建一个失败的无返回值结果，并保存错误信息
    static Result<void> failure(const QString& errorMessage)
    {
        Result<void> result;
        result.m_success = false;
        result.m_errorMessage = errorMessage;
        return result;
    }

    // 判断操作是否成功
    bool isSuccess() const
    {
        return m_success;
    }

    // 判断操作是否失败
    bool isFailure() const
    {
        return !m_success;
    }

    // 获取失败时的错误信息
    QString errorMessage() const
    {
        return m_errorMessage;
    }

private:
    bool m_success;
    QString m_errorMessage;
};

#endif // RESULT_H
