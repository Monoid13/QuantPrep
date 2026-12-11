#pragma once

#include "drillrunner.h"

#include "quantcore/drill.hpp"
#include "quantcore/leitner.hpp"

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <vector>

class QQmlEngine;
class QJSEngine;
class QJsonObject;

// The mistake deck: wrong answers from the multiple-choice and typed-answer games and the Daily Workout,
// brought back on a Leitner schedule (after 1, 3 and 7 days) until they are answered right three times.
// Saved in review.json in the app data folder:
// { "format": "quantprep-review", "version": 1, "cards": [{ id, game, section, topic, source ("game"/"daily"),
//   prompt, kind, choices, correct, answer, value, tight, loose, percent, explanation, book (optional), given,
//   created, due, lastSeen (ISO dates), box (1-3, 4 = mastered), lapses, reviews }] }
class MistakeDeck : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(int revision READ revision NOTIFY changed)
    // Whether new mistakes are saved (on by default).
    Q_PROPERTY(bool collecting READ collecting WRITE setCollecting NOTIFY collectingChanged)

public:
    static constexpr int kMaxCards = 300;

    static MistakeDeck* instance();
    static MistakeDeck* create(QQmlEngine*, QJSEngine*);

    int revision() const { return revision_; }
    bool collecting() const { return collecting_; }
    void setCollecting(bool on);

    // Saves a wrong answer (`source` is "game" or "daily"). The same question missed again goes back to box 1.
    void add(const qp::DrillItem& item, const QString& given, const QString& source);
    // Up to `limit` cards to review: the due ones, or for early practice the ones not yet due.
    std::vector<RunnerItem> session(bool early, int limit = 20) const;
    // Moves a card after a review; returns its new box, or 0 for an unknown id.
    int review(const QString& id, qp::ReviewOutcome outcome);

    // Cards due on `today` (ISO date; empty for the real today).
    Q_INVOKABLE int dueCount(const QString& today = QString()) const;
    // { due, active, retired, total, boxes: [box 1, box 2, box 3], games: [{ name, count }], nextDue: ISO or "" }
    Q_INVOKABLE QVariantMap summary(const QString& today = QString()) const;
    Q_INVOKABLE void remove(const QString& id);
    Q_INVOKABLE void clear();
    // Reads the deck from disk again (after a backup is restored).
    void reload();

signals:
    void changed();
    void collectingChanged();

private:
    struct Card {
        QString id;
        QString game;
        QString section;
        QString topic;
        QString source;
        QString prompt;
        qp::DrillKind kind = qp::DrillKind::Choice;
        QStringList choices;
        int correct = 0;
        QString answer;
        double value = 0.0;
        double tight = 0.0;
        double loose = 0.0;
        bool percent = false;
        QString explanation;
        QVariantMap book;
        QString given;
        qp::LeitnerState state;
    };

    explicit MistakeDeck(QObject* parent = nullptr);
    QString filePath() const;
    void load();
    void save() const;
    void touch();
    int indexOf(const QString& id) const;
    std::vector<qp::LeitnerState> states() const;
    RunnerItem toRunnerItem(const Card& card) const;
    static bool fromJson(const QJsonObject& obj, int today, Card* card);
    static QJsonObject toJson(const Card& card);

    std::vector<Card> cards_;
    bool collecting_ = true;
    int revision_ = 0;
};
