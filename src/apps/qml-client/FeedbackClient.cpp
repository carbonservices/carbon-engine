#include "FeedbackClient.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrlQuery>

FeedbackClient::FeedbackClient(QObject* parent)
    : ApiClientBase(parent)
{
    connect(&_updatePollTimer, &QTimer::timeout, this, &FeedbackClient::pollUpdates);
    connect(&_feedbackPollTimer, &QTimer::timeout, this, &FeedbackClient::pollFeedback);
}

void FeedbackClient::refreshPromptStatus()
{
    pollFeedback();
    pollUpdates();
}

void FeedbackClient::postUpdateAction(const char* route)
{
    QNetworkRequest request = createJsonRequest(endpoint(route));
    QNetworkReply* reply = network().post(request, QByteArray("{}"));
    connect(reply, &QNetworkReply::finished, this, &FeedbackClient::onUpdatesReplyFinished);
}

void FeedbackClient::postFeedbackAction(const char* route, const QJsonObject& body)
{
    QNetworkRequest request = createJsonRequest(endpoint(route));
    const QByteArray payload = body.isEmpty()
        ? QByteArray("{}")
        : QJsonDocument(body).toJson(QJsonDocument::Compact);
    QNetworkReply* reply = network().post(request, payload);
    connect(reply, &QNetworkReply::finished, this, &FeedbackClient::onFeedbackReplyFinished);
}

void FeedbackClient::checkForUpdates()
{
    postUpdateAction(ApiRoutes::UpdatesCheck);
}

void FeedbackClient::dismissCurrentUpdate()
{
    postUpdateAction(ApiRoutes::UpdatesDismiss);
}

void FeedbackClient::openReleaseInBrowser()
{
    if (!_releaseUrl.isEmpty()) {
        QDesktopServices::openUrl(QUrl(_releaseUrl));
    }
}

void FeedbackClient::downloadAndInstallUpdate()
{
    if (!_installerDownloadUrl.isEmpty()) {
        QDesktopServices::openUrl(QUrl(_installerDownloadUrl));
    } else {
        openReleaseInBrowser();
    }
}

void FeedbackClient::submitBugReport(
    const QString& title,
    const QString& description,
    const QString& steps,
    const QString& severity,
    bool includeLogs,
    bool includeSysInfo,
    bool includeModelInfo,
    const QString& contactEmail)
{
    QJsonObject body;
    body["title"] = title;
    body["description"] = description;
    body["steps"] = steps;
    body["severity"] = severity;
    body["include_logs"] = includeLogs;
    body["include_sys_info"] = includeSysInfo;
    body["include_model_info"] = includeModelInfo;
    body["contact_email"] = contactEmail;
    postFeedbackAction(ApiRoutes::DiagnosticsBugReport, body);
}

void FeedbackClient::submitFeedback(
    int rating,
    const QString& category,
    const QString& comments,
    bool includeSysInfo,
    const QString& contactEmail)
{
    QJsonObject body;
    body["rating"] = rating;
    body["category"] = category;
    body["comments"] = comments;
    body["include_sys_info"] = includeSysInfo;
    body["contact_email"] = contactEmail;
    postFeedbackAction(ApiRoutes::FeedbackSubmit, body);
}

void FeedbackClient::snoozeFeedback(int days)
{
    QJsonObject body;
    body["days"] = days;
    postFeedbackAction(ApiRoutes::FeedbackSnooze, body);
}

void FeedbackClient::dismissFeedbackForever()
{
    postFeedbackAction(ApiRoutes::FeedbackDismiss);
}

void FeedbackClient::requestDiagnosticPreview(bool includeLogs, bool includeSysInfo, bool includeModelInfo, bool copyToClipboard)
{
    _copyAfterPreview = copyToClipboard;
    QUrl url = endpoint(ApiRoutes::DiagnosticsPreview);
    QUrlQuery query;
    query.addQueryItem("include_logs", includeLogs ? "1" : "0");
    query.addQueryItem("include_sys_info", includeSysInfo ? "1" : "0");
    query.addQueryItem("include_model_info", includeModelInfo ? "1" : "0");
    url.setQuery(query);

    QNetworkReply* reply = network().get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, &FeedbackClient::onPreviewReplyFinished);
}

void FeedbackClient::fetchDiagnosticPreview(bool includeLogs, bool includeSysInfo, bool includeModelInfo)
{
    requestDiagnosticPreview(includeLogs, includeSysInfo, includeModelInfo, false);
}

void FeedbackClient::copyDiagnosticsToClipboard(bool includeLogs, bool includeSysInfo, bool includeModelInfo)
{
    requestDiagnosticPreview(includeLogs, includeSysInfo, includeModelInfo, true);
}

void FeedbackClient::clearUpdateStatus()
{
    if (_updateStatusMessage.isEmpty() && _updateErrorMessage.isEmpty() && !_hasUpdateError) {
        return;
    }
    _updateStatusMessage.clear();
    _updateErrorMessage.clear();
    _hasUpdateError = false;
    emit updateStatusChanged();
}

void FeedbackClient::clearFeedbackStatus()
{
    if (_feedbackStatusMessage.isEmpty() && _feedbackErrorMessage.isEmpty() && !_hasFeedbackError) {
        return;
    }
    _feedbackStatusMessage.clear();
    _feedbackErrorMessage.clear();
    _hasFeedbackError = false;
    emit feedbackStatusChanged();
}

void FeedbackClient::pollUpdates()
{
    if (_updatePollReply) {
        return;
    }
    QNetworkReply* reply = network().get(QNetworkRequest(endpoint(ApiRoutes::Updates)));
    _updatePollReply = reply;
    connect(reply, &QNetworkReply::finished, this, &FeedbackClient::onUpdatesReplyFinished);
}

void FeedbackClient::pollFeedback()
{
    if (_feedbackPollReply) {
        return;
    }
    QNetworkReply* reply = network().get(QNetworkRequest(endpoint(ApiRoutes::FeedbackStatus)));
    _feedbackPollReply = reply;
    connect(reply, &QNetworkReply::finished, this, &FeedbackClient::onFeedbackReplyFinished);
}

void FeedbackClient::onUpdatesReplyFinished()
{
    auto* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;
    if (_updatePollReply == reply) {
        _updatePollReply.clear();
    }
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        return;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    if (doc.isObject()) {
        applyUpdatesJson(doc.object());
    }
}

void FeedbackClient::onFeedbackReplyFinished()
{
    auto* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;
    if (_feedbackPollReply == reply) {
        _feedbackPollReply.clear();
    }
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        _feedbackErrorMessage = QStringLiteral("Backend service unavailable: %1").arg(reply->errorString());
        _hasFeedbackError = true;
        emit feedbackStatusChanged();
        return;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    if (doc.isObject()) {
        applyFeedbackJson(doc.object());
    }
}

void FeedbackClient::onPreviewReplyFinished()
{
    auto* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        _copyAfterPreview = false;
        _feedbackErrorMessage = QStringLiteral("Unable to fetch diagnostics preview: %1").arg(reply->errorString());
        _hasFeedbackError = true;
        emit feedbackStatusChanged();
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    if (!doc.isObject()) {
        _copyAfterPreview = false;
        return;
    }

    const QString markdown = doc.object().value("markdown").toString();
    if (_diagnosticPreview != markdown) {
        _diagnosticPreview = markdown;
        emit diagnosticPreviewChanged();
    }

    if (_copyAfterPreview) {
        _copyAfterPreview = false;
        if (QClipboard* clipboard = QGuiApplication::clipboard()) {
            clipboard->setText(markdown);
            _feedbackStatusMessage = QStringLiteral("Copied diagnostics to clipboard.");
            _feedbackErrorMessage.clear();
            _hasFeedbackError = false;
            emit feedbackStatusChanged();
        }
    }
}

void FeedbackClient::applyUpdatesJson(const QJsonObject& obj)
{
    const bool prevChecking = _isCheckingUpdate;
    const bool prevPrompt = _shouldPromptUpdate;

    _currentVersion = obj.value("current_version").toString(_currentVersion);
    _latestVersion = obj.value("latest_version").toString();
    _releaseUrl = obj.value("release_url").toString();
    _installerDownloadUrl = obj.value("installer_download_url").toString();
    _updateAvailable = obj.value("update_available").toBool(false);
    _shouldPromptUpdate = obj.value("should_prompt_update").toBool(false);
    _isCheckingUpdate = obj.value("is_checking").toBool(false);

    if (_isCheckingUpdate && !_updatePollTimer.isActive()) {
        _updatePollTimer.start(ActivePollMs);
    } else if (!_isCheckingUpdate && _updatePollTimer.isActive()) {
        _updatePollTimer.stop();
    }

    const QString statusMsg = obj.value("status_message").toString();
    const QString errMsg = obj.value("error_message").toString();
    const bool hasErr = obj.value("has_error").toBool(false);

    if (prevChecking != _isCheckingUpdate) emit checkingUpdateChanged();
    emit releaseInfoChanged();
    if (prevPrompt != _shouldPromptUpdate) emit promptStateChanged();

    if (_updateStatusMessage != statusMsg || _updateErrorMessage != errMsg || _hasUpdateError != hasErr) {
        _updateStatusMessage = statusMsg;
        _updateErrorMessage = errMsg;
        _hasUpdateError = hasErr;
        emit updateStatusChanged();
    }
}

void FeedbackClient::applyFeedbackJson(const QJsonObject& obj)
{
    const bool prevSubmitting = _isSubmittingIssue;
    const bool prevPrompt = _shouldPromptFeedback;

    _shouldPromptFeedback = obj.value("should_prompt_feedback").toBool(false);
    _isSubmittingIssue = obj.value("is_submitting").toBool(false);

    if (_isSubmittingIssue && !_feedbackPollTimer.isActive()) {
        _feedbackPollTimer.start(ActivePollMs);
    } else if (!_isSubmittingIssue && _feedbackPollTimer.isActive()) {
        _feedbackPollTimer.stop();
    }

    const QString statusMsg = obj.value("status_message").toString();
    const QString errMsg = obj.value("error_message").toString();
    const bool hasErr = obj.value("has_error").toBool(false);

    if (prevSubmitting != _isSubmittingIssue) emit submittingIssueChanged();
    if (prevPrompt != _shouldPromptFeedback) emit promptStateChanged();

    if (_feedbackStatusMessage != statusMsg || _feedbackErrorMessage != errMsg || _hasFeedbackError != hasErr) {
        _feedbackStatusMessage = statusMsg;
        _feedbackErrorMessage = errMsg;
        _hasFeedbackError = hasErr;
        emit feedbackStatusChanged();
    }
}
