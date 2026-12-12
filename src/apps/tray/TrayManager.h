#ifndef TRAY_MANAGER_H
#define TRAY_MANAGER_H

#include <QObject>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QTimer>
#include <QPointer>

class QNetworkAccessManager;
class QNetworkReply;

class TrayManager : public QObject {
    Q_OBJECT

public:
    explicit TrayManager(QObject* parent = nullptr);
    ~TrayManager() override;

public slots:
    void updateStatus();
    void startBackend();
    void stopBackend();
    void restartBackend();
    void openClient();
    void exitApplication();
    void onTrayActivated(QSystemTrayIcon::ActivationReason reason);
    void onDownloadModelsTriggered();

private slots:
    void onAboutToQuit();
    void onModelsStatusFinished();
    void onModelsDownloadFinished();

private:
    bool isBackendRunning() const;
    bool isServiceMode() const;
    void ensureBackendStarted();
    void pollModelsStatus();
    void applyModelsMenuText();

    QSystemTrayIcon* m_trayIcon{nullptr};
    QMenu* m_trayMenu{nullptr};
    QAction* m_openClientAction{nullptr};
    QAction* m_statusAction{nullptr};
    QAction* m_startAction{nullptr};
    QAction* m_stopAction{nullptr};
    QAction* m_restartAction{nullptr};
    QAction* m_downloadModelsAction{nullptr};
    QAction* m_exitAction{nullptr};
    QTimer* m_pollTimer{nullptr};

    QNetworkAccessManager* m_nam{nullptr};
    QPointer<QNetworkReply> m_activeModelsPoll;

    bool m_initialModelsSynced{false};
    bool m_modelsReady{false};
    bool m_modelsDownloading{false};
    int m_modelsProgressPct{0};
    QString m_modelsSpeed;
    QString m_modelsTotalSizeLabel;
    QString m_lastModelsError;
};

#endif // TRAY_MANAGER_H
