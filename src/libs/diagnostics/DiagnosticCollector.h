#ifndef DIAGNOSTIC_COLLECTOR_H
#define DIAGNOSTIC_COLLECTOR_H

#include <QString>

class DiagnosticCollector {
public:
    static QString collectSystemInfoMarkdown();
    static QString collectModelInfoMarkdown();
    static QString collectLogsMarkdown(int maxLines = 80, bool wrapInDetails = true);

    static QString buildDiagnosticsPreview(
        bool includeSysInfo,
        bool includeModelInfo,
        bool includeLogs
    );

private:
    static QString sanitizeLogContent(const QString &raw);
    static QString formatBytes(qint64 bytes);
};

#endif // DIAGNOSTIC_COLLECTOR_H
