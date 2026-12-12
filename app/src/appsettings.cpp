#include "appsettings.h"

#include <QQmlEngine>
#include <QSettings>

namespace {
const QString kConfirmQuitKey = QStringLiteral("app/confirmQuit");
} // namespace

AppSettings* AppSettings::instance()
{
    static AppSettings* settings = new AppSettings;
    return settings;
}

AppSettings* AppSettings::create(QQmlEngine*, QJSEngine*)
{
    AppSettings* settings = instance();
    QQmlEngine::setObjectOwnership(settings, QQmlEngine::CppOwnership);
    return settings;
}

AppSettings::AppSettings(QObject* parent)
    : QObject(parent)
{
    confirmQuit_ = QSettings().value(kConfirmQuitKey, true).toBool();
}

void AppSettings::setConfirmQuit(bool on)
{
    if (on == confirmQuit_)
        return;
    confirmQuit_ = on;
    QSettings().setValue(kConfirmQuitKey, on);
    emit confirmQuitChanged();
}

QString AppSettings::version() const
{
    return QStringLiteral(QUANTPREP_VERSION);
}

void AppSettings::reload()
{
    const bool on = QSettings().value(kConfirmQuitKey, true).toBool();
    if (on != confirmQuit_) {
        confirmQuit_ = on;
        emit confirmQuitChanged();
    }
}
