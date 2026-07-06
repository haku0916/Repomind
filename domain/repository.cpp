#include "repository.h"

#include <QDir>
#include <QFileInfo>

Repository::Repository()
    : m_provider(Provider::Unknown),
    m_state(State::Unknown),
    m_favorite(false)
{
}

Repository::Repository(const QString& localPath)
    : Repository()
{
    setLocalPath(localPath);
    setName(nameFromPath(localPath));
}

Repository::Repository(const QString& localPath, const QString& name)
    : Repository()
{
    setLocalPath(localPath);
    setName(name);
}

QString Repository::id() const
{
    return m_id;
}

void Repository::setId(const QString& id)
{
    m_id = id.trimmed();
}

QString Repository::name() const
{
    return m_name;
}

void Repository::setName(const QString& name)
{
    m_name = name.trimmed();
}

QString Repository::localPath() const
{
    return m_localPath;
}

void Repository::setLocalPath(const QString& localPath)
{
    m_localPath = normalizePath(localPath);

    if (m_id.isEmpty()) {
        m_id = m_localPath;
    }

    if (m_name.isEmpty()) {
        m_name = nameFromPath(m_localPath);
    }
}

QString Repository::currentBranch() const
{
    return m_currentBranch;
}

void Repository::setCurrentBranch(const QString& currentBranch)
{
    m_currentBranch = currentBranch.trimmed();
}

QString Repository::defaultBranch() const
{
    return m_defaultBranch;
}

void Repository::setDefaultBranch(const QString& defaultBranch)
{
    m_defaultBranch = defaultBranch.trimmed();
}

QString Repository::remoteName() const
{
    return m_remoteName;
}

void Repository::setRemoteName(const QString& remoteName)
{
    m_remoteName = remoteName.trimmed();
}

QString Repository::remoteUrl() const
{
    return m_remoteUrl;
}

void Repository::setRemoteUrl(const QString& remoteUrl)
{
    m_remoteUrl = remoteUrl.trimmed();
    m_provider = providerFromRemoteUrl(m_remoteUrl);
}

Repository::Provider Repository::provider() const
{
    return m_provider;
}

void Repository::setProvider(Provider provider)
{
    m_provider = provider;
}

Repository::State Repository::state() const
{
    return m_state;
}

void Repository::setState(State state)
{
    m_state = state;
}

QDateTime Repository::lastOpenedAt() const
{
    return m_lastOpenedAt;
}

void Repository::setLastOpenedAt(const QDateTime& lastOpenedAt)
{
    m_lastOpenedAt = lastOpenedAt;
}

bool Repository::isFavorite() const
{
    return m_favorite;
}

void Repository::setFavorite(bool favorite)
{
    m_favorite = favorite;
}

bool Repository::isValid() const
{
    return !m_localPath.isEmpty() && m_state == State::Ready;
}

bool Repository::hasRemote() const
{
    return !m_remoteUrl.isEmpty();
}

bool Repository::isMissing() const
{
    return m_state == State::Missing;
}

bool Repository::isGitHubRepository() const
{
    return m_provider == Provider::GitHub;
}

QString Repository::displayName() const
{
    if (!m_name.isEmpty()) {
        return m_name;
    }

    return nameFromPath(m_localPath);
}

QString Repository::normalizePath(const QString& path)
{
    if (path.trimmed().isEmpty()) {
        return QString();
    }

    QDir dir(path);
    return QDir::cleanPath(dir.absolutePath());
}

QString Repository::nameFromPath(const QString& path)
{
    if (path.trimmed().isEmpty()) {
        return QString();
    }

    QFileInfo info(normalizePath(path));
    return info.fileName();
}

Repository::Provider Repository::providerFromRemoteUrl(const QString& remoteUrl)
{
    const QString url = remoteUrl.toLower();

    if (url.contains("github.com")) {
        return Provider::GitHub;
    }

    if (url.contains("gitlab.com")) {
        return Provider::GitLab;
    }

    if (url.contains("bitbucket.org")) {
        return Provider::Bitbucket;
    }

    if (!url.isEmpty()) {
        return Provider::Other;
    }

    return Provider::Unknown;
}

QString Repository::providerToString(Provider provider)
{
    switch (provider) {
    case Provider::GitHub:
        return QStringLiteral("GitHub");
    case Provider::GitLab:
        return QStringLiteral("GitLab");
    case Provider::Bitbucket:
        return QStringLiteral("Bitbucket");
    case Provider::Other:
        return QStringLiteral("Other");
    case Provider::Unknown:
    default:
        return QStringLiteral("Unknown");
    }
}

QString Repository::stateToString(State state)
{
    switch (state) {
    case State::Ready:
        return QStringLiteral("Ready");
    case State::Missing:
        return QStringLiteral("Missing");
    case State::NotGitRepository:
        return QStringLiteral("NotGitRepository");
    case State::Unknown:
    default:
        return QStringLiteral("Unknown");
    }
}

bool Repository::operator==(const Repository& other) const
{
    return m_id == other.m_id;
}

bool Repository::operator!=(const Repository& other) const
{
    return !(*this == other);
}
