#pragma once

#include "quantcore/market.hpp"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// The market-making game: quote a bid and an ask on a hidden total, round by round.
class MarketMaker : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(bool finished READ finished NOTIFY stateChanged)
    Q_PROPERTY(QString title READ title NOTIFY stateChanged)
    Q_PROPERTY(QString description READ description NOTIFY stateChanged)
    // How fair value is worked out for this game, for the results.
    Q_PROPERTY(QString fairRule READ fairRule NOTIFY stateChanged)
    Q_PROPERTY(bool cards READ cards NOTIFY stateChanged)
    Q_PROPERTY(double maxWidth READ maxWidth NOTIFY stateChanged)
    Q_PROPERTY(double tick READ tick NOTIFY stateChanged)
    Q_PROPERTY(int items READ items NOTIFY stateChanged)
    Q_PROPERTY(int round READ round NOTIFY stateChanged)
    // Revealed items as text ("4", "K", ...)
    Q_PROPERTY(QStringList revealed READ revealed NOTIFY stateChanged)
    Q_PROPERTY(int position READ position NOTIFY stateChanged)
    Q_PROPERTY(double cash READ cash NOTIFY stateChanged)
    Q_PROPERTY(double fairValue READ fairValue NOTIFY stateChanged)
    Q_PROPERTY(double trueValue READ trueValue NOTIFY stateChanged)
    Q_PROPERTY(double finalPnl READ finalPnl NOTIFY stateChanged)
    // Rounds so far: [{ bid, ask, fair, revealed, trades: [{ who, quantity, price }], net }]
    Q_PROPERTY(QVariantList history READ history NOTIFY stateChanged)
    // Starting point for the first quote: near, but not at, the fair value.
    Q_PROPERTY(double suggestedMid READ suggestedMid NOTIFY stateChanged)

public:
    explicit MarketMaker(QObject* parent = nullptr);

    bool running() const { return game_.started() && !game_.finished(); }
    bool finished() const { return game_.finished(); }
    QString title() const { return QString::fromStdString(game_.scenario().title); }
    QString description() const { return QString::fromStdString(game_.scenario().description); }
    bool cards() const
    {
        return game_.scenario().kind == qp::MarketScenario::Kind::Cards || game_.scenario().kind == qp::MarketScenario::Kind::SignedCards;
    }
    QString fairRule() const { return QString::fromStdString(game_.scenario().fairRule); }
    double maxWidth() const { return game_.scenario().maxWidth; }
    double tick() const { return game_.scenario().tick; }
    int items() const { return game_.scenario().items; }
    int round() const { return game_.round(); }
    QStringList revealed() const;
    int position() const { return game_.position(); }
    double cash() const { return game_.cash(); }
    double fairValue() const { return game_.fairValue(); }
    double trueValue() const { return game_.trueValue(); }
    double finalPnl() const { return game_.finished() ? game_.finalPnl() : 0.0; }
    QVariantList history() const;
    double suggestedMid() const { return suggestedMid_; }

    Q_INVOKABLE void start();
    // Returns false if the quote is not allowed (too wide, crossed).
    Q_INVOKABLE bool quote(double bid, double ask);
    Q_INVOKABLE void reset();

signals:
    void stateChanged();
    void roundPlayed();
    void gameOver();

private:
    qp::Random rng_;
    qp::MarketGame game_;
    double suggestedMid_ = 0.0;
};
