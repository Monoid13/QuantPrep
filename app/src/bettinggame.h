#pragma once

#include "quantcore/betting.hpp"

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Edge & Sizing: twenty gambles to size against a $1,000 bankroll, scored by how close the stakes come to
// the Kelly criterion.
class BettingGame : public QObject {
    Q_OBJECT
    QML_ELEMENT

    // A 20-second clock per offer; running out passes.
    Q_PROPERTY(bool shotClock READ shotClock WRITE setShotClock NOTIFY shotClockChanged)
    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(bool finished READ finished NOTIFY stateChanged)
    Q_PROPERTY(int round READ round NOTIFY stateChanged)
    Q_PROPERTY(int rounds READ rounds CONSTANT)
    Q_PROPERTY(int maxPercent READ maxPercent CONSTANT)
    Q_PROPERTY(double startBankroll READ startBankroll CONSTANT)
    Q_PROPERTY(double bankroll READ bankroll NOTIFY stateChanged)
    Q_PROPERTY(double kellyBankroll READ kellyBankroll NOTIFY stateChanged)
    Q_PROPERTY(QString offerText READ offerText NOTIFY stateChanged)
    Q_PROPERTY(double payout READ payout NOTIFY stateChanged)
    // "3 to 1", "even money"...
    Q_PROPERTY(QString payoutText READ payoutText NOTIFY stateChanged)
    Q_PROPERTY(double efficiency READ efficiency NOTIFY stateChanged)
    Q_PROPERTY(int passedGood READ passedGood NOTIFY stateChanged)
    Q_PROPERTY(int tookBad READ tookBad NOTIFY stateChanged)
    Q_PROPERTY(int overbets READ overbets NOTIFY stateChanged)
    // Played rounds: [{ text, p, payout, payoutText, kelly, fraction, won, change, working, ev, bankroll }]
    // (kelly and fraction are shares of the bankroll; ev is the edge per $1 staked; change is in dollars)
    Q_PROPERTY(QVariantList history READ history NOTIFY stateChanged)

public:
    explicit BettingGame(QObject* parent = nullptr);

    bool shotClock() const { return shotClock_; }
    void setShotClock(bool on);
    bool running() const { return game_.started() && !game_.finished(); }
    bool finished() const { return game_.finished(); }
    int round() const { return game_.round(); }
    int rounds() const { return qp::BettingGame::kRounds; }
    int maxPercent() const { return static_cast<int>(qp::BettingGame::kMaxFraction * 100); }
    double startBankroll() const { return qp::BettingGame::kStartBankroll; }
    double bankroll() const { return game_.bankroll(); }
    double kellyBankroll() const { return game_.kellyBankroll(); }
    QString offerText() const;
    double payout() const { return running() ? game_.offer().payout : 0.0; }
    QString payoutText() const;
    double efficiency() const { return game_.efficiency(); }
    int passedGood() const { return game_.passedGood(); }
    int tookBad() const { return game_.tookBad(); }
    int overbets() const { return game_.overbets(); }
    QVariantList history() const;

    Q_INVOKABLE void start();
    // Stakes a share of the bankroll (0 to 0.5); 0 passes.
    Q_INVOKABLE void bet(double fraction);
    Q_INVOKABLE void pass() { bet(0.0); }
    Q_INVOKABLE void reset();

signals:
    void shotClockChanged();
    void stateChanged();
    // After each round: whether the event happened and the change in the bankroll (0 on a pass).
    void settled(bool won, double change);
    void gameOver();

private:
    qp::Random rng_;
    qp::BettingGame game_;
    bool shotClock_ = true;
};
