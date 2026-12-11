#include "marketmaker.h"

#include <cmath>

MarketMaker::MarketMaker(QObject* parent)
    : QObject(parent)
{
}

QStringList MarketMaker::revealed() const
{
    QStringList list;
    for (int v : game_.revealed())
        list << QString::fromStdString(game_.itemName(v));
    return list;
}

QVariantList MarketMaker::history() const
{
    QVariantList list;
    for (const qp::MarketRound& r : game_.history()) {
        QVariantList trades;
        int net = 0;
        for (const qp::MarketTrade& t : r.trades) {
            trades << QVariantMap{
                {QStringLiteral("who"), QString::fromStdString(t.who)},
                {QStringLiteral("quantity"), t.quantity},
                {QStringLiteral("price"), t.price},
            };
            net += t.quantity;
        }
        list << QVariantMap{
            {QStringLiteral("bid"), r.bid},
            {QStringLiteral("ask"), r.ask},
            {QStringLiteral("fair"), r.fair},
            {QStringLiteral("revealed"), QString::fromStdString(game_.itemName(r.revealed))},
            {QStringLiteral("trades"), trades},
            {QStringLiteral("net"), net},
        };
    }
    return list;
}

void MarketMaker::start()
{
    game_.start(rng_);
    // Round the fair value to the tick and nudge it, so the starting quote doesn't give the answer away.
    const double t = game_.scenario().tick;
    suggestedMid_ = std::round((game_.fairValue() + rng_.uniformInt(-8, 8) * t) / t) * t;
    emit stateChanged();
}

bool MarketMaker::quote(double bid, double ask)
{
    if (!game_.quote(rng_, bid, ask))
        return false;
    emit stateChanged();
    emit roundPlayed();
    if (game_.finished())
        emit gameOver();
    return true;
}

void MarketMaker::reset()
{
    game_ = qp::MarketGame();
    emit stateChanged();
}
