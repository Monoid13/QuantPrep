#include "appsettings.h"

#include <QQmlEngine>
#include <QSettings>

namespace {
const QString kConfirmQuitKey = QStringLiteral("app/confirmQuit");
const QString kReduceMotionKey = QStringLiteral("app/reduceMotion");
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
    const QSettings s;
    confirmQuit_ = s.value(kConfirmQuitKey, true).toBool();
    reduceMotion_ = s.value(kReduceMotionKey, false).toBool();
}

void AppSettings::setConfirmQuit(bool on)
{
    if (on == confirmQuit_)
        return;
    confirmQuit_ = on;
    QSettings().setValue(kConfirmQuitKey, on);
    emit confirmQuitChanged();
}

void AppSettings::setReduceMotion(bool on)
{
    if (on == reduceMotion_)
        return;
    reduceMotion_ = on;
    QSettings().setValue(kReduceMotionKey, on);
    emit reduceMotionChanged();
}

QString AppSettings::version() const
{
    return QStringLiteral(QUANTPREP_VERSION);
}

void AppSettings::reload()
{
    const QSettings s;
    const bool on = s.value(kConfirmQuitKey, true).toBool();
    if (on != confirmQuit_) {
        confirmQuit_ = on;
        emit confirmQuitChanged();
    }
    const bool still = s.value(kReduceMotionKey, false).toBool();
    if (still != reduceMotion_) {
        reduceMotion_ = still;
        emit reduceMotionChanged();
    }
}
