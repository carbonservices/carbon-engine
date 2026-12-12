#ifndef FEEDBACK_CLIENT_H
#define FEEDBACK_CLIENT_H

#include "ApiClientBase.h"

#include <QJsonObject>
#include <QPointer>
#include <QTimer>

class QNetworkReply;

class FeedbackClient : public ApiClientBase
{
    Q_OBJECT

    // Versions & Releases
    Q_PROPERTY(QString currentVersion READ currentVersion NOTIFY releaseInfoChanged)
    Q_PROPERTY(QString latestVersion READ latestVersion NOTIFY releaseInfoChanged)
    Q_PROPERTY(QString releaseUrl READ releaseUrl NOTIFY releaseInfoChanged)
    Q_PROPERTY(QString installerDownloadUrl READ installerDownloadUrl NOTIFY releaseInfoChanged)
    Q_PROPERTY(bool isCheckingUpdate READ isCheckingUpdate NOTIFY checkingUpdateChanged)
    Q_PROPERTY(bool updateAvailable READ updateAvailable NOTIFY releaseInfoChanged)
    Q_PROPERTY(bool shouldPromptUpdate READ shouldPromptUpdate NOTIFY promptStateChanged)
    Q_PROPERTY(QString updateStatusMessage READ updateStatusMessage NOTIFY updateStatusChanged)
    Q_PROPERTY(QString updateErrorMessage READ updateErrorMessage NOTIFY updateStatusChanged)
    Q_PROPERTY(bool hasUpdateError READ hasUpdateError NOTIFY updateStatusChanged)

    // Feedback & Diagnostics State
    Q_PROPERTY(bool shouldPromptFeedback READ shouldPromptFeedback NOTIFY promptStateChanged)
    Q_PROPERTY(bool isSubmittingIssue READ isSubmittingIssue NOTIFY submittingIssueChanged)
    Q_PROPERTY(QString feedbackStatusMessage READ feedbackStatusMessage NOTIFY feedbackStatusChanged)
    Q_PROPERTY(QString feedbackErrorMessage READ feedbackErrorMessage NOTIFY feedbackStatusChanged)
    Q_PROPERTY(bool hasFeedbackError READ hasFeedbackError NOTIFY feedbackStatusChanged)
    Q_PROPERTY(QString diagnosticPreview READ diagnosticPreview NOTIFY diagnosticPreviewChanged)

public:
    explicit FeedbackClient(QObject* parent = nullptr);

    QString currentVersion() const { return _currentVersion; }
    QString latestVersion() const { return _latestVersion; }
    QString releaseUrl() const { return _releaseUrl; }
    QString installerDownloadUrl() const { return _installerDownloadUrl; }
    bool isCheckingUpdate() const { return _isCheckingUpdate; }
    bool updateAvailable() const { return _updateAvailable; }
    bool shouldPromptUpdate() const { return _shouldPromptUpdate; }
    QString updateStatusMessage() const { return _updateStatusMessage; }
    QString updateErrorMessage() const { return _updateErrorMessage; }
    bool hasUpdateError() const { return _hasUpdateError; }

    bool shouldPromptFeedback() const { return _shouldPromptFeedback; }
    bool isSubmittingIssue() const { return _isSubmittingIssue; }
    QString feedbackStatusMessage() const { return _feedbackStatusMessage; }
    QString feedbackErrorMessage() const { return _feedbackErrorMessage; }
    bool hasFeedbackError() const { return _hasFeedbackError; }
    QString diagnosticPreview() const { return _diagnosticPreview; }

    Q_INVOKABLE void refreshPromptStatus();
    Q_INVOKABLE void checkForUpdates();
    Q_INVOKABLE void dismissCurrentUpdate();
    Q_INVOKABLE void openReleaseInBrowser();
    Q_INVOKABLE void downloadAndInstallUpdate();

    Q_INVOKABLE void submitBugReport(
        const QString& title,
        const QString& description,
        const QString& steps,
        const QString& severity,
        bool includeLogs = true,
        bool includeSysInfo = true,
        bool includeModelInfo = true,
        const QString& contactEmail = QString()
    );

    Q_INVOKABLE void submitFeedback(
        int rating,
        const QString& category,
        const QString& comments,
        bool includeSysInfo = true,
        const QString& contactEmail = QString()
    );

    Q_INVOKABLE void snoozeFeedback(int days = 7);
    Q_INVOKABLE void dismissFeedbackForever();

    Q_INVOKABLE void fetchDiagnosticPreview(bool includeLogs = true, bool includeSysInfo = true, bool includeModelInfo = true);
    Q_INVOKABLE void copyDiagnosticsToClipboard(bool includeLogs = true, bool includeSysInfo = true, bool includeModelInfo = true);
    Q_INVOKABLE void clearUpdateStatus();
    Q_INVOKABLE void clearFeedbackStatus();

signals:
    void checkingUpdateChanged();
    void releaseInfoChanged();
    void submittingIssueChanged();
    void updateStatusChanged();
    void feedbackStatusChanged();
    void promptStateChanged();
    void diagnosticPreviewChanged();

private slots:
    void pollUpdates();
    void pollFeedback();
    void onUpdatesReplyFinished();
    void onFeedbackReplyFinished();
    void onPreviewReplyFinished();

private:
    void postUpdateAction(const char* route);
    void postFeedbackAction(const char* route, const QJsonObject& body = QJsonObject());
    void requestDiagnosticPreview(bool includeLogs, bool includeSysInfo, bool includeModelInfo, bool copyToClipboard);
    void applyUpdatesJson(const QJsonObject& obj);
    void applyFeedbackJson(const QJsonObject& obj);

    static constexpr int ActivePollMs = 400;

    QTimer _updatePollTimer;
    QTimer _feedbackPollTimer;
    QPointer<QNetworkReply> _updatePollReply;
    QPointer<QNetworkReply> _feedbackPollReply;
    bool _copyAfterPreview = false;

    QString _currentVersion{QString::fromUtf8(AppInfo::Version)};
    QString _latestVersion;
    QString _releaseUrl;
    QString _installerDownloadUrl;
    bool _isCheckingUpdate = false;
    bool _updateAvailable = false;
    bool _shouldPromptUpdate = false;
    QString _updateStatusMessage;
    QString _updateErrorMessage;
    bool _hasUpdateError = false;

    bool _shouldPromptFeedback = false;
    bool _isSubmittingIssue = false;
    QString _feedbackStatusMessage;
    QString _feedbackErrorMessage;
    bool _hasFeedbackError = false;
    QString _diagnosticPreview;
};

#endif // FEEDBACK_CLIENT_H
