#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <QDateTime>
#include <QMetaType>
#include <QString>

class Repository
{
public:
    enum class Provider {
        Unknown,
        GitHub,
        GitLab,
        Bitbucket,
        Other
    };

    enum class State {
        Unknown,
        Ready,
        Missing,
        NotGitRepository
    };

public:
    Repository();
    explicit Repository(const QString& localPath);
    Repository(const QString& localPath, const QString& name);

    QString id() const;
    void setId(const QString& id);

    QString name() const;
    void setName(const QString& name);

    QString localPath() const;
    void setLocalPath(const QString& localPath);

    QString currentBranch() const;
    void setCurrentBranch(const QString& currentBranch);

    QString defaultBranch() const;
    void setDefaultBranch(const QString& defaultBranch);

    QString remoteName() const;
    void setRemoteName(const QString& remoteName);

    QString remoteUrl() const;
    void setRemoteUrl(const QString& remoteUrl);

    Provider provider() const;
    void setProvider(Provider provider);

    State state() const;
    void setState(State state);

    QDateTime lastOpenedAt() const;
    void setLastOpenedAt(const QDateTime& lastOpenedAt);

    bool isFavorite() const;
    void setFavorite(bool favorite);

    bool isValid() const;
    bool hasRemote() const;
    bool isMissing() const;
    bool isGitHubRepository() const;

    QString displayName() const;

    static QString normalizePath(const QString& path);
    static QString nameFromPath(const QString& path);
    static Provider providerFromRemoteUrl(const QString& remoteUrl);
    static QString providerToString(Provider provider);
    static QString stateToString(State state);

    bool operator==(const Repository& other) const;
    bool operator!=(const Repository& other) const;

private:
    QString m_id;
    QString m_name;
    QString m_localPath;

    QString m_currentBranch;
    QString m_defaultBranch;

    QString m_remoteName;
    QString m_remoteUrl;

    Provider m_provider;
    State m_state;

    QDateTime m_lastOpenedAt;
    bool m_favorite;
};

Q_DECLARE_METATYPE(Repository)

#endif // REPOSITORY_H
