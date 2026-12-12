#pragma once

#include "quantcore/fermi.hpp"

#include <QObject>
#include <QString>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Fermi Markets: make a market (bid and ask) on ten unknown quantities, aiming at an honest 80% range, scored
// by width plus ten times the miss, both in decades.
class FermiMarkets : public QObject {
    Q_OBJECT
    QML_ELEMENT

    // A 60-second clock per question; running out scores nothing.
    Q_PROPERTY(bool shotClock READ shotClock WRITE setShotClock NOTIFY shotClockChanged)
    Q_PROPERTY(int shotSeconds READ shotSeconds CONSTANT)
    Q_PROPERTY(int rounds READ rounds CONSTANT)
    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(bool finished READ finished NOTIFY stateChanged)
    Q_PROPERTY(int round READ round NOTIFY stateChanged)
    Q_PROPERTY(QString prompt READ prompt NOTIFY stateChanged)
    Q_PROPERTY(QString unit READ unit NOTIFY stateChanged)
    Q_PROPERTY(QString category READ category NOTIFY stateChanged)
    Q_PROPERTY(int total READ total NOTIFY stateChanged)
    Q_PROPERTY(int hits READ hits NOTIFY stateChanged)
    Q_PROPERTY(int quoted READ quoted NOTIFY stateChanged)
    Q_PROPERTY(double medianWidthFactor READ medianWidthFactor NOTIFY stateChanged)
    // The round just played: { prompt, unit, category, bid, ask, bidText, askText, truth, truthText, quoted, hit,
    // points, explanation, side } (side is "inside", "above" or "below"; empty when not quoted).
    Q_PROPERTY(QVariantMap lastRound READ lastRound NOTIFY stateChanged)
    // Every round played, the same way.
    Q_PROPERTY(QVariantList history READ history NOTIFY stateChanged)

public:
    explicit FermiMarkets(QObject* parent = nullptr);

    bool shotClock() const { return shotClock_; }
    void setShotClock(bool on);
    int shotSeconds() const { return qp::kFermiShotSeconds; }
    int rounds() const { return qp::kFermiQuestions; }
    bool running() const { return game_.started() && !game_.finished(); }
    bool finished() const { return game_.finished(); }
    int round() const { return game_.round(); }
    QString prompt() const;
    QString unit() const;
    QString category() const;
    int total() const { return game_.total(); }
    int hits() const { return game_.hits(); }
    int quoted() const { return game_.quotedCount(); }
    double medianWidthFactor() const { return game_.medianWidthFactor(); }
    QVariantMap lastRound() const;
    QVariantList history() const;

    Q_INVOKABLE void start();
    // False (and nothing happens) unless 0 < bid <= ask.
    Q_INVOKABLE bool quote(double bid, double ask);
    Q_INVOKABLE void timeout();
    Q_INVOKABLE void reset();
    // A typed quantity ("2.5M", "40k"...) as a number, or undefined.
    Q_INVOKABLE QVariant parse(const QString& text) const;
    Q_INVOKABLE QString formatFull(double value) const;
    Q_INVOKABLE QString formatShort(double value) const;

signals:
    void shotClockChanged();
    void stateChanged();
    // After each quote or timeout.
    void revealed();
    // After the tenth round.
    void gameOver();

private:
    static QVariantMap toMap(const qp::FermiRound& r);
    void afterRound();

    qp::Random rng_;
    qp::FermiGame game_;
    bool shotClock_ = true;
};
