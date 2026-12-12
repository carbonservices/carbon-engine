#ifndef RELEASE_API_H
#define RELEASE_API_H

#include <QString>
#include <QUrl>

class ReleaseApi {
public:
    static QUrl latestReleaseApiUrl()
    {
        return QUrl(QStringLiteral("%1/repos/%2/%3/releases/latest")
            .arg(QLatin1String(GitHubReleasesApiOrigin),
                 QLatin1String(RepositoryOwner),
                 QLatin1String(RepositoryName)));
    }

    static QUrl releasesPageUrl()
    {
        return QUrl(QStringLiteral("%1/%2/%3/releases")
            .arg(QLatin1String(GitHubWebOrigin),
                 QLatin1String(RepositoryOwner),
                 QLatin1String(RepositoryName)));
    }

private:
    static constexpr const char* GitHubReleasesApiOrigin = "https://api.github.com";
    static constexpr const char* GitHubWebOrigin = "https://github.com";
    static constexpr const char* RepositoryOwner = "carbonservices";
    static constexpr const char* RepositoryName = "carbon-engine";
};

#endif // RELEASE_API_H
