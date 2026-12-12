#ifndef UPDATE_STATE_H
#define UPDATE_STATE_H

#include <QSettings>
#include <QString>

class UpdateState {
public:
    QString dismissedVersion() const
    {
        QSettings settings;
        return settings.value(QLatin1String(DismissedVersionKey)).toString();
    }

    void dismissVersion(const QString &version) const
    {
        if (version.isEmpty()) return;
        QSettings settings;
        settings.setValue(QLatin1String(DismissedVersionKey), version);
    }

private:
    static constexpr const char* DismissedVersionKey = "updates/dismissed_version";
};

#endif // UPDATE_STATE_H
