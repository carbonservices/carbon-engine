#include "TrayManager.h"
#include "constants/CommonConstants.h"
#include "system/SingleInstanceGuard.h"
#include "system/WindowsService.h"

#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QStyle>
#include <QUrl>

#ifdef _WIN32
#include <windows.h>
#endif

static QUrl daemonEndpointUrl(const char* route)
{
    return QUrl(QStringLiteral("http://127.0.0.1:%1%2").arg(ServerDefaults::DefaultPort).arg(QLatin1String(route)));
}

TrayManager::TrayManager(QObject* parent)
    : QObject(parent)
    , m_nam(new QNetworkAccessManager(this))
{
    m_trayIcon = new QSystemTrayIcon(this);

    // Attempt to load application icon from app directory or fallback to system icon
    QString iconPath = QCoreApplication::applicationDirPath() + "/" + AppInfo::IconFileName;
    QIcon icon(iconPath);
    if (icon.isNull()) {
        icon = QApplication::style()->standardIcon(QStyle::SP_ComputerIcon);
    }
    m_trayIcon->setIcon(icon);

    m_trayMenu = new QMenu();
    connect(m_trayMenu, &QMenu::aboutToShow, this, [this]() {
        if (isBackendRunning()) {
            pollModelsStatus();
        }
    });

    m_openClientAction = m_trayMenu->addAction(QString("Open %1").arg(AppInfo::ClientAppName));
    connect(m_openClientAction, &QAction::triggered, this, &TrayManager::openClient);

    m_trayMenu->addSeparator();

    m_statusAction = m_trayMenu->addAction(QString("%1 Status: Checking...").arg(AppInfo::ServerAppName));
    m_statusAction->setEnabled(false);

    m_startAction = m_trayMenu->addAction("Start Engine");
    connect(m_startAction, &QAction::triggered, this, &TrayManager::startBackend);

    m_stopAction = m_trayMenu->addAction("Stop Engine");
    connect(m_stopAction, &QAction::triggered, this, &TrayManager::stopBackend);

    m_restartAction = m_trayMenu->addAction("Restart Engine");
    connect(m_restartAction, &QAction::triggered, this, &TrayManager::restartBackend);

    m_trayMenu->addSeparator();

    m_downloadModelsAction = m_trayMenu->addAction("Download AI Models...");
    connect(m_downloadModelsAction, &QAction::triggered, this, &TrayManager::onDownloadModelsTriggered);

    m_trayMenu->addSeparator();

    m_exitAction = m_trayMenu->addAction("Exit");
    connect(m_exitAction, &QAction::triggered, this, &TrayManager::exitApplication);

    m_trayIcon->setContextMenu(m_trayMenu);
    connect(m_trayIcon, &QSystemTrayIcon::activated, this, &TrayManager::onTrayActivated);
    connect(qApp, &QCoreApplication::aboutToQuit, this, &TrayManager::onAboutToQuit);

    m_pollTimer = new QTimer(this);
    connect(m_pollTimer, &QTimer::timeout, this, &TrayManager::updateStatus);
    m_pollTimer->start(2500);

    updateStatus();
    m_trayIcon->show();

    // Auto-start backend application if not already running
    ensureBackendStarted();

    // Auto-launch client UI unless started with --minimized flag (e.g. OS auto-start)
    bool startMinimized = QCoreApplication::arguments().contains("--minimized");
    if (!startMinimized) {
        openClient();
    }
}

TrayManager::~TrayManager()
{
    delete m_trayMenu;
}

bool TrayManager::isBackendRunning() const
{
    if (WindowsService::isServiceRunning()) {
        return true;
    }
    return SingleInstanceGuard::isRunning(AppInfo::DaemonMutexName);
}

bool TrayManager::isServiceMode() const
{
    return WindowsService::isServiceInstalled();
}

void TrayManager::ensureBackendStarted()
{
    if (!isBackendRunning()) {
        startBackend();
    }
}

void TrayManager::updateStatus()
{
    bool svcRunning = WindowsService::isServiceRunning();
    bool procRunning = !svcRunning && isBackendRunning();
    bool anyRunning = svcRunning || procRunning;
    QString workloadStr = QString::fromUtf8(AppInfo::WorkloadTitle);

    if (svcRunning) {
        m_statusAction->setText(QString("%1: Running (Service • %2)").arg(AppInfo::ServerAppName, workloadStr));
        m_trayIcon->setToolTip(QString("%1 (%2)\n%3: Running (Windows Service)").arg(AppInfo::WorkspaceAppName, workloadStr, AppInfo::ServerAppName));
    } else if (procRunning) {
        m_statusAction->setText(QString("%1: Running (Process • %2)").arg(AppInfo::ServerAppName, workloadStr));
        m_trayIcon->setToolTip(QString("%1 (%2)\n%3: Running (Background Process)").arg(AppInfo::WorkspaceAppName, workloadStr, AppInfo::ServerAppName));
    } else {
        m_statusAction->setText(QString("%1: Stopped (%2)").arg(AppInfo::ServerAppName, workloadStr));
        m_trayIcon->setToolTip(QString("%1 (%2)\n%3: Stopped").arg(AppInfo::WorkspaceAppName, workloadStr, AppInfo::ServerAppName));
    }

    m_startAction->setEnabled(!anyRunning);
    m_stopAction->setEnabled(anyRunning);
    m_restartAction->setEnabled(anyRunning);

    if (anyRunning) {
        if (!m_initialModelsSynced || m_modelsDownloading) {
            pollModelsStatus();
        }
    } else {
        m_initialModelsSynced = false;
        if (m_downloadModelsAction) {
            m_downloadModelsAction->setText("Download AI Models (Engine Stopped)");
            m_downloadModelsAction->setEnabled(false);
        }
    }
}

void TrayManager::pollModelsStatus()
{
    if (!m_nam || m_activeModelsPoll) {
        return;
    }
    QNetworkReply* reply = m_nam->get(QNetworkRequest(daemonEndpointUrl(ApiRoutes::Models)));
    m_activeModelsPoll = reply;
    connect(reply, &QNetworkReply::finished, this, &TrayManager::onModelsStatusFinished);
}

void TrayManager::onModelsStatusFinished()
{
    auto* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;
    if (m_activeModelsPoll == reply) {
        m_activeModelsPoll.clear();
    }
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    if (!doc.isObject()) {
        return;
    }

    const QJsonObject obj = doc.object();
    m_initialModelsSynced = true;
    const bool wasDownloading = m_modelsDownloading;
    const bool wasReady = m_modelsReady;

    m_modelsReady = obj.value("models_ready").toBool(false);
    m_modelsDownloading = obj.value("is_downloading").toBool(false);
    m_modelsProgressPct = obj.value("progress_percent").toInt(0);
    m_modelsSpeed = obj.value("download_speed").toString();
    m_modelsTotalSizeLabel = obj.value("formatted_total_size").toString();

    const bool hasError = obj.value("has_error").toBool(false);
    const QString errorMsg = obj.value("error_message").toString();
    if (hasError && !errorMsg.isEmpty() && errorMsg != m_lastModelsError) {
        m_lastModelsError = errorMsg;
        m_trayIcon->showMessage(AppInfo::WorkspaceAppName, errorMsg, QSystemTrayIcon::Warning, 6000);
    } else if (!hasError) {
        m_lastModelsError.clear();
    }

    if (wasDownloading && !m_modelsDownloading && !wasReady && m_modelsReady) {
        m_trayIcon->showMessage(
            AppInfo::WorkspaceAppName,
            "AI models downloaded successfully! Offline extraction engine is now active.",
            QSystemTrayIcon::Information,
            5000
        );
    }

    applyModelsMenuText();
}

void TrayManager::applyModelsMenuText()
{
    if (!m_downloadModelsAction) {
        return;
    }

    if (m_modelsDownloading) {
        m_downloadModelsAction->setText(QString("Downloading Models (%1% • %2)")
                                            .arg(m_modelsProgressPct)
                                            .arg(m_modelsSpeed));
        m_downloadModelsAction->setEnabled(false);
    } else if (m_modelsReady) {
        m_downloadModelsAction->setText("AI Models: Installed");
        m_downloadModelsAction->setEnabled(true);
    } else if (!m_modelsTotalSizeLabel.isEmpty()) {
        m_downloadModelsAction->setText(QString("Download AI Models (%1)...").arg(m_modelsTotalSizeLabel));
        m_downloadModelsAction->setEnabled(true);
    } else {
        m_downloadModelsAction->setText("Download AI Models...");
        m_downloadModelsAction->setEnabled(true);
    }
}

void TrayManager::startBackend()
{
    if (isBackendRunning()) {
        m_trayIcon->showMessage(
            AppInfo::ServerAppName,
            "Engine is already running.",
            QSystemTrayIcon::Information,
            3000
        );
        updateStatus();
        return;
    }

    if (isServiceMode()) {
        QString msg;
        bool ok = WindowsService::startService(msg);
        m_trayIcon->showMessage(
            AppInfo::ServerAppName,
            msg,
            ok ? QSystemTrayIcon::Information : QSystemTrayIcon::Warning,
            4000
        );
    } else {
        QString appDir = QCoreApplication::applicationDirPath();
        QString serverPath = appDir + "/" + AppInfo::ServerExecutableName;
        if (QFile::exists(serverPath)) {
            bool ok = QProcess::startDetached(serverPath, {"--tray-managed"}, appDir);
            m_trayIcon->showMessage(
                AppInfo::ServerAppName,
                ok ? "Started background engine process." : QString("Failed to launch %1.").arg(AppInfo::ServerExecutableName),
                ok ? QSystemTrayIcon::Information : QSystemTrayIcon::Warning,
                4000
            );
        } else {
            m_trayIcon->showMessage(
                AppInfo::ServerAppName,
                QString("Executable %1 not found in application directory.").arg(AppInfo::ServerExecutableName),
                QSystemTrayIcon::Warning,
                4000
            );
        }
    }
    updateStatus();
}

void TrayManager::stopBackend()
{
    if (WindowsService::isServiceRunning()) {
        QString msg;
        bool ok = WindowsService::stopService(msg);
        m_trayIcon->showMessage(
            AppInfo::ServerAppName,
            msg,
            ok ? QSystemTrayIcon::Information : QSystemTrayIcon::Warning,
            4000
        );
    } else if (isBackendRunning()) {
#ifdef _WIN32
        QProcess softKill;
        softKill.start("taskkill", {"/IM", AppInfo::ServerExecutableName});
        softKill.waitForFinished(1000);
        if (isBackendRunning()) {
            QProcess forceKill;
            forceKill.start("taskkill", {"/F", "/IM", AppInfo::ServerExecutableName, "/T"});
            forceKill.waitForFinished(2000);
        }
#endif
        m_trayIcon->showMessage(
            AppInfo::ServerAppName,
            "Background engine process stopped.",
            QSystemTrayIcon::Information,
            3000
        );
    } else {
        m_trayIcon->showMessage(
            AppInfo::ServerAppName,
            "Engine is not currently running.",
            QSystemTrayIcon::Information,
            3000
        );
    }
    updateStatus();
}

void TrayManager::restartBackend()
{
    stopBackend();
    QTimer::singleShot(800, this, &TrayManager::startBackend);
}

void TrayManager::exitApplication()
{
    onAboutToQuit();
    qApp->quit();
}

void TrayManager::onAboutToQuit()
{
    static bool s_alreadyExiting = false;
    if (s_alreadyExiting) {
        return;
    }
    s_alreadyExiting = true;

#ifdef _WIN32
    QProcess softKillClient;
    softKillClient.start("taskkill", {"/IM", AppInfo::ClientExecutableName});
    softKillClient.waitForFinished(800);
    QProcess forceKillClient;
    forceKillClient.start("taskkill", {"/F", "/IM", AppInfo::ClientExecutableName, "/T"});
    forceKillClient.waitForFinished(800);
#endif
    if (isBackendRunning()) {
        stopBackend();
    }
}

void TrayManager::openClient()
{
    QString appDir = QCoreApplication::applicationDirPath();
    QString clientPath = appDir + "/" + AppInfo::ClientExecutableName;
    if (QFile::exists(clientPath)) {
        QProcess::startDetached(clientPath, {}, appDir);
    } else {
        m_trayIcon->showMessage(
            AppInfo::ClientAppName,
            QString("Desktop UI executable (%1) not found.").arg(AppInfo::ClientExecutableName),
            QSystemTrayIcon::Warning,
            3000
        );
    }
}

void TrayManager::onTrayActivated(QSystemTrayIcon::ActivationReason reason)
{
    if (reason == QSystemTrayIcon::DoubleClick || reason == QSystemTrayIcon::Trigger) {
        openClient();
    }
}

void TrayManager::onDownloadModelsTriggered()
{
    ensureBackendStarted();

    if (m_modelsReady) {
        m_trayIcon->showMessage(
            AppInfo::WorkspaceAppName,
            "All required AI models are already downloaded and present in local storage.",
            QSystemTrayIcon::Information,
            3000
        );
        return;
    }

    if (!m_modelsDownloading && m_nam) {
        QNetworkRequest request(daemonEndpointUrl(ApiRoutes::ModelsDownload));
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
        QNetworkReply* reply = m_nam->post(request, QByteArray("{}"));
        connect(reply, &QNetworkReply::finished, this, &TrayManager::onModelsDownloadFinished);
        m_trayIcon->showMessage(
            AppInfo::WorkspaceAppName,
            m_modelsTotalSizeLabel.isEmpty()
                ? QStringLiteral("Starting background download of AI models...")
                : QStringLiteral("Starting background download of AI models (%1)...").arg(m_modelsTotalSizeLabel),
            QSystemTrayIcon::Information,
            3000
        );
    }
    openClient();
}

void TrayManager::onModelsDownloadFinished()
{
    auto* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;
    reply->deleteLater();
    pollModelsStatus();
}
