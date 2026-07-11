#ifndef PULLREQUEST_H
#define PULLREQUEST_H

#include <QDateTime>
#include <QMetaType>
#include <QString>

class PullRequest
{
public:
    PullRequest();

    int number() const;
    void setNumber(int number);

    QString title() const;
    void setTitle(const QString& title);

    QString body() const;
    void setBody(const QString& body);

    QString state() const;
    void setState(const QString& state);

    QString author() const;
    void setAuthor(const QString& author);

    QString head() const;
    void setHead(const QString& head);

    QString base() const;
    void setBase(const QString& base);

    QString url() const;
    void setUrl(const QString& url);

    QDateTime createdAt() const;
    void setCreatedAt(const QDateTime& createdAt);

    QDateTime updatedAt() const;
    void setUpdatedAt(const QDateTime& updatedAt);

    bool isOpen() const;
    bool isMerged() const;
    bool isValid() const;

    QString displayTitle() const;
    QString displayState() const;

    bool operator==(const PullRequest& other) const;
    bool operator!=(const PullRequest& other) const;

private:
    int m_number;
    QString m_title;
    QString m_body;
    QString m_state;
    QString m_author;
    QString m_head;
    QString m_base;
    QString m_url;
    QDateTime m_createdAt;
    QDateTime m_updatedAt;
};

Q_DECLARE_METATYPE(PullRequest)

#endif // PULLREQUEST_H
