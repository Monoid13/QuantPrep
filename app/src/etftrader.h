#pragma once

#include "timedgame.h"

#include "quantcore/etfsim.hpp"

#include <QTimer>
#include <QVariantList>

#include <optional>

// ETF arbitrage simulation: two minutes of live quotes on three stocks and an ETF of all three.
class EtfTrader : public TimedGame {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool showBasket READ showBasket WRITE setShowBasket NOTIFY showBasketChanged)
    // [{ name, bid, ask, position, delta }] for the three stocks then the ETF (delta only for stocks).
    // Prices are in dollars.
    Q_PROPERTY(QVariantList instruments READ instruments NOTIFY marketChanged)
    Q_PROPERTY(double basketBid READ basketBid NOTIFY marketChanged)
    Q_PROPERTY(double basketAsk READ basketAsk NOTIFY marketChanged)
    Q_PROPERTY(double pnl READ pnl NOTIFY marketChanged)
    Q_PROPERTY(double pnlIfClosed READ pnlIfClosed NOTIFY marketChanged)
    Q_PROPERTY(int trades READ trades NOTIFY marketChanged)
    Q_PROPERTY(int grossDelta READ grossDelta NOTIFY marketChanged)
    // P&L if closed, once a second, for the results chart.
    Q_PROPERTY(QVariantList pnlHistory READ pnlHistory NOTIFY marketChanged)
    Q_PROPERTY(int positionLimit READ positionLimit CONSTANT)

public:
    explicit EtfTrader(QObject* parent = nullptr);

    bool showBasket() const { return showBasket_; }
    void setShowBasket(bool show);
    QVariantList instruments() const;
    double basketBid() const { return sim_.basket().bid / 100.0; }
    double basketAsk() const { return sim_.basket().ask / 100.0; }
    double pnl() const { return sim_.pnlAtMid(); }
    double pnlIfClosed() const { return finalPnl_ ? *finalPnl_ : sim_.pnlIfClosed(); }
    int trades() const { return sim_.trades(); }
    int grossDelta() const;
    QVariantList pnlHistory() const { return history_; }
    int positionLimit() const { return qp::EtfSim::kPositionLimit; }

    Q_INVOKABLE void start();
    Q_INVOKABLE bool trade(int instrument, bool buy);

signals:
    void showBasketChanged();
    void marketChanged();
    void rejected(const QString& reason);

private:
    void step();
    void onGameOver() override;

    qp::EtfSim sim_;
    QTimer market_;
    QVariantList history_;
    std::optional<double> finalPnl_;
    bool showBasket_ = false;
};
