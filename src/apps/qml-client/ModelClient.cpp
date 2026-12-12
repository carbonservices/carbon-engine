#include "ModelClient.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>

ModelClient::ModelClient(QObject* parent)
    : ApiClientBase(parent)
{
    connect(&_pollTimer, &QTimer::timeout, this, &ModelClient::pollStatus);
}

void ModelClient::refreshStatus()
{
    pollStatus();
}

void ModelClient::startDownload()
{
    postAction(ApiRoutes::ModelsDownload);
}

void ModelClient::cancelDownload()
{
    postAction(ApiRoutes::ModelsCancel);
}

void ModelClient::checkModels()
{
    _pendingCheckNotify = true;
    postAction(ApiRoutes::ModelsCheck, true);
}

void ModelClient::pollStatus()
{
    if (_activeReply) {
        return;
    }
    QNetworkReply* reply = network().get(QNetworkRequest(endpoint(ApiRoutes::Models)));
    _activeReply = reply;
    connect(reply, &QNetworkReply::finished, this, &ModelClient::onStatusReplyFinished);
}

void ModelClient::postAction(const char* route, bool isCheckAction)
{
    QNetworkRequest request = createJsonRequest(endpoint(route));
    QNetworkReply* reply = network().post(request, QByteArray("{}"));
    reply->setProperty("isCheckAction", isCheckAction);
    connect(reply, &QNetworkReply::finished, this, &ModelClient::onStatusReplyFinished);
}

void ModelClient::onStatusReplyFinished()
{
    auto* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;
    if (_activeReply == reply) {
        _activeReply.clear();
    }
    const bool isCheckReply = reply->property("isCheckAction").toBool();
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        if (isCheckReply) {
            _pendingCheckNotify = false;
        }
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    if (doc.isObject()) {
        applyStateJson(doc.object());
        if (isCheckReply && _pendingCheckNotify) {
            _pendingCheckNotify = false;
            emit modelsChecked(_modelsReady);
        }
    } else if (isCheckReply) {
        _pendingCheckNotify = false;
    }
}

void ModelClient::applyStateJson(const QJsonObject& obj)
{
    const bool prevDownloading = _isDownloading;
    const bool prevReady = _modelsReady;
    const bool prevHasError = _hasError;
    const QString prevErr = _errorMessage;
    const QString prevStatus = _statusText;
    const QString prevDir = _targetDirectory;
    const QString prevModel = _currentModelName;
    const qreal prevProgress = _progress;
    const int prevPct = _progressPercent;
    const QString prevSpeed = _downloadSpeed;

    _modelsReady = obj.value("models_ready").toBool(false);
    _isDownloading = obj.value("is_downloading").toBool(false);
    _hasError = obj.value("has_error").toBool(false);
    _errorMessage = obj.value("error_message").toString();
    _statusText = obj.value("status_text").toString();
    _currentModelName = obj.value("current_model_name").toString();
    _progress = obj.value("progress").toDouble(0.0);
    _progressPercent = obj.value("progress_percent").toInt(0);
    _downloadSpeed = obj.value("download_speed").toString();
    _targetDirectory = obj.value("target_directory").toString();

    if (_isDownloading && !_pollTimer.isActive()) {
        _pollTimer.start(PollIntervalMs);
    } else if (!_isDownloading && _pollTimer.isActive()) {
        _pollTimer.stop();
    }

    if (prevDownloading != _isDownloading) emit downloadingChanged();
    if (prevReady != _modelsReady) emit modelsReadyChanged();
    if (prevHasError != _hasError || prevErr != _errorMessage) emit errorChanged();
    if (prevStatus != _statusText || prevDir != _targetDirectory) emit statusChanged();
    if (prevModel != _currentModelName) emit currentModelChanged();
    if (prevProgress != _progress || prevPct != _progressPercent || prevSpeed != _downloadSpeed) {
        emit progressChanged();
    }

    if (prevDownloading && !_isDownloading && !prevReady && _modelsReady) {
        emit downloadCompleted();
    }
}
