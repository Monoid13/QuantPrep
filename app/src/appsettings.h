#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

// App-wide preferences shown on the Settings page, kept in QSettings (so a backup carries them).
class AppSettings : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Ask before Back leaves a running round (on by default).
    Q_PROPERTY(bool confirmQuit READ confirmQuit WRITE setConfirmQuit NOTIFY confirmQuitChanged)
    // Turn off decorative animations: page transitions, count-ups, selection fades (off by default).
    Q_PROPERTY(bool reduceMotion READ reduceMotion WRITE setReduceMotion NOTIFY reduceMotionChanged)
    Q_PROPERTY(QString version READ version CONSTANT)

public:
    static AppSettings* instance();
    static AppSettings* create(QQmlEngine*, QJSEngine*);

    bool confirmQuit() const { return confirmQuit_; }
    void setConfirmQuit(bool on);
    bool reduceMotion() const { return reduceMotion_; }
    void setReduceMotion(bool on);
    QString version() const;

    // Reads the settings again (after a backup is restored).
    void reload();

signals:
    void confirmQuitChanged();
    void reduceMotionChanged();

private:
    explicit AppSettings(QObject* parent = nullptr);

    bool confirmQuit_ = true;
    bool reduceMotion_ = false;
};
