#pragma once

#include "quantcore/random.hpp"

#include <array>
#include <string>
#include <vector>

namespace qp {

// A trading simulation: three stocks and an ETF holding one share of each. The stocks move, sometimes
// sharply; the ETF's market maker is slow to follow, so for a moment the ETF can be bought below
// (or sold above) the stocks it holds. Buy the cheap side, sell the dear side, stay hedged.
// Prices are whole cents. A lot is 100 shares, so a one-cent edge on one lot is $1.
class EtfSim {
public:
    static constexpr int kStocks = 3;
    static constexpr int kInstruments = kStocks + 1; // index 3 is the ETF
    static constexpr int kEtf = kStocks;
    static constexpr int kPositionLimit = 10;

    struct Quote {
        int bid = 0;
        int ask = 0;
        int mid2() const { return bid + ask; } // twice the mid, kept whole
    };

    void start(Random& rng);
    // Advances the market by one step (a quarter of a second in the app).
    void tick(Random& rng);
    // Trades one lot at the market: buy at the ask or sell at the bid. Returns false if it would break
    // the position limit.
    bool trade(int instrument, bool buy);

    const std::string& name(int instrument) const { return names_[static_cast<std::size_t>(instrument)]; }
    Quote quote(int instrument) const;
    // Best prices for buying or selling the three stocks together.
    Quote basket() const;
    int position(int instrument) const { return positions_[static_cast<std::size_t>(instrument)]; }
    // Exposure to each stock: its own position plus the ETF position.
    int delta(int stock) const { return positions_[static_cast<std::size_t>(stock)] + positions_[kEtf]; }
    long long cashCents() const { return cash_; }
    // P&L in dollars per lot: marked at mid, or if everything were closed at the market now.
    double pnlAtMid() const;
    double pnlIfClosed() const;
    int trades() const { return trades_; }
    int ticks() const { return ticks_; }

private:
    std::array<std::string, kInstruments> names_{};
    std::array<int, kStocks> mids_{};      // stock mids in cents
    std::array<int, kStocks> halfSpread_{};
    int etfMid2_ = 0;                      // ETF mid ×2 (can be half a cent)
    int etfOffset_ = 0;                    // temporary mispricing in cents
    std::array<int, kInstruments> positions_{};
    long long cash_ = 0;                   // cents per share traded, i.e. dollars per lot
    int trades_ = 0;
    int ticks_ = 0;
};

} // namespace qp
