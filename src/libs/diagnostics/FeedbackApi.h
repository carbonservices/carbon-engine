#ifndef FEEDBACK_API_H
#define FEEDBACK_API_H

#include <QString>
#include <QUrl>

class FeedbackApi {
public:
    static QUrl bugReportUrl()
    {
        return QUrl(QString::fromLatin1(CarbonServiceOrigin) + QString::fromLatin1(BugReportRoute));
    }

    static QUrl feedbackUrl()
    {
        return QUrl(QString::fromLatin1(CarbonServiceOrigin) + QString::fromLatin1(FeedbackRoute));
    }

private:
    static constexpr const char* CarbonServiceOrigin = "https://carbonesg.online";
    static constexpr const char* BugReportRoute = "/api/bug-report";
    static constexpr const char* FeedbackRoute = "/api/feedback";
};

#endif // FEEDBACK_API_H
