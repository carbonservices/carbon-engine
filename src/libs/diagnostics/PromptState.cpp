#include "PromptState.h"

#include <QDateTime>
#include <QSettings>
#include <QtGlobal>

void PromptState::recordApplicationLaunch() const
{
    QSettings settings;
    const int launches = settings.value(QLatin1String(LaunchCountKey), 0).toInt() + 1;
    settings.setValue(QLatin1String(LaunchCountKey), launches);
}

void PromptState::recordReportCompleted() const
{
    QSettings settings;
    const int count = settings.value(QLatin1String(ReportsCountKey), 0).toInt() + 1;
    settings.setValue(QLatin1String(ReportsCountKey), count);
}

bool PromptState::shouldShowPrompt() const
{
    QSettings settings;
    if (settings.value(QLatin1String(NeverAskKey), false).toBool()) {
        return false;
    }

    if (settings.value(QLatin1String(SubmittedKey), false).toBool()) {
        return false;
    }

    const QDateTime now = QDateTime::currentDateTime();
    const QDateTime snoozedUntil = settings.value(QLatin1String(SnoozedUntilKey)).toDateTime();
    if (snoozedUntil.isValid() && now < snoozedUntil) {
        return false;
    }

    const QDateTime lastPrompt = settings.value(QLatin1String(LastPromptTimeKey)).toDateTime();
    if (lastPrompt.isValid() && lastPrompt.daysTo(now) < DefaultCooldownDays) {
        return false;
    }

    const int reportsCount = settings.value(QLatin1String(ReportsCountKey), 0).toInt();
    const int launchCount = settings.value(QLatin1String(LaunchCountKey), 0).toInt();
    return reportsCount >= MinReportsBeforePrompt || launchCount >= MinLaunchesBeforePrompt;
}

void PromptState::recordPromptShown() const
{
    QSettings settings;
    settings.setValue(QLatin1String(LastPromptTimeKey), QDateTime::currentDateTime());
}

void PromptState::snoozeForDays(int days) const
{
    const int safeDays = qMax(1, days);
    const QDateTime now = QDateTime::currentDateTime();
    QSettings settings;
    settings.setValue(QLatin1String(LastPromptTimeKey), now);
    settings.setValue(QLatin1String(SnoozedUntilKey), now.addDays(safeDays));
}

void PromptState::dismissPermanently() const
{
    QSettings settings;
    settings.setValue(QLatin1String(NeverAskKey), true);
}

void PromptState::recordFeedbackSubmitted() const
{
    QSettings settings;
    settings.setValue(QLatin1String(SubmittedKey), true);
}
