#ifndef HTTPCLIENT_H
#define HTTPCLIENT_H

#include "result.h"

#include <QByteArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>

// HTTP 客户端封装——用于调用 GitHub REST API。
// 支持 GET / POST / PATCH / PUT，自动处理 JSON 请求头与认证。
class HttpClient : public QObject
{
    Q_OBJECT

public:
    explicit HttpClient(QObject* parent = nullptr);
    virtual ~HttpClient() override;

    // 设置认证 token（GitHub Personal Access Token）
    void setAuthToken(const QString& token);

    // 设置基础 URL（默认为 https://api.github.com）
    void setBaseUrl(const QString& baseUrl);

    // 返回当前基础 URL
    QString baseUrl() const;

    // HTTP 方法（同步阻塞，内部使用 QEventLoop）
    virtual Result<QJsonDocument> get(const QString& path,
                                      const QMap<QString, QString>& params = {});
    virtual Result<QJsonDocument> post(const QString& path,
                                       const QJsonDocument& body);
    virtual Result<QJsonDocument> patch(const QString& path,
                                        const QJsonDocument& body);
    virtual Result<QJsonDocument> put(const QString& path,
                                      const QJsonDocument& body);

    // 上次请求的 HTTP 状态码
    int lastStatusCode() const;
    QString lastResponseBody() const;

    // 网络是否可用（基础连通性检查）
    bool isNetworkAvailable() const;

protected:
    // 供子类覆盖以注入模拟响应
    virtual Result<QByteArray> sendRequest(const QString& method,
                                           const QString& fullUrl,
                                           const QByteArray& bodyData);

private:
    QString buildUrl(const QString& path,
                     const QMap<QString, QString>& params = {}) const;
    QNetworkRequest makeRequest(const QString& fullUrl) const;

    QNetworkAccessManager* m_manager;
    QString m_authToken;
    QString m_baseUrl;
    int m_lastStatusCode;
    QString m_lastResponseBody;
};

#endif // HTTPCLIENT_H
