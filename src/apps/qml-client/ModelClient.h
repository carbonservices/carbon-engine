#ifndef MODEL_CLIENT_H
#define MODEL_CLIENT_H

#include "ApiClientBase.h"

#include <QPointer>
#include <QTimer>

class QNetworkReply;

class ModelClient : public ApiClientBase
{
    Q_OBJECT

    Q_PROPERTY(bool isDownloading READ isDownloading NOTIFY downloadingChanged)
    Q_PROPERTY(bool modelsReady READ modelsReady NOTIFY modelsReadyChanged)
    Q_PROPERTY(bool hasError READ hasError NOTIFY errorChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusChanged)
    Q_PROPERTY(QString currentModelName READ currentModelName NOTIFY currentModelChanged)
    Q_PROPERTY(qreal progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(int progressPercent READ progressPercent NOTIFY progressChanged)
    Q_PROPERTY(QString downloadSpeed READ downloadSpeed NOTIFY progressChanged)
    Q_PROPERTY(QString targetDirectory READ targetDirectory NOTIFY statusChanged)

public:
    explicit ModelClient(QObject* parent = nullptr);

    bool isDownloading() const { return _isDownloading; }
    bool modelsReady() const { return _modelsReady; }
    bool hasError() const { return _hasError; }
    QString errorMessage() const { return _errorMessage; }
    QString statusText() const { return _statusText; }
    QString currentModelName() const { return _currentModelName; }
    qreal progress() const { return _progress; }
    int progressPercent() const { return _progressPercent; }
    QString downloadSpeed() const { return _downloadSpeed; }
    QString targetDirectory() const { return _targetDirectory; }

    Q_INVOKABLE void refreshStatus();
    Q_INVOKABLE void startDownload();
    Q_INVOKABLE void cancelDownload();
    Q_INVOKABLE void checkModels();

signals:
    void downloadingChanged();
    void modelsReadyChanged();
    void modelsChecked(bool ready);
    void errorChanged();
    void statusChanged();
    void currentModelChanged();
    void progressChanged();
    void downloadCompleted();

private slots:
    void pollStatus();
    void onStatusReplyFinished();

private:
    void postAction(const char* route, bool isCheckAction = false);
    void applyStateJson(const QJsonObject& obj);

    static constexpr int PollIntervalMs = 1000;

    QTimer _pollTimer;
    QPointer<QNetworkReply> _activeReply;

    bool _pendingCheckNotify = false;
    bool _isDownloading = false;
    bool _modelsReady = true; // Avoid flashing download card before initial daemon sync
    bool _hasError = false;
    QString _errorMessage;
    QString _statusText;
    QString _currentModelName;
    qreal _progress = 0.0;
    int _progressPercent = 0;
    QString _downloadSpeed;
    QString _targetDirectory;
};

#endif // MODEL_CLIENT_H
