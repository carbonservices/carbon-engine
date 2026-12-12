#include "FeedbackService.h"
#include "FeedbackApi.h"
#include "ReleaseApi.h"
#include "DiagnosticCollector.h"
#include "constants/CommonConstants.h"
#include "logging/Logger.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>

static Logger s_log(QStringLiteral("Diagnostics.FeedbackService"));

FeedbackService::FeedbackService(QObject *parent)
    : QObject(parent)
    , m_nam(new QNetworkAccessManager(this))
{
    m_promptState.recordApplicationLaunch();
    checkFeedbackPromptEligibility();
}

FeedbackService::~FeedbackService() = default;

QString FeedbackService::currentVersion() const
{
    return QString::fromUtf8(AppInfo::Version);
}

QString FeedbackService::releaseUrl() const
{
    return m_releaseUrl.isEmpty() ? ReleaseApi::releasesPageUrl().toString() : m_releaseUrl;
}

QString FeedbackService::extractReplyError(const QNetworkReply *reply, const QByteArray &data, const QString &jsonKey)
{
    QJsonParseError parseErr;
    const QJsonDocument errDoc = QJsonDocument::fromJson(data, &parseErr);
    if (parseErr.error == QJsonParseError::NoError && errDoc.isObject()) {
        const QString msg = errDoc.object().value(jsonKey).toString();
        if (!msg.isEmpty()) {
            return msg;
        }
    }
    return reply->errorString();
}

bool FeedbackService::isNewerVersion(const QString &currentVer, const QString &remoteVer)
{
    static const QRegularExpression stripRegex(QStringLiteral("^[^0-9]*"));
    QString cClean = currentVer;
    cClean.remove(stripRegex);
    QString rClean = remoteVer;
    rClean.remove(stripRegex);

    const QStringList cParts = cClean.split(QLatin1Char('.'));
    const QStringList rParts = rClean.split(QLatin1Char('.'));

    const qsizetype maxLen = qMax(cParts.size(), rParts.size());
    for (qsizetype i = 0; i < maxLen; ++i) {
        const int cNum = (i < cParts.size()) ? cParts[i].toInt() : 0;
        const int rNum = (i < rParts.size()) ? rParts[i].toInt() : 0;
        if (rNum > cNum) return true;
        if (rNum < cNum) return false;
    }
    return false;
}

void FeedbackService::checkForUpdates()
{
    if (m_isCheckingUpdate) return;

    m_isCheckingUpdate = true;
    m_updateStatus.setStatus(QStringLiteral("Checking for updates..."));

    QNetworkRequest request(ReleaseApi::latestReleaseApiUrl());
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("CarbonESG-Client/%1").arg(AppInfo::Version));
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setRawHeader("X-GitHub-Api-Version", "2022-11-28");

    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &FeedbackService::onReleaseCheckFinished);
}

void FeedbackService::onReleaseCheckFinished()
{
    auto *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;
    reply->deleteLater();

    m_isCheckingUpdate = false;

    const int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray responseData = reply->readAll();

    if (reply->error() != QNetworkReply::NoError || statusCode < 200 || statusCode >= 300) {
        const QString errStr = extractReplyError(reply, responseData, QStringLiteral("message"));
        s_log.warn(QStringLiteral("GitHub update check failed (HTTP %1): %2").arg(statusCode).arg(errStr));
        m_updateAvailable = false;
        m_shouldPromptUpdate = false;
        if (statusCode == 404) {
            m_updateStatus.setStatus(QStringLiteral("No published releases found (installed: v%1).").arg(currentVersion()));
        } else {
            const QString msg = QStringLiteral("Update check failed: %1").arg(errStr);
            m_updateStatus.setError(msg);
            s_log.error(msg);
        }
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(responseData);
    if (!doc.isObject()) {
        s_log.warn(QStringLiteral("Invalid JSON in GitHub release response"));
        const QString msg = QStringLiteral("Invalid response while checking for updates.");
        m_updateStatus.setError(msg);
        s_log.error(msg);
        return;
    }

    const QJsonObject releaseObj = doc.object();
    m_releaseUrl = releaseObj.value(QStringLiteral("html_url")).toString();

    QString versionStr = releaseObj.value(QStringLiteral("tag_name")).toString();
    if (versionStr.startsWith(QLatin1Char('v'), Qt::CaseInsensitive)) {
        versionStr.remove(0, 1);
    }
    m_latestVersion = versionStr.trimmed();

    m_installerDownloadUrl.clear();
    const QJsonArray assets = releaseObj.value(QStringLiteral("assets")).toArray();
#if defined(Q_OS_WIN)
    const QString targetExt = QStringLiteral(".exe");
#elif defined(Q_OS_MACOS)
    const QString targetExt = QStringLiteral(".dmg");
#else
    const QString targetExt = QStringLiteral(".deb");
#endif

    const QString workloadTag = QString::fromLatin1(AppInfo::WorkloadTag);
    for (const QJsonValue &assetVal : assets) {
        const QJsonObject assetObj = assetVal.toObject();
        const QString assetName = assetObj.value(QStringLiteral("name")).toString();
        if (!assetName.endsWith(targetExt, Qt::CaseInsensitive)) {
            continue;
        }
        const bool isWorkloadMatch = !workloadTag.isEmpty() && assetName.contains(workloadTag, Qt::CaseInsensitive);
        if (m_installerDownloadUrl.isEmpty() || isWorkloadMatch) {
            m_installerDownloadUrl = assetObj.value(QStringLiteral("browser_download_url")).toString();
            if (isWorkloadMatch) {
                break;
            }
        }
    }

    const QString currVer = currentVersion();
    m_updateAvailable = isNewerVersion(currVer, m_latestVersion);
    m_shouldPromptUpdate = m_updateAvailable && (m_updateState.dismissedVersion() != m_latestVersion);

    if (m_updateAvailable) {
        m_updateStatus.setStatus(QStringLiteral("New release v%1 is available!").arg(m_latestVersion));
    } else {
        m_updateStatus.setStatus(QStringLiteral("Carbon ESG is up to date (v%1).").arg(currVer));
    }
}

void FeedbackService::dismissCurrentUpdate()
{
    m_shouldPromptUpdate = false;
    m_updateState.dismissVersion(m_latestVersion);
}

void FeedbackService::checkFeedbackPromptEligibility()
{
    if (!m_promptState.shouldShowPrompt()) {
        m_shouldPromptFeedback = false;
        return;
    }

    m_shouldPromptFeedback = true;
    m_promptState.recordPromptShown();
}

void FeedbackService::snoozeFeedback(int days)
{
    m_shouldPromptFeedback = false;
    m_promptState.snoozeForDays(days);
}

void FeedbackService::dismissFeedbackForever()
{
    m_shouldPromptFeedback = false;
    m_promptState.dismissPermanently();
}

void FeedbackService::recordReportCompleted()
{
    m_promptState.recordReportCompleted();
    checkFeedbackPromptEligibility();
}

void FeedbackService::postSubmission(const QUrl &endpointUrl, const QJsonObject &payload)
{
    m_isSubmittingIssue = true;
    m_feedbackStatus.setStatus(QStringLiteral("Submitting..."));

    QNetworkRequest request(endpointUrl);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("CarbonESG-Client/%1").arg(AppInfo::Version));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QNetworkReply *reply = m_nam->post(request, QJsonDocument(payload).toJson());
    connect(reply, &QNetworkReply::finished, this, &FeedbackService::onSubmissionFinished);
}

void FeedbackService::onSubmissionFinished()
{
    auto *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;
    reply->deleteLater();

    m_isSubmittingIssue = false;

    const int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray responseData = reply->readAll();

    if (reply->error() != QNetworkReply::NoError || statusCode < 200 || statusCode >= 300) {
        const QString errStr = extractReplyError(reply, responseData, QStringLiteral("error"));
        const QString msg = QStringLiteral("Submission failed: %1 (HTTP %2)").arg(errStr).arg(statusCode);
        m_feedbackStatus.setError(msg);
        s_log.error(msg);
        s_log.warn(QStringLiteral("Diagnostics submission error (%1): %2").arg(statusCode).arg(errStr));
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(responseData);
    const QJsonObject resObj = doc.isObject() ? doc.object() : QJsonObject{};
    const int issueNumber = resObj.value(QStringLiteral("issue_number")).toInt();
    const QString statusText = (issueNumber > 0)
        ? QStringLiteral("Submitted (#%1). Thank you.").arg(issueNumber)
        : QStringLiteral("Submitted successfully. Thank you.");
    m_feedbackStatus.setStatus(statusText);
    s_log.info(QStringLiteral("Diagnostics submission succeeded: %1").arg(statusText));
}

void FeedbackService::submitBugReport(
    const QString &title,
    const QString &description,
    const QString &steps,
    const QString &severity,
    bool includeLogs,
    bool includeSysInfo,
    bool includeModelInfo,
    const QString &contactEmail)
{
    const QString cleanEmail = contactEmail.trimmed();

    QJsonObject payload;
    payload[QStringLiteral("title")] = title.trimmed();
    payload[QStringLiteral("description")] = description;
    payload[QStringLiteral("steps")] = steps;
    payload[QStringLiteral("severity")] = severity;
    payload[QStringLiteral("version")] = AppInfo::Version;
    if (!cleanEmail.isEmpty()) {
        payload[QStringLiteral("contact_email")] = cleanEmail;
    }
    payload[QStringLiteral("logs")] = includeLogs ? DiagnosticCollector::collectLogsMarkdown(80) : QString();
    payload[QStringLiteral("sys_info")] = includeSysInfo ? DiagnosticCollector::collectSystemInfoMarkdown() : QString();
    payload[QStringLiteral("model_info")] = includeModelInfo ? DiagnosticCollector::collectModelInfoMarkdown() : QString();
    postSubmission(FeedbackApi::bugReportUrl(), payload);
}

void FeedbackService::submitFeedback(
    int rating,
    const QString &category,
    const QString &comments,
    bool includeSysInfo,
    const QString &contactEmail)
{
    const QString cleanEmail = contactEmail.trimmed();

    m_promptState.recordFeedbackSubmitted();
    m_shouldPromptFeedback = false;

    QJsonObject payload;
    payload[QStringLiteral("rating")] = rating;
    payload[QStringLiteral("category")] = category;
    payload[QStringLiteral("comments")] = comments;
    payload[QStringLiteral("version")] = AppInfo::Version;
    if (!cleanEmail.isEmpty()) {
        payload[QStringLiteral("contact_email")] = cleanEmail;
    }
    payload[QStringLiteral("sys_info")] = includeSysInfo ? DiagnosticCollector::collectSystemInfoMarkdown() : QString();
    postSubmission(FeedbackApi::feedbackUrl(), payload);
}

QString FeedbackService::getDiagnosticPreview(bool includeLogs, bool includeSysInfo, bool includeModelInfo)
{
    return DiagnosticCollector::buildDiagnosticsPreview(
        includeSysInfo,
        includeModelInfo,
        includeLogs
    );
}
