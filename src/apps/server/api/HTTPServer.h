#ifndef HTTPSERVER_H
#define HTTPSERVER_H

#include "db/Database.h"
#include "diagnostics/FeedbackService.h"
#include "inference/LlamaEngine.h"
#include "logging/Logger.h"
#include "model/ModelDownloader.h"
#include "queue/JobQueue.h"
#include "report/BRSRSchema.h"
#include "report/ReportExporter.h"
#include "report/ReportExtractionService.h"
#include "report/ReportService.h"
#include "system/SystemMonitor.h"
#include "vector/VectorIndexRegistry.h"

#include <QObject>
#include <QHttpServer>
#include <QFuture>

class HttpServer : public QObject
{
    Q_OBJECT

public:
    explicit HttpServer(Database& db, LlamaEngine& llama,
                        VectorIndexRegistry& indexRegistry,
                        SystemMonitor& monitor, const BRSRSchemaCatalog& catalog,
                        ReportExtractionService& extractionService, ReportExporter& exporter,
                        JobQueue& jobQueue,
                        ModelDownloader& modelDownloader,
                        FeedbackService& feedbackService,
                        QObject* parent = Q_NULLPTR);

    bool listen(quint16 port = 8080);

private:
    QFuture<QHttpServerResponse> handleApiRoot(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handleIngest(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handleJobStatus(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handleSystemStatus(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handleGetSettings(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handlePostSettings(const QHttpServerRequest& request);

    QFuture<QHttpServerResponse> handleExtractionStart(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handleExtractionStatus(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handleExtractionCancel(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handleExtractionSections(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handleExtractionSectionUpdate(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handleExtractionAccept(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handleJobCancel(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handleReportExport(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handleReportsList(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handleReportDelete(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handleJobDocuments(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handleGetSchemaBrsr(const QHttpServerRequest& request);

    QFuture<QHttpServerResponse> handleGetModels(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handlePostModelsDownload(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handlePostModelsCancel(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handlePostModelsCheck(const QHttpServerRequest& request);

    QFuture<QHttpServerResponse> handleGetUpdates(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handlePostUpdatesCheck(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handlePostUpdatesDismiss(const QHttpServerRequest& request);

    QFuture<QHttpServerResponse> handleGetDiagnosticsPreview(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handlePostBugReport(const QHttpServerRequest& request);

    QFuture<QHttpServerResponse> handleGetFeedbackStatus(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handlePostFeedback(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handlePostFeedbackSnooze(const QHttpServerRequest& request);
    QFuture<QHttpServerResponse> handlePostFeedbackDismiss(const QHttpServerRequest& request);

    QJsonObject buildModelsStatusJson() const;
    QJsonObject buildUpdatesStatusJson() const;
    QJsonObject buildFeedbackStatusJson() const;

    static void handleCorsAfterRequest(const QHttpServerRequest& req, QHttpServerResponse& resp);
    static void handleMissingRequest(const QHttpServerRequest& req, QHttpServerResponder& responder);
    static QHttpServerResponse handleServeLogo(const QHttpServerRequest& req);

    QHttpServer               _server;
    Database&                 _db;
    LlamaEngine&              _llama;
    VectorIndexRegistry&      _indexRegistry;
    SystemMonitor&            _monitor;
    const BRSRSchemaCatalog&  _catalog;
    ReportExtractionService&  _extractionService;
    ReportExporter&           _exporter;
    ReportService             _reportService;
    JobQueue&                 _jobQueue;
    ModelDownloader&          _modelDownloader;
    FeedbackService&          _feedbackService;
    Logger                    _log{"HttpServer"};
};

#endif // HTTPSERVER_H

