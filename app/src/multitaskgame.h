#pragma once

#include "timedgame.h"

#include "quantcore/multitask.hpp"

#include <QElapsedTimer>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

// Split Focus: three minutes of equations to check while keeping gauges in their bands, with go/no-go
// letter alerts in the last minute.
class MultitaskGame : public TimedGame {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString equation READ equation NOTIFY frameChanged)
    // Share of the equation's answer time used up, 0..1.
    Q_PROPERTY(double equationAge READ equationAge NOTIFY frameChanged)
    // [{ value, low, high, out }], all in 0..1
    Q_PROPERTY(QVariantList gauges READ gauges NOTIFY frameChanged)
    Q_PROPERTY(bool alertVisible READ alertVisible NOTIFY frameChanged)
    Q_PROPERTY(QString alertLetter READ alertLetter NOTIFY frameChanged)
    Q_PROPERTY(QString targetLetter READ targetLetter NOTIFY frameChanged)
    Q_PROPERTY(int level READ level NOTIFY frameChanged)
    Q_PROPERTY(int score READ score NOTIFY frameChanged)
    // { mathCorrect, mathWrong, mathMissed, mathSeconds, inBandPct, reactionSeconds, gaugeFixes, wastedTaps,
    //   alertHits, alertFalse, alertMiss }
    Q_PROPERTY(QVariantMap results READ results NOTIFY frameChanged)
    // Per 15 seconds: [{ mathPoints, gaugePenalty, alertPoints }]
    Q_PROPERTY(QVariantList buckets READ buckets NOTIFY frameChanged)

public:
    explicit MultitaskGame(QObject* parent = nullptr);

    QString equation() const;
    double equationAge() const;
    QVariantList gauges() const;
    bool alertVisible() const { return sim_.alertVisible(); }
    QString alertLetter() const { return QString(QChar::fromLatin1(sim_.alertLetter())); }
    QString targetLetter() const { return QString(QChar::fromLatin1(sim_.targetLetter())); }
    int level() const { return sim_.started() ? sim_.level() : 1; }
    int score() const;
    QVariantMap results() const;
    QVariantList buckets() const;

    Q_INVOKABLE void start();
    Q_INVOKABLE void answer(bool saysTrue);
    Q_INVOKABLE void tapGauge(int index);
    Q_INVOKABLE void tapAlert();

signals:
    void frameChanged();
    void mathAnswered(bool correct);
    void gaugeTapped(int index, bool useful);
    void alertAnswered(bool hit);

private:
    void frame();
    void onGameOver() override;

    qp::MultitaskSim sim_;
    QTimer frame_;
    QElapsedTimer sinceFrame_;
};
