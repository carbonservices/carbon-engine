#include "HTTPServer.h"
#include "Hateoas.h"
#include "ServerConfig.h"
#include "constants/CommonConstants.h"

// Qt
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QThreadPool>
#include <QTcpServer>
#include <QHostAddress>
#include <QUrlQuery>
#include <QFileInfo>
#include <QHttpHeaders>
#include <QFile>
#include <QCoreApplication>
#include <QTextStream>
#include <QUrl>
#include <QtConcurrent/QtConcurrent>

static QHttpServerResponse jsonError(QHttpServerResponder::StatusCode code, const QString &message)
{
    QJsonObject obj;
    obj["error"] = message;
    obj["status_code"] = static_cast<int>(code);
    return QHttpServerResponse(obj, code);
}

void HttpServer::handleCorsAfterRequest(const QHttpServerRequest &, QHttpServerResponse &resp)
{
    QHttpHeaders headers = resp.headers();
    headers.replaceOrAppend("Access-Control-Allow-Origin", "*");
    headers.replaceOrAppend("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
    headers.replaceOrAppend("Access-Control-Allow-Headers", "Content-Type, Authorization");
    resp.setHeaders(std::move(headers));
}

void HttpServer::handleMissingRequest(const QHttpServerRequest &req, QHttpServerResponder &responder)
{
    if (req.method() == QHttpServerRequest::Method::Options) {
        QHttpServerResponse resp(QHttpServerResponder::StatusCode::NoContent);
        QHttpHeaders headers;
        headers.append("Access-Control-Allow-Origin", "*");
        headers.append("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
        headers.append("Access-Control-Allow-Headers", "Content-Type, Authorization");
        headers.append("Access-Control-Max-Age", "86400");
        resp.setHeaders(std::move(headers));
        responder.sendResponse(std::move(resp));
        return;
    }
    QJsonObject err;
    err["error"] = "Not Found";
    err["status_code"] = 404;
    QHttpServerResponse resp(err, QHttpServerResponder::StatusCode::NotFound);
    QHttpHeaders headers = resp.headers();
    headers.append("Access-Control-Allow-Origin", "*");
    resp.setHeaders(std::move(headers));
    responder.sendResponse(std::move(resp));
}

QHttpServerResponse HttpServer::handleServeLogo(const QHttpServerRequest &)
{
    QString logoPath = QCoreApplication::applicationDirPath() + "/" + AppInfo::LogoFileName;
    QFile file(logoPath);
    if (!file.exists()) {
        file.setFileName(AppInfo::LogoFileName);
    }
    if (file.open(QIODevice::ReadOnly)) {
        QByteArray data = file.readAll();
        QHttpServerResponse resp("image/png", data);
        QHttpHeaders headers = resp.headers();
        headers.append("Access-Control-Allow-Origin", "*");
        headers.append("Cache-Control", "public, max-age=86400");
        resp.setHeaders(std::move(headers));
        return resp;
    }
    return jsonError(QHttpServerResponder::StatusCode::NotFound, "logo.png not found on disk");
}

HttpServer::HttpServer(Database &db, LlamaEngine &llama,
                       VectorIndexRegistry &indexRegistry,
                       SystemMonitor &monitor, const BRSRSchemaCatalog &catalog,
                       ReportExtractionService &extractionService, ReportExporter &exporter,
                       JobQueue &jobQueue,
                       ModelDownloader &modelDownloader,
                       FeedbackService &feedbackService,
                       QObject *parent)
    : QObject(parent), _db(db), _llama(llama), _indexRegistry(indexRegistry), _monitor(monitor),
      _catalog(catalog), _extractionService(extractionService), _exporter(exporter),
      _reportService(db, catalog), _jobQueue(jobQueue),
      _modelDownloader(modelDownloader), _feedbackService(feedbackService)
{
    // Global CORS middleware: inject Access-Control headers into all responses
    _server.addAfterRequestHandler(this, &HttpServer::handleCorsAfterRequest);

    // Global OPTIONS preflight and 404 JSON fallback handler
    _server.setMissingHandler(this, &HttpServer::handleMissingRequest);

    _server.route(ApiRoutes::Root, QHttpServerRequest::Method::Get, this, &HttpServer::handleApiRoot);
    _server.route("/", QHttpServerRequest::Method::Get, this, &HttpServer::handleApiRoot);
    _server.route(ApiRoutes::Ingest, QHttpServerRequest::Method::Post, this, &HttpServer::handleIngest);
    _server.route(ApiRoutes::Jobs, QHttpServerRequest::Method::Get, this, &HttpServer::handleJobStatus);
    _server.route(ApiRoutes::System, QHttpServerRequest::Method::Get, this, &HttpServer::handleSystemStatus);
    _server.route(ApiRoutes::Settings, QHttpServerRequest::Method::Get, this, &HttpServer::handleGetSettings);
    _server.route(ApiRoutes::Settings, QHttpServerRequest::Method::Post, this, &HttpServer::handlePostSettings);
    _server.route(ApiRoutes::ExtractionStart, QHttpServerRequest::Method::Post, this, &HttpServer::handleExtractionStart);
    _server.route(ApiRoutes::ExtractionStatus, QHttpServerRequest::Method::Get, this, &HttpServer::handleExtractionStatus);
    _server.route(ApiRoutes::ExtractionCancel, QHttpServerRequest::Method::Post, this, &HttpServer::handleExtractionCancel);
    _server.route(ApiRoutes::JobCancel, QHttpServerRequest::Method::Post, this, &HttpServer::handleJobCancel);
    _server.route(ApiRoutes::ExtractionSections, QHttpServerRequest::Method::Get, this, &HttpServer::handleExtractionSections);
    _server.route(ApiRoutes::ExtractionSections, QHttpServerRequest::Method::Put, this, &HttpServer::handleExtractionSectionUpdate);
    _server.route(ApiRoutes::ExtractionAccept, QHttpServerRequest::Method::Post, this, &HttpServer::handleExtractionAccept);
    _server.route(ApiRoutes::ReportExport, QHttpServerRequest::Method::Post, this, &HttpServer::handleReportExport);
    _server.route(ApiRoutes::Reports, QHttpServerRequest::Method::Get, this, &HttpServer::handleReportsList);
    _server.route(ApiRoutes::Reports, QHttpServerRequest::Method::Delete, this, &HttpServer::handleReportDelete);
    _server.route(ApiRoutes::Documents, QHttpServerRequest::Method::Get, this, &HttpServer::handleJobDocuments);
    _server.route(ApiRoutes::SchemaBrsr, QHttpServerRequest::Method::Get, this, &HttpServer::handleGetSchemaBrsr);

    _server.route(ApiRoutes::Models, QHttpServerRequest::Method::Get, this, &HttpServer::handleGetModels);
    _server.route(ApiRoutes::ModelsDownload, QHttpServerRequest::Method::Post, this, &HttpServer::handlePostModelsDownload);
    _server.route(ApiRoutes::ModelsCancel, QHttpServerRequest::Method::Post, this, &HttpServer::handlePostModelsCancel);
    _server.route(ApiRoutes::ModelsCheck, QHttpServerRequest::Method::Post, this, &HttpServer::handlePostModelsCheck);

    _server.route(ApiRoutes::Updates, QHttpServerRequest::Method::Get, this, &HttpServer::handleGetUpdates);
    _server.route(ApiRoutes::UpdatesCheck, QHttpServerRequest::Method::Post, this, &HttpServer::handlePostUpdatesCheck);
    _server.route(ApiRoutes::UpdatesDismiss, QHttpServerRequest::Method::Post, this, &HttpServer::handlePostUpdatesDismiss);

    _server.route(ApiRoutes::DiagnosticsPreview, QHttpServerRequest::Method::Get, this, &HttpServer::handleGetDiagnosticsPreview);
    _server.route(ApiRoutes::DiagnosticsBugReport, QHttpServerRequest::Method::Post, this, &HttpServer::handlePostBugReport);

    _server.route(ApiRoutes::FeedbackStatus, QHttpServerRequest::Method::Get, this, &HttpServer::handleGetFeedbackStatus);
    _server.route(ApiRoutes::FeedbackSubmit, QHttpServerRequest::Method::Post, this, &HttpServer::handlePostFeedback);
    _server.route(ApiRoutes::FeedbackSnooze, QHttpServerRequest::Method::Post, this, &HttpServer::handlePostFeedbackSnooze);
    _server.route(ApiRoutes::FeedbackDismiss, QHttpServerRequest::Method::Post, this, &HttpServer::handlePostFeedbackDismiss);

    _server.route("/logo.png", QHttpServerRequest::Method::Get, &HttpServer::handleServeLogo);
    _server.route("/api/logo", QHttpServerRequest::Method::Get, &HttpServer::handleServeLogo);
}

bool HttpServer::listen(quint16 port)
{
    auto *tcpServer = new QTcpServer(this);
    QHostAddress bindAddr = QHostAddress::LocalHost;
    if (!tcpServer->listen(bindAddr, port))
    {
        _log.error(QString("Failed to bind to port %1 on %2").arg(port).arg(bindAddr.toString()));
        delete tcpServer;
        return false;
    }

    bool bound = _server.bind(tcpServer);
    if (bound)
    {
        _log.info(QString("Listening on %1:%2").arg(bindAddr.toString()).arg(port));
    }
    return bound;
}

QFuture<QHttpServerResponse> HttpServer::handleApiRoot(const QHttpServerRequest &/*request*/)
{
    QJsonObject root;
    root["service"] = "Carbon Engine REST API";
    root["version"] = AppInfo::Version;
    root["workload"] = QString::fromUtf8(AppInfo::WorkloadTitle);
    root["_links"] = Hateoas::rootLinks();
    return QtFuture::makeReadyFuture(QHttpServerResponse(root));
}

QFuture<QHttpServerResponse> HttpServer::handleIngest(const QHttpServerRequest &request)
{
    auto doc = QJsonDocument::fromJson(request.body());
    QJsonArray pathArray = doc.object().value("file_paths").toArray();

    QStringList filePaths;
    for (const QJsonValue& value : pathArray) {
        if (value.isString() && !value.toString().trimmed().isEmpty()) {
            filePaths.append(value.toString().trimmed());
        }
    }

    if (filePaths.isEmpty()) {
        _log.error("Ingest request missing file_paths");
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::BadRequest,
            "Ingest request missing valid 'file_paths' array"));
    }

    for (const QString& path : filePaths) {
        QFileInfo fi(path);
        if (!fi.exists() || !fi.isFile()) {
            _log.error(QString("Ingest file not found on disk: %1").arg(path));
            return QtFuture::makeReadyFuture(jsonError(
                QHttpServerResponder::StatusCode::BadRequest,
                QString("File not found on disk: %1").arg(path)));
        }
    }

    int jobId = _db.enqueueJob(filePaths);
    if (jobId < 0) {
        _log.error(QString("Failed to enqueue job for %1 document(s)").arg(filePaths.size()));
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::InternalServerError,
            "Failed to persist ingestion job to database"));
    }

    _log.info(QString("Job %1 queued for %2 document(s)").arg(jobId).arg(filePaths.size()));
    _jobQueue.notifyNewJob();
    QJsonObject resp;
    resp["status"] = "QUEUED";
    resp["job_id"] = jobId;
    resp["_links"] = Hateoas::ingestLinks(jobId);
    return QtFuture::makeReadyFuture(QHttpServerResponse(resp));
}

QFuture<QHttpServerResponse> HttpServer::handleJobStatus(const QHttpServerRequest &request)
{
    bool ok = false;
    int jobId = request.query().queryItemValue("job_id").toInt(&ok);

    if (!ok || jobId < 0)
    {
        _log.error("Job status request missing job_id query parameter");
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::BadRequest,
            "Missing or invalid 'job_id' query parameter"));
    }

    QString status = _db.getJobStatus(jobId);
    if (status.isEmpty())
    {
        _log.error(QString("Job status requested for unknown job %1").arg(jobId));
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::NotFound,
            QString("Job %1 not found").arg(jobId)));
    }

    QJsonObject obj;
    obj["job_id"] = jobId;
    obj["status"] = status;
    obj["extraction_status"] = _db.getExtractionStatus(jobId);
    obj["report_locked"] = _db.isReportLocked(jobId);
    obj["documents"] = _reportService.getJobDocumentsJson(jobId);
    obj["_links"] = Hateoas::jobLinks(jobId, status, obj["extraction_status"].toString(), obj["report_locked"].toBool());

    return QtFuture::makeReadyFuture(QHttpServerResponse(obj));
}

QFuture<QHttpServerResponse> HttpServer::handleSystemStatus(const QHttpServerRequest& /*request*/)
{
    QJsonObject obj = _monitor.getSystemSnapshot();
    bool isGpuBuild = _llama.isGpuSupported();
    if (!isGpuBuild) {
        obj["gpu_present"] = false;
        obj["gpu_pct"] = QJsonValue(QJsonValue::Null);
        obj["vram_used_mb"] = 0;
        obj["vram_total_mb"] = 0;
    }
    obj["gpu_offload_mode"]     = _llama.offloadModeString();
    obj["gpu_layers_offloaded"] = _llama.activeGenGpuLayers();
    obj["job_queue_depth"]      = _db.getPendingJobCount();

    quint64 dbBytes             = _db.diskSizeBytes();
    double dbMb                 = static_cast<double>(dbBytes) / (1024.0 * 1024.0);
    int totalChunks             = _db.totalChunkCount();
    obj["db_status"]            = totalChunks > 0
                                  ? QString("%1 MB (%2 chunks)").arg(QString::number(dbMb, 'f', 1)).arg(totalChunks)
                                  : QString("%1 MB").arg(QString::number(dbMb, 'f', 1));

    obj["cloud_enabled"]        = false;
    obj["active_engine_mode"]   = EngineMode::Offline;
    bool genModelLoaded = _llama.isGenModelLoaded();
    bool genModelPresent = QFile::exists(kGenerationModelPath);

    QString activeModelName;
    if (genModelLoaded) {
        activeModelName = QFileInfo(kGenerationModelPath).fileName();
    } else if (_llama.isEmbdModelLoaded()) {
        activeModelName = QFileInfo(kEmbeddingModelPath).fileName();
    } else if (genModelPresent) {
        activeModelName = QString("Standby (%1)").arg(QFileInfo(kGenerationModelPath).fileName());
    } else {
        activeModelName = "None (Not Downloaded)";
    }

    obj["active_model"]         = activeModelName;
    obj["model_loaded"]         = genModelLoaded;
    obj["inference_mode"]          = _llama.activeInferenceModeString();
    obj["force_cpu"]               = _llama.isForceCpu();
    obj["force_gpu"]               = _llama.isForceGpu();
    obj["system_specs_precedence"]  = (!_llama.isForceCpu() && !_llama.isForceGpu());
    obj["workload_tag"]            = QString::fromUtf8(AppInfo::WorkloadTag);
    obj["workload_title"]          = QString::fromUtf8(AppInfo::WorkloadTitle);
    obj["_links"]                  = Hateoas::systemLinks();

    return QtFuture::makeReadyFuture(QHttpServerResponse(obj));
}

QFuture<QHttpServerResponse> HttpServer::handleGetSettings(const QHttpServerRequest& /*request*/)
{
    QJsonObject obj;
    bool isGpuBuild = _llama.isGpuSupported();
    bool forceCpu = _llama.isForceCpu();
    bool forceGpu = isGpuBuild ? _llama.isForceGpu() : false;
    bool systemSpecsPrecedence = (!forceCpu && !forceGpu);

    obj["force_cpu"] = forceCpu;
    obj["force_gpu"] = forceGpu;
    obj["system_specs_precedence"] = systemSpecsPrecedence;
    obj["active_mode"] = _llama.activeInferenceModeString();
    obj["gpu_present"] = isGpuBuild ? _monitor.gpuPresent() : false;
    obj["gpu_supported"] = isGpuBuild;
    obj["gpu_name"] = isGpuBuild ? _monitor.gpuDeviceName() : QString();
    obj["vram_total_mb"] = isGpuBuild ? static_cast<qint64>(_monitor.vramTotalMb()) : 0;
    obj["workload_title"] = QString::fromUtf8(AppInfo::WorkloadTitle);
    obj["workload_tag"] = QString::fromUtf8(AppInfo::WorkloadTag);
    obj["_links"] = Hateoas::settingsLinks();

    return QtFuture::makeReadyFuture(QHttpServerResponse(obj));
}

QFuture<QHttpServerResponse> HttpServer::handlePostSettings(const QHttpServerRequest& request)
{
    auto doc = QJsonDocument::fromJson(request.body());
    if (!doc.isObject()) {
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::BadRequest,
            "Invalid JSON payload for /api/settings"));
    }

    QJsonObject reqObj = doc.object();
    if (reqObj.contains("force_cpu")) {
        _llama.setForceCpu(reqObj.value("force_cpu").toBool());
    }
    if (reqObj.contains("force_gpu")) {
        _llama.setForceGpu(reqObj.value("force_gpu").toBool());
    }

    return handleGetSettings(request);
}

QFuture<QHttpServerResponse> HttpServer::handleExtractionStart(const QHttpServerRequest &request)
{
    auto doc = QJsonDocument::fromJson(request.body());
    int jobId = doc.object().value("job_id").toInt(CoreConstants::InvalidJobId);

    if (jobId < 0) {
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::BadRequest,
            "Missing or invalid 'job_id'"));
    }

    QString status = _db.getExtractionStatus(jobId);
    if (status == ExtractionStatus::Extracting) {
        QJsonObject resp;
        resp["job_id"] = jobId;
        resp["status"] = ExtractionStatus::Extracting;
        resp["_links"] = Hateoas::extractionStartLinks(jobId);
        return QtFuture::makeReadyFuture(QHttpServerResponse(resp));
    }

    if (!QFile::exists(kGenerationModelPath) || !QFile::exists(kEmbeddingModelPath)) {
        _log.error("Cannot start extraction: required AI model files are missing from disk.");
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::ServiceUnavailable,
            "AI model files not found on disk. Please run download-models or place GGUF models in '<Documents>/Carbon ESG/models/'."
        ));
    }

    _extractionService.startAsyncExtraction(jobId);

    QJsonObject resp;
    resp["job_id"] = jobId;
    resp["status"] = ExtractionStatus::Extracting;
    resp["_links"] = Hateoas::extractionStartLinks(jobId);
    return QtFuture::makeReadyFuture(QHttpServerResponse(resp));
}

QFuture<QHttpServerResponse> HttpServer::handleExtractionStatus(const QHttpServerRequest &request)
{
    bool ok = false;
    int jobId = request.query().queryItemValue("job_id").toInt(&ok);

    if (!ok || jobId <= 0 || jobId == CoreConstants::InvalidJobId) {
        _log.error("Extraction status request missing job_id query parameter");
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::BadRequest,
            "Missing or invalid 'job_id' query parameter"));
    }

    QString status = _db.getExtractionStatus(jobId);
    if (status.isEmpty()) {
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::NotFound,
            QString("Job %1 not found").arg(jobId)));
    }

    QJsonObject resp;
    resp["job_id"] = jobId;
    resp["status"] = status;
    resp["engine_mode"] = EngineMode::Offline;
    resp["active_model"] = QFileInfo(kGenerationModelPath).fileName();

    auto progress = _extractionService.currentProgress();
    QJsonArray missingArr;
    if (_extractionService.activeJobId() == jobId || (progress.jobId == jobId && progress.currentStep > 0)) {
        resp["current_step"] = progress.currentStep;
        resp["total_steps"] = progress.totalSteps;
        resp["current_group"] = progress.currentGroupId;
        resp["current_group_label"] = progress.currentGroupLabel;
        resp["progress_pct"] = progress.totalSteps > 0
            ? (static_cast<double>(progress.currentStep) / progress.totalSteps) * 100.0
            : 0.0;
        resp["last_latency_ms"] = progress.lastLatencyMs;

        for (const auto& sec : progress.missingSections) {
            QJsonObject secObj;
            secObj["group_id"] = sec.groupId;
            secObj["group_label"] = sec.groupLabel;
            QJsonArray keysArr;
            for (const auto& k : sec.missingKeys) {
                keysArr.append(k);
            }
            secObj["missing_keys"] = keysArr;
            missingArr.append(secObj);
        }
    } else {
        QVector<ReportSection> sections = _db.getReportSections(jobId);
        for (const auto& sec : sections) {
            const FieldGroup* grp = _catalog.findGroup(sec.groupId);
            if (!grp) continue;
            QJsonObject dataObj = QJsonDocument::fromJson(sec.dataJson.toUtf8()).object();
            QStringList missing;
            for (const QString& key : grp->allFieldKeys()) {
                if (!dataObj.contains(key) || dataObj.value(key).isNull()) {
                    missing.append(key);
                } else if (dataObj.value(key).isString()) {
                    QString s = dataObj.value(key).toString().trimmed();
                    if (s.isEmpty() || s == "null" || s.compare("N/A", Qt::CaseInsensitive) == 0 ||
                        s == "-" || s == "--" || s.compare("None", Qt::CaseInsensitive) == 0 ||
                        s.compare("<Not provided>", Qt::CaseInsensitive) == 0 ||
                        s.startsWith("Not specified in the provided context", Qt::CaseInsensitive) ||
                        s.compare("Not Reported", Qt::CaseInsensitive) == 0 ||
                        s.compare("Not Available", Qt::CaseInsensitive) == 0 ||
                        s.compare("Not Applicable", Qt::CaseInsensitive) == 0 ||
                        s.compare("Not Disclosed", Qt::CaseInsensitive) == 0) {
                        missing.append(key);
                    }
                } else if (dataObj.value(key).isArray()) {
                    QJsonArray arr = dataObj.value(key).toArray();
                    if (arr.isEmpty()) {
                        missing.append(key);
                    }
                }
            }
            if (!missing.isEmpty()) {
                QJsonObject secObj;
                secObj["group_id"] = grp->id;
                secObj["group_label"] = grp->label;
                QJsonArray keysArr;
                for (const auto& k : missing) {
                    keysArr.append(k);
                }
                secObj["missing_keys"] = keysArr;
                missingArr.append(secObj);
            }
        }
    }
    resp["missing_metrics"] = missingArr;

    resp["_links"] = Hateoas::extractionStatusLinks(jobId, status);
    return QtFuture::makeReadyFuture(QHttpServerResponse(resp));
}

QFuture<QHttpServerResponse> HttpServer::handleExtractionCancel(const QHttpServerRequest &request)
{
    auto doc = QJsonDocument::fromJson(request.body());
    int jobId = doc.object().value("job_id").toInt(CoreConstants::InvalidJobId);
    if (jobId < 0) {
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::BadRequest, "Missing valid 'job_id' parameter"));
    }

    _log.warn(QString("Cancellation requested for extraction job %1").arg(jobId));
    _extractionService.cancelJob(jobId);
    _db.setExtractionStatus(jobId, ExtractionStatus::Cancelled);

    QJsonObject resp;
    resp["status"] = "CANCELLED";
    resp["job_id"] = jobId;
    resp["message"] = "Extraction halted. All in-flight tasks cancelled.";
    resp["_links"] = Hateoas::extractionCancelLinks(jobId);
    return QtFuture::makeReadyFuture(QHttpServerResponse(resp));
}

QFuture<QHttpServerResponse> HttpServer::handleJobCancel(const QHttpServerRequest &request)
{
    auto doc = QJsonDocument::fromJson(request.body());
    int jobId = doc.object().value("job_id").toInt(CoreConstants::InvalidJobId);
    if (jobId < 0) {
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::BadRequest, "Missing valid 'job_id' parameter"));
    }

    _log.warn(QString("Cancellation requested for document ingestion job %1").arg(jobId));
    _jobQueue.cancelJob(jobId);
    _db.updateJobStatus(jobId, JobStatus::Cancelled);

    QJsonObject resp;
    resp["status"] = "CANCELLED";
    resp["job_id"] = jobId;
    resp["message"] = "Ingestion halted. All in-flight tasks cancelled.";
    resp["_links"] = Hateoas::jobCancelLinks(jobId);
    return QtFuture::makeReadyFuture(QHttpServerResponse(resp));
}

QFuture<QHttpServerResponse> HttpServer::handleExtractionSections(const QHttpServerRequest &request)
{
    bool ok = false;
    int jobId = request.query().queryItemValue("job_id").toInt(&ok);

    if (!ok || jobId < 0) {
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::BadRequest,
            "Missing or invalid 'job_id' query parameter"));
    }

    if (_db.getJobStatus(jobId).isEmpty()) {
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::NotFound,
            QString("Job %1 not found").arg(jobId)));
    }

    QJsonObject resp = _reportService.getExtractionSections(jobId);
    bool isLocked = _db.isReportLocked(jobId);
    resp["is_locked"] = isLocked;
    resp["status"] = _db.getExtractionStatus(jobId);
    resp["_links"] = Hateoas::extractionSectionsLinks(jobId, isLocked);
    return QtFuture::makeReadyFuture(QHttpServerResponse(resp));
}

QFuture<QHttpServerResponse> HttpServer::handleExtractionSectionUpdate(const QHttpServerRequest &request)
{
    auto doc = QJsonDocument::fromJson(request.body());
    int jobId = doc.object().value("job_id").toInt(CoreConstants::InvalidJobId);
    QString groupId = doc.object().value("group_id").toString();
    QJsonObject data = doc.object().value("data").toObject();

    if (jobId < 0 || groupId.isEmpty()) {
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::BadRequest,
            "Missing valid 'job_id' or 'group_id' in request body"));
    }

    QString errMsg;
    bool forbidden = false;
    if (!_reportService.updateSection(jobId, groupId, data, errMsg, forbidden)) {
        return QtFuture::makeReadyFuture(jsonError(
            forbidden ? QHttpServerResponder::StatusCode::Forbidden
                      : QHttpServerResponder::StatusCode::InternalServerError,
            errMsg));
    }

    QJsonObject resp;
    resp["status"] = ReportSectionStatus::Updated;
    resp["group_id"] = groupId;
    resp["job_id"] = jobId;
    resp["_links"] = Hateoas::extractionSectionUpdateLinks(jobId);
    return QtFuture::makeReadyFuture(QHttpServerResponse(resp));
}

QFuture<QHttpServerResponse> HttpServer::handleExtractionAccept(const QHttpServerRequest &request)
{
    auto doc = QJsonDocument::fromJson(request.body());
    int jobId = doc.object().value("job_id").toInt(CoreConstants::InvalidJobId);

    if (jobId < 0) {
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::BadRequest,
            "Extraction accept request missing valid 'job_id'"));
    }

    QString errMsg;
    if (!_reportService.acceptReport(jobId, errMsg)) {
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::InternalServerError,
            errMsg));
    }
    _feedbackService.recordReportCompleted();
    QJsonObject resp;
    resp["status"] = ExtractionStatus::Accepted;
    resp["job_id"] = jobId;
    resp["_links"] = Hateoas::extractionAcceptLinks(jobId);
    return QtFuture::makeReadyFuture(QHttpServerResponse(resp));
}

QFuture<QHttpServerResponse> HttpServer::handleReportExport(const QHttpServerRequest &request)
{
    auto doc = QJsonDocument::fromJson(request.body());
    int jobId = doc.object().value("job_id").toInt(CoreConstants::InvalidJobId);
    bool allowDraft = doc.object().value("draft").toBool(true);

    if (jobId < 0) {
        _log.error("Report export request missing job_id");
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::BadRequest,
            "Report export request missing valid 'job_id'"));
    }

    bool isLocked = _db.isReportLocked(jobId);
    QString html = _exporter.exportJob(jobId, allowDraft || isLocked);
    QString outputPath = doc.object().value("output_path").toString().trimmed();

    QJsonObject resp;
    resp["job_id"] = jobId;
    resp["is_locked"] = isLocked;
    if (!outputPath.isEmpty()) {
        QUrl url(outputPath);
        if (url.isLocalFile()) {
            outputPath = url.toLocalFile();
        } else if (outputPath.startsWith(QLatin1String("file://"), Qt::CaseInsensitive)) {
            outputPath = QUrl(outputPath).toLocalFile();
        }
        QFile file(outputPath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            _log.error(QString("Failed to write exported HTML report to %1: %2").arg(outputPath, file.errorString()));
            return QtFuture::makeReadyFuture(jsonError(
                QHttpServerResponder::StatusCode::InternalServerError,
                QString("Failed to save exported report to '%1': %2").arg(outputPath, file.errorString())));
        }
        QTextStream out(&file);
        out << html;
        file.close();
        resp["saved"] = true;
        resp["output_path"] = outputPath;
    } else {
        resp["report"] = html;
    }
    resp["_links"] = Hateoas::reportExportLinks(jobId, isLocked);
    return QtFuture::makeReadyFuture(QHttpServerResponse(resp));
}

QFuture<QHttpServerResponse> HttpServer::handleReportsList(const QHttpServerRequest &request)
{
    bool ok = false;
    int limit = request.query().queryItemValue("limit").toInt(&ok);
    int offset = request.query().queryItemValue("offset").toInt();

    QJsonArray rawList = _reportService.listReports(ok ? limit : 0, offset);
    QJsonArray enrichedList = Hateoas::enrichReportsList(rawList);
    return QtFuture::makeReadyFuture(QHttpServerResponse(enrichedList));
}

struct ReportDeleteTask {
    Database* db;
    JobQueue* jobQueue;
    ReportExtractionService* extractionService;
    VectorIndexRegistry* indexRegistry;
    int jobId;

    QHttpServerResponse operator()() const {
        jobQueue->cancelJob(jobId);
        extractionService->cancelJob(jobId);

        int waitCount = 0;
        while ((jobQueue->currentJobId() == jobId || extractionService->activeJobId() == jobId) && waitCount < 15) {
            QThread::msleep(80);
            waitCount++;
        }
        extractionService->factStore().clearForJob(jobId);

        bool deleted = db->deleteJob(jobId);
        if (!deleted) {
            return jsonError(
                QHttpServerResponder::StatusCode::InternalServerError,
                QString("Failed to delete job %1 from database").arg(jobId));
        }
        indexRegistry->remove(jobId);
        QJsonObject resp;
        resp["status"] = "DELETED";
        resp["job_id"] = jobId;
        resp["_links"] = Hateoas::reportDeleteLinks(jobId);
        return QHttpServerResponse(resp);
    }
};

QFuture<QHttpServerResponse> HttpServer::handleReportDelete(const QHttpServerRequest &request)
{
    bool ok = false;
    int jobId = request.query().queryItemValue("job_id").toInt(&ok);
    if (!ok || jobId <= 0 || jobId == CoreConstants::InvalidJobId) {
        _log.error("Report delete request missing valid job_id");
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::BadRequest,
            "Missing or invalid 'job_id' query parameter"));
    }

    _log.info(QString("Asynchronously deleting report / job %1 off-thread").arg(jobId));
    ReportDeleteTask task{&_db, &_jobQueue, &_extractionService, &_indexRegistry, jobId};
    return QtConcurrent::run(QThreadPool::globalInstance(), task);
}

QFuture<QHttpServerResponse> HttpServer::handleJobDocuments(const QHttpServerRequest &request)
{
    bool ok = false;
    int jobId = request.query().queryItemValue("job_id").toInt(&ok);

    if (!ok || jobId < 0) {
        _log.error("Job documents request missing job_id query parameter");
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::BadRequest,
            "Missing or invalid 'job_id' query parameter"));
    }

    if (_db.getJobStatus(jobId).isEmpty()) {
        _log.error(QString("Job documents requested for unknown job %1").arg(jobId));
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::NotFound,
            QString("Job %1 not found").arg(jobId)));
    }

    QJsonObject resp;
    resp["job_id"] = jobId;
    resp["documents"] = _reportService.getJobDocumentsJson(jobId);
    resp["_links"] = Hateoas::jobDocumentsLinks(jobId);
    return QtFuture::makeReadyFuture(QHttpServerResponse(resp));
}

QFuture<QHttpServerResponse> HttpServer::handleGetSchemaBrsr(const QHttpServerRequest &request)
{
    Q_UNUSED(request);
    QJsonObject schemaObj = _catalog.schemaMetadata();
    schemaObj["_links"] = Hateoas::schemaBrsrLinks();
    return QtFuture::makeReadyFuture(QHttpServerResponse(schemaObj));
}

QJsonObject HttpServer::buildModelsStatusJson() const
{
    QJsonObject obj;
    obj["models_ready"] = ModelDownloader::areModelsPresent();
    obj["formatted_total_size"] = ModelDownloader::formattedTotalSize();
    obj["is_downloading"] = _modelDownloader.isDownloading();
    obj["has_error"] = _modelDownloader.hasError();
    obj["error_message"] = _modelDownloader.errorMessage();
    obj["status_text"] = _modelDownloader.statusText();
    obj["current_model_name"] = _modelDownloader.currentModelName();
    obj["progress"] = _modelDownloader.progress();
    obj["progress_percent"] = _modelDownloader.progressPercent();
    obj["download_speed"] = _modelDownloader.downloadSpeed();
    obj["target_directory"] = _modelDownloader.targetDirectory();
    return obj;
}

static void appendOperationStatus(const OperationStatus& status, QJsonObject& obj)
{
    obj["status_message"] = status.statusMessage;
    obj["error_message"] = status.errorMessage;
    obj["has_error"] = status.hasError;
}

QJsonObject HttpServer::buildUpdatesStatusJson() const
{
    QJsonObject obj;
    obj["current_version"] = _feedbackService.currentVersion();
    obj["latest_version"] = _feedbackService.latestVersion();
    obj["release_url"] = _feedbackService.releaseUrl();
    obj["installer_download_url"] = _feedbackService.installerDownloadUrl();
    obj["is_checking"] = _feedbackService.isCheckingUpdate();
    obj["update_available"] = _feedbackService.updateAvailable();
    obj["should_prompt_update"] = _feedbackService.shouldPromptUpdate();
    appendOperationStatus(_feedbackService.updateStatus(), obj);
    return obj;
}

QJsonObject HttpServer::buildFeedbackStatusJson() const
{
    QJsonObject obj;
    obj["should_prompt_feedback"] = _feedbackService.shouldPromptFeedback();
    obj["is_submitting"] = _feedbackService.isSubmittingIssue();
    appendOperationStatus(_feedbackService.feedbackStatus(), obj);
    return obj;
}

QFuture<QHttpServerResponse> HttpServer::handleGetModels(const QHttpServerRequest& /*request*/)
{
    return QtFuture::makeReadyFuture(QHttpServerResponse(buildModelsStatusJson()));
}

QFuture<QHttpServerResponse> HttpServer::handlePostModelsDownload(const QHttpServerRequest& /*request*/)
{
    if (_modelDownloader.hasError()) {
        _modelDownloader.retryDownload();
    } else if (!_modelDownloader.isDownloading()) {
        _modelDownloader.startDownload();
    }
    return QtFuture::makeReadyFuture(QHttpServerResponse(buildModelsStatusJson()));
}

QFuture<QHttpServerResponse> HttpServer::handlePostModelsCancel(const QHttpServerRequest& /*request*/)
{
    _modelDownloader.cancelDownload();
    return QtFuture::makeReadyFuture(QHttpServerResponse(buildModelsStatusJson()));
}

QFuture<QHttpServerResponse> HttpServer::handlePostModelsCheck(const QHttpServerRequest& /*request*/)
{
    _modelDownloader.checkModels();
    return QtFuture::makeReadyFuture(QHttpServerResponse(buildModelsStatusJson()));
}

QFuture<QHttpServerResponse> HttpServer::handleGetUpdates(const QHttpServerRequest& /*request*/)
{
    return QtFuture::makeReadyFuture(QHttpServerResponse(buildUpdatesStatusJson()));
}

QFuture<QHttpServerResponse> HttpServer::handlePostUpdatesCheck(const QHttpServerRequest& /*request*/)
{
    _feedbackService.clearUpdateStatus();
    _feedbackService.checkForUpdates();
    return QtFuture::makeReadyFuture(QHttpServerResponse(buildUpdatesStatusJson()));
}

QFuture<QHttpServerResponse> HttpServer::handlePostUpdatesDismiss(const QHttpServerRequest& /*request*/)
{
    _feedbackService.dismissCurrentUpdate();
    return QtFuture::makeReadyFuture(QHttpServerResponse(buildUpdatesStatusJson()));
}

static bool parseBoolQueryParam(const QHttpServerRequest& request, const char* key, bool fallback)
{
    const QString val = request.query().queryItemValue(key);
    if (val.isEmpty()) {
        return fallback;
    }
    return val != QLatin1String("0") && val != QLatin1String("false");
}

QFuture<QHttpServerResponse> HttpServer::handleGetDiagnosticsPreview(const QHttpServerRequest& request)
{
    const bool includeLogs = parseBoolQueryParam(request, "include_logs", true);
    const bool includeSysInfo = parseBoolQueryParam(request, "include_sys_info", true);
    const bool includeModelInfo = parseBoolQueryParam(request, "include_model_info", includeSysInfo);

    QJsonObject obj;
    obj["markdown"] = _feedbackService.getDiagnosticPreview(includeLogs, includeSysInfo, includeModelInfo);
    return QtFuture::makeReadyFuture(QHttpServerResponse(obj));
}

QFuture<QHttpServerResponse> HttpServer::handlePostBugReport(const QHttpServerRequest& request)
{
    auto doc = QJsonDocument::fromJson(request.body());
    if (!doc.isObject()) {
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::BadRequest,
            "Invalid JSON payload for bug report"));
    }

    QJsonObject reqObj = doc.object();
    const bool includeSysInfo = reqObj.value("include_sys_info").toBool(true);
    const bool includeModelInfo = reqObj.value("include_model_info").toBool(includeSysInfo);
    _feedbackService.clearFeedbackStatus();
    _feedbackService.submitBugReport(
        reqObj.value("title").toString(),
        reqObj.value("description").toString(),
        reqObj.value("steps").toString(),
        reqObj.value("severity").toString(),
        reqObj.value("include_logs").toBool(true),
        includeSysInfo,
        includeModelInfo,
        reqObj.value("contact_email").toString()
    );
    return QtFuture::makeReadyFuture(QHttpServerResponse(buildFeedbackStatusJson()));
}

QFuture<QHttpServerResponse> HttpServer::handleGetFeedbackStatus(const QHttpServerRequest& /*request*/)
{
    return QtFuture::makeReadyFuture(QHttpServerResponse(buildFeedbackStatusJson()));
}

QFuture<QHttpServerResponse> HttpServer::handlePostFeedback(const QHttpServerRequest& request)
{
    auto doc = QJsonDocument::fromJson(request.body());
    if (!doc.isObject()) {
        return QtFuture::makeReadyFuture(jsonError(
            QHttpServerResponder::StatusCode::BadRequest,
            "Invalid JSON payload for feedback"));
    }

    QJsonObject reqObj = doc.object();
    _feedbackService.clearFeedbackStatus();
    _feedbackService.submitFeedback(
        reqObj.value("rating").toInt(5),
        reqObj.value("category").toString(),
        reqObj.value("comments").toString(),
        reqObj.value("include_sys_info").toBool(true),
        reqObj.value("contact_email").toString()
    );
    return QtFuture::makeReadyFuture(QHttpServerResponse(buildFeedbackStatusJson()));
}

QFuture<QHttpServerResponse> HttpServer::handlePostFeedbackSnooze(const QHttpServerRequest& request)
{
    auto doc = QJsonDocument::fromJson(request.body());
    int days = doc.isObject() ? doc.object().value("days").toInt(7) : 7;
    _feedbackService.snoozeFeedback(days);
    return QtFuture::makeReadyFuture(QHttpServerResponse(buildFeedbackStatusJson()));
}

QFuture<QHttpServerResponse> HttpServer::handlePostFeedbackDismiss(const QHttpServerRequest& /*request*/)
{
    _feedbackService.dismissFeedbackForever();
    return QtFuture::makeReadyFuture(QHttpServerResponse(buildFeedbackStatusJson()));
}

