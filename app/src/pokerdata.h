#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include "app/persist.hpp"
#include "bots/stats.hpp"

class QQmlEngine;
class QJSEngine;

// Shared Hold'em data for the poker screens: settings, long-term progress, hand history, opponent
// stats and the course. Everything is saved as JSON in the app data folder under "poker/".
class PokerData : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QVariantMap settings READ settings NOTIFY settingsChanged)
    Q_PROPERTY(int revision READ revision NOTIFY changed)

public:
    static PokerData* instance();
    static PokerData* create(QQmlEngine*, QJSEngine*);

    QVariantMap settings() const;
    int revision() const { return revision_; }

    // Changes one setting (see hl::Settings for keys) and saves it.
    Q_INVOKABLE void setSetting(const QString& key, const QVariant& value);
    Q_INVOKABLE QVariantList lineups() const;
    Q_INVOKABLE QVariantList profiles() const;

    // Totals, grades, leaks, positions and drills for the progress screen.
    Q_INVOKABLE QVariantMap summary() const;
    // Most recent hands first: [{ index, handNo, netBB, hole, board, grade, decisions, result }]
    Q_INVOKABLE QVariantList recentHands(int limit = 50) const;
    // A recorded hand with its action log and the coach's notes on each of your decisions.
    Q_INVOKABLE QVariantMap handRecord(int index) const;
    Q_INVOKABLE QVariantList course() const;
    Q_INVOKABLE QVariantList drills() const;
    // Raise-first-in chart for one position: { positions[], cells[169] {name, open, type}, width, text }
    Q_INVOKABLE QVariantMap rangeChart(const QString& position) const;
    Q_INVOKABLE void markChapterRead(const QString& key);
    Q_INVOKABLE void resetProgress();
    // Reads everything from disk again (after a backup is restored).
    void reload();

    hl::Settings settingsData;
    hl::Progress progress;
    hl::HistoryStore history;
    hl::StatsBook stats;

    // Called by the game and drills after they change progress.
    void notifyChanged();

signals:
    void settingsChanged();
    void changed();

private:
    explicit PokerData(QObject* parent = nullptr);
    int revision_ = 0;
};

// Helpers shared by the poker classes.
namespace pokerqt {
QVariant fromJson(const hl::Json& json);
QString str(const std::string& s);
QStringList cards(const std::vector<int>& cards);
} // namespace pokerqt
