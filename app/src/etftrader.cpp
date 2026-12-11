#include "etftrader.h"

#include <QSettings>
#include <QVariantMap>

#include <cstdlib>

EtfTrader::EtfTrader(QObject* parent)
    : TimedGame(parent)
{
    setDurationSeconds(120);
    showBasket_ = QSettings().value(QStringLiteral("etf/showBasket"), false).toBool();
    market_.setInterval(250);
    connect(&market_, &QTimer::timeout, this, &EtfTrader::step);
    // Leaving mid-session (reset) stops the market too.
    connect(this, &TimedGame::runningChanged, this, [this] {
        if (!running())
            market_.stop();
    });
    qp::Random seed;
    sim_.start(seed);
}

void EtfTrader::setShowBasket(bool show)
{
    if (show == showBasket_)
        return;
    showBasket_ = show;
    QSettings().setValue(QStringLiteral("etf/showBasket"), show);
    emit showBasketChanged();
}

QVariantList EtfTrader::instruments() const
{
    QVariantList list;
    for (int i = 0; i < qp::EtfSim::kInstruments; ++i) {
        const auto q = sim_.quote(i);
        list << QVariantMap{
            {QStringLiteral("name"), QString::fromStdString(sim_.name(i))},
            {QStringLiteral("bid"), q.bid / 100.0},
            {QStringLiteral("ask"), q.ask / 100.0},
            {QStringLiteral("position"), sim_.position(i)},
            {QStringLiteral("delta"), i < qp::EtfSim::kStocks ? sim_.delta(i) : 0},
            {QStringLiteral("etf"), i == qp::EtfSim::kEtf},
        };
    }
    return list;
}

int EtfTrader::grossDelta() const
{
    int total = 0;
    for (int i = 0; i < qp::EtfSim::kStocks; ++i)
        total += std::abs(sim_.delta(i));
    return total;
}

void EtfTrader::start()
{
    sim_.start(rng_);
    history_.clear();
    history_ << 0.0;
    finalPnl_.reset();
    beginClock();
    market_.start();
    emit marketChanged();
}

bool EtfTrader::trade(int instrument, bool buy)
{
    if (!running())
        return false;
    if (!sim_.trade(instrument, buy)) {
        emit rejected(QStringLiteral("Position limit is %1 lots").arg(qp::EtfSim::kPositionLimit));
        return false;
    }
    emit marketChanged();
    return true;
}

void EtfTrader::step()
{
    sim_.tick(rng_);
    if (sim_.ticks() % 4 == 0)
        history_ << sim_.pnlIfClosed();
    emit marketChanged();
}

void EtfTrader::onGameOver()
{
    market_.stop();
    // Everything still open is closed at the market.
    finalPnl_ = sim_.pnlIfClosed();
    history_ << *finalPnl_;
    emit marketChanged();
}
