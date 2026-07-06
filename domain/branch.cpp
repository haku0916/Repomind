#include "branch.h"

Branch::Branch()
    : m_type(Type::Local),
    m_current(false),
    m_aheadCount(0),
    m_behindCount(0)
{
}

Branch::Branch(const QString& name)
    : Branch()
{
    setName(name);
}

Branch::Branch(const QString& name, Type type)
    : Branch()
{
    setName(name);
    setType(type);
}

QString Branch::name() const
{
    return m_name;
}

void Branch::setName(const QString& name)
{
    m_name = shortNameFromRef(name.trimmed());

    if (m_fullName.isEmpty()) {
        m_fullName = name.trimmed();
    }

    if (m_type == Type::Remote && m_remoteName.isEmpty()) {
        m_remoteName = remoteNameFromBranchName(m_name);
    }
}

QString Branch::fullName() const
{
    return m_fullName;
}

void Branch::setFullName(const QString& fullName)
{
    m_fullName = fullName.trimmed();

    if (m_name.isEmpty()) {
        m_name = shortNameFromRef(m_fullName);
    }
}

Branch::Type Branch::type() const
{
    return m_type;
}

void Branch::setType(Type type)
{
    m_type = type;

    if (m_type == Type::Remote && m_remoteName.isEmpty()) {
        m_remoteName = remoteNameFromBranchName(m_name);
    }
}

bool Branch::isLocal() const
{
    return m_type == Type::Local;
}

bool Branch::isRemote() const
{
    return m_type == Type::Remote;
}

bool Branch::isCurrent() const
{
    return m_current;
}

void Branch::setCurrent(bool current)
{
    m_current = current;
}

QString Branch::remoteName() const
{
    return m_remoteName;
}

void Branch::setRemoteName(const QString& remoteName)
{
    m_remoteName = remoteName.trimmed();
}

QString Branch::upstreamName() const
{
    return m_upstreamName;
}

void Branch::setUpstreamName(const QString& upstreamName)
{
    m_upstreamName = upstreamName.trimmed();
}

bool Branch::hasUpstream() const
{
    return !m_upstreamName.isEmpty();
}

int Branch::aheadCount() const
{
    return m_aheadCount;
}

void Branch::setAheadCount(int aheadCount)
{
    m_aheadCount = aheadCount < 0 ? 0 : aheadCount;
}

int Branch::behindCount() const
{
    return m_behindCount;
}

void Branch::setBehindCount(int behindCount)
{
    m_behindCount = behindCount < 0 ? 0 : behindCount;
}

bool Branch::isSynced() const
{
    return m_aheadCount == 0 && m_behindCount == 0;
}

bool Branch::hasUnpushedCommits() const
{
    return m_aheadCount > 0;
}

bool Branch::hasUnpulledCommits() const
{
    return m_behindCount > 0;
}

bool Branch::hasDiverged() const
{
    return m_aheadCount > 0 && m_behindCount > 0;
}

QString Branch::headCommitHash() const
{
    return m_headCommitHash;
}

void Branch::setHeadCommitHash(const QString& headCommitHash)
{
    m_headCommitHash = headCommitHash.trimmed();
}

QString Branch::shortHeadCommitHash(int length) const
{
    return shortHashFromHash(m_headCommitHash, length);
}

QString Branch::lastCommitSummary() const
{
    return m_lastCommitSummary;
}

void Branch::setLastCommitSummary(const QString& lastCommitSummary)
{
    m_lastCommitSummary = lastCommitSummary.trimmed();
}

QDateTime Branch::lastCommitDate() const
{
    return m_lastCommitDate;
}

void Branch::setLastCommitDate(const QDateTime& lastCommitDate)
{
    m_lastCommitDate = lastCommitDate;
}

bool Branch::isValid() const
{
    return !m_name.isEmpty();
}

QString Branch::displayName() const
{
    if (!m_name.isEmpty()) {
        return m_name;
    }

    return QStringLiteral("Unnamed branch");
}

QString Branch::syncStatusText() const
{
    if (!hasUpstream()) {
        return QStringLiteral("No upstream");
    }

    if (isSynced()) {
        return QStringLiteral("Synced");
    }

    if (hasDiverged()) {
        return QStringLiteral("%1 ahead, %2 behind")
        .arg(m_aheadCount)
            .arg(m_behindCount);
    }

    if (hasUnpushedCommits()) {
        return QStringLiteral("%1 ahead").arg(m_aheadCount);
    }

    if (hasUnpulledCommits()) {
        return QStringLiteral("%1 behind").arg(m_behindCount);
    }

    return QStringLiteral("Unknown");
}

QString Branch::shortNameFromRef(const QString& refName)
{
    QString cleanRef = refName.trimmed();

    if (cleanRef.startsWith(QStringLiteral("refs/heads/"))) {
        cleanRef.remove(0, QStringLiteral("refs/heads/").length());
        return cleanRef;
    }

    if (cleanRef.startsWith(QStringLiteral("refs/remotes/"))) {
        cleanRef.remove(0, QStringLiteral("refs/remotes/").length());
        return cleanRef;
    }

    return cleanRef;
}

QString Branch::remoteNameFromBranchName(const QString& branchName)
{
    const QString cleanName = branchName.trimmed();
    const int slashIndex = cleanName.indexOf(QLatin1Char('/'));

    if (slashIndex <= 0) {
        return QString();
    }

    return cleanName.left(slashIndex);
}

QString Branch::localNameFromRemoteBranchName(const QString& branchName)
{
    const QString cleanName = branchName.trimmed();
    const int slashIndex = cleanName.indexOf(QLatin1Char('/'));

    if (slashIndex < 0 || slashIndex + 1 >= cleanName.length()) {
        return cleanName;
    }

    return cleanName.mid(slashIndex + 1);
}

QString Branch::typeToString(Type type)
{
    switch (type) {
    case Type::Remote:
        return QStringLiteral("Remote");
    case Type::Local:
    default:
        return QStringLiteral("Local");
    }
}

QString Branch::shortHashFromHash(const QString& hash, int length)
{
    const QString cleanHash = hash.trimmed();

    if (length <= 0 || cleanHash.length() <= length) {
        return cleanHash;
    }

    return cleanHash.left(length);
}

bool Branch::operator==(const Branch& other) const
{
    if (!m_fullName.isEmpty() || !other.m_fullName.isEmpty()) {
        return m_fullName == other.m_fullName;
    }

    return m_type == other.m_type && m_name == other.m_name;
}

bool Branch::operator!=(const Branch& other) const
{
    return !(*this == other);
}
