#pragma once

#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Persists per-game score history in the app data directory.
class StatsStore : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    // The local date (ISO), checked every minute and when the app comes back, so screens move on at midnight.
    Q_PROPERTY(QString today READ today NOTIFY todayChanged)

public:
    explicit StatsStore(QObject* parent = nullptr);

    int revision() const { return revision_; }
    QString today() const { return today_; }

    // Returns true when the score is a new personal best.
    Q_INVOKABLE bool record(const QString& game, double score, const QVariantMap& details = {});
    Q_INVOKABLE bool hasScores(const QString& game) const;
    Q_INVOKABLE double best(const QString& game) const;
    Q_INVOKABLE double average(const QString& game, int lastN = 10) const;
    Q_INVOKABLE int plays(const QString& game) const;
    Q_INVOKABLE QVariantList recentScores(const QString& game, int limit = 30) const;
    Q_INVOKABLE void clear(const QString& game = QString());
    // Reads the scores from disk again (after a backup is restored).
    Q_INVOKABLE void reload();

    // Whether a Daily Workout was recorded for `date` (ISO).
    Q_INVOKABLE bool hasDaily(const QString& date) const;
    // { streak, bestStreak, days, doneToday, todayScore, week: [{ label, date, done, today }] } (the week ends today)
    Q_INVOKABLE QVariantMap dailySummary(const QString& today = QString()) const;

signals:
    void changed();
    void todayChanged();

private:
    QString filePath() const;
    void load();
    void save() const;
    void refreshToday();

    QJsonObject games_;
    int revision_ = 0;
    QString today_;
    QTimer dayTimer_;
};
