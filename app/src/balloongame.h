#pragma once

#include "quantcore/balloon.hpp"

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// The balloon risk game: ten balloons of four types, pump for points, bank before they pop.
class BalloonGame : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool hiddenOdds READ hiddenOdds WRITE setHiddenOdds NOTIFY hiddenOddsChanged)
    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(bool finished READ finished NOTIFY stateChanged)
    Q_PROPERTY(int balloonCount READ balloonCount CONSTANT)
    Q_PROPERTY(int index READ index NOTIFY stateChanged)
    Q_PROPERTY(int type READ type NOTIFY stateChanged)
    Q_PROPERTY(int pumps READ pumps NOTIFY stateChanged)
    Q_PROPERTY(int pot READ pot NOTIFY stateChanged)
    Q_PROPERTY(int score READ score NOTIFY stateChanged)
    // This game's types: [{ name, popChance, points, optimalPumps, optimalValue, seenPumps, seenPops }]
    // In hidden-odds mode popChance, optimalPumps and optimalValue are only filled in once the game is over.
    Q_PROPERTY(QVariantList types READ types NOTIFY stateChanged)
    // Finished balloons: [{ type, pumps, popped, points, optimalPumps, expected, optimalExpected }]
    Q_PROPERTY(QVariantList history READ history NOTIFY stateChanged)
    Q_PROPERTY(double optimalExpected READ optimalExpected NOTIFY stateChanged)
    Q_PROPERTY(double decisionExpected READ decisionExpected NOTIFY stateChanged)

public:
    explicit BalloonGame(QObject* parent = nullptr);

    bool hiddenOdds() const { return hiddenOdds_; }
    void setHiddenOdds(bool hidden);
    bool running() const { return round_.started() && !round_.finished(); }
    bool finished() const { return round_.finished(); }
    int balloonCount() const { return qp::BalloonRound::kBalloons; }
    int index() const { return round_.index(); }
    int type() const { return round_.currentType(); }
    int pumps() const { return round_.pumps(); }
    int pot() const { return round_.pot(); }
    int score() const { return round_.score(); }
    QVariantList types() const;
    QVariantList history() const;
    double optimalExpected() const { return round_.optimalExpected(); }
    double decisionExpected() const { return round_.decisionExpected(); }

    Q_INVOKABLE void start();
    Q_INVOKABLE void pump();
    Q_INVOKABLE void bank();
    Q_INVOKABLE void reset();

signals:
    void hiddenOddsChanged();
    void stateChanged();
    void inflated();
    void popped(int lost);
    void banked(int points);
    void gameOver();

private:
    void afterBalloon();

    qp::Random rng_;
    qp::BalloonRound round_;
    bool hiddenOdds_ = false;
};
