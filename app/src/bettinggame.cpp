#include "bettinggame.h"

#include <QSettings>
#include <QVariantMap>

BettingGame::BettingGame(QObject* parent)
    : QObject(parent)
{
    shotClock_ = QSettings().value(QStringLiteral("betting/shotClock"), true).toBool();
}

void BettingGame::setShotClock(bool on)
{
    if (on == shotClock_)
        return;
    shotClock_ = on;
    QSettings().setValue(QStringLiteral("betting/shotClock"), on);
    emit shotClockChanged();
}

QString BettingGame::offerText() const
{
    return running() ? QString::fromStdString(game_.offer().text) : QString();
}

QString BettingGame::payoutText() const
{
    return running() ? QString::fromStdString(qp::betPayoutText(game_.offer().payout)) : QString();
}

QVariantList BettingGame::history() const
{
    QVariantList list;
    double before = qp::BettingGame::kStartBankroll;
    for (const qp::BetRecord& r : game_.history()) {
        const qp::BetOffer& o = r.offer;
        QVariantMap m;
        m[QStringLiteral("text")] = QString::fromStdString(o.text);
        m[QStringLiteral("p")] = o.p;
        m[QStringLiteral("payout")] = o.payout;
        m[QStringLiteral("payoutText")] = QString::fromStdString(qp::betPayoutText(o.payout));
        m[QStringLiteral("kelly")] = qp::kellyFraction(o.p, o.payout);
        m[QStringLiteral("fraction")] = r.fraction;
        m[QStringLiteral("won")] = r.won;
        m[QStringLiteral("change")] = r.bankrollAfter - before;
        m[QStringLiteral("working")] = QString::fromStdString(o.working);
        m[QStringLiteral("ev")] = qp::betEdge(o.p, o.payout);
        m[QStringLiteral("bankroll")] = r.bankrollAfter;
        list << m;
        before = r.bankrollAfter;
    }
    return list;
}

void BettingGame::start()
{
    game_.start(rng_);
    emit stateChanged();
}

void BettingGame::bet(double fraction)
{
    if (!running())
        return;
    const double before = game_.bankroll();
    const qp::BetRecord r = game_.bet(fraction, rng_);
    emit stateChanged();
    emit settled(r.won, r.bankrollAfter - before);
    if (game_.finished())
        emit gameOver();
}

void BettingGame::reset()
{
    game_ = qp::BettingGame();
    emit stateChanged();
}
