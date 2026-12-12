#ifndef FEEDBACK_SERVICE_H
#define FEEDBACK_SERVICE_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QString>

#include "PromptState.h"
#include "UpdateState.h"

class QJsonObject;
class QNetworkReply;
class QUrl;

struct OperationStatus {
    QString statusMessage;
    QString errorMessage;
    bool hasError = false;

    void clear()
    {
        statusMessage.clear();
        errorMessage.clear();
        hasError = false;
    }

    void setStatus(const QString &msg)
    {
        statusMessage = msg;
        errorMessage.clear();
        hasError = false;
    }

    void setError(const QString &err)
    {
        errorMessage = err;
        hasError = true;
    }
};

class FeedbackService : public QObject
{
    Q_OBJECT

public:
    explicit FeedbackService(QObject *parent = nullptr);
    ~FeedbackService() override;

    QString currentVersion() const;
    QString latestVersion() const { return m_latestVersion; }
    QString releaseUrl() const;
    QString installerDownloadUrl() const { return m_installerDownloadUrl; }
    bool isCheckingUpdate() const { return m_isCheckingUpdate; }
    bool updateAvailable() const { return m_updateAvailable; }
    bool shouldPromptUpdate() const { return m_shouldPromptUpdate; }
    const OperationStatus &updateStatus() const { return m_updateStatus; }

    bool shouldPromptFeedback() const { return m_shouldPromptFeedback; }
    bool isSubmittingIssue() const { return m_isSubmittingIssue; }
    const OperationStatus &feedbackStatus() const { return m_feedbackStatus; }

    void checkForUpdates();
    void dismissCurrentUpdate();
    void clearUpdateStatus() { m_updateStatus.clear(); }

    void submitBugReport(
        const QString &title,
        const QString &description,
        const QString &steps,
        const QString &severity,
        bool includeLogs = true,
        bool includeSysInfo = true,
        bool includeModelInfo = true,
        const QString &contactEmail = QString()
    );

    void submitFeedback(
        int rating,
        const QString &category,
        const QString &comments,
        bool includeSysInfo = true,
        const QString &contactEmail = QString()
    );

    void snoozeFeedback(int days = 7);
    void dismissFeedbackForever();
    void recordReportCompleted();
    void checkFeedbackPromptEligibility();
    void clearFeedbackStatus() { m_feedbackStatus.clear(); }

    QString getDiagnosticPreview(bool includeLogs = true, bool includeSysInfo = true, bool includeModelInfo = true);

    static bool isNewerVersion(const QString &currentVer, const QString &remoteVer);

private slots:
    void onReleaseCheckFinished();
    void onSubmissionFinished();

private:
    void postSubmission(const QUrl &endpointUrl, const QJsonObject &payload);
    static QString extractReplyError(const QNetworkReply *reply, const QByteArray &data, const QString &jsonKey);

    QNetworkAccessManager *m_nam = nullptr;
    PromptState m_promptState;
    UpdateState m_updateState;

    // Releases State
    bool m_isCheckingUpdate = false;
    bool m_updateAvailable = false;
    bool m_shouldPromptUpdate = false;
    QString m_latestVersion;
    QString m_releaseUrl;
    QString m_installerDownloadUrl;
    OperationStatus m_updateStatus;

    // Feedback & Issue Posting State
    bool m_shouldPromptFeedback = false;
    bool m_isSubmittingIssue = false;
    OperationStatus m_feedbackStatus;
};

#endif // FEEDBACK_SERVICE_H
