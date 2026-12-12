#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// A market-making game in the style of trading interviews. The target is the sum of some hidden
// items (dice, cards, coins or numbered balls), revealed one per round. Each round you quote a bid and an ask no wider
// than the maximum width; then counterparties trade with you:
//  - a sharp trader who already knows the next item, turns up most rounds and trades when your
//    quote is off;
//  - customers who trade at random, more often when your spread is tight.
// At the end your position settles at the true sum.
struct MarketScenario {
    // Dice: six-sided. BigDice: n dice of one size (sides[0]). MixedDice: d4, d6, d8 and d12 in a shuffled order
    // (sides per item). Coins: 10 for heads, 0 for tails. SignedCards: red cards +rank, black -rank. Urn: balls
    // numbered 1 to urnSize, drawn without replacement.
    enum class Kind { Dice, Cards, BigDice, MixedDice, Coins, SignedCards, Urn };
    Kind kind = Kind::Dice;
    int items = 8;
    std::string title;       // "Sum of 8 dice"
    std::string description; // rules for the target
    std::string fairRule;    // how fair value is worked out, for the results
    double maxWidth = 3.0;
    double tick = 0.5;
    double noise = 1.0;      // the sharp trader's error (standard deviation)
    std::vector<int> sides;  // dice sizes: one for BigDice, one per item for MixedDice
    int urnSize = 0;
};

struct MarketTrade {
    std::string who;  // "Sharp" or "Customer"
    int quantity = 0; // positive: you bought; negative: you sold
    double price = 0.0;
};

struct MarketRound {
    double bid = 0.0;
    double ask = 0.0;
    double fair = 0.0; // fair value given what was revealed before the round
    std::vector<MarketTrade> trades;
    int revealed = 0;  // the item revealed after the round
};

class MarketGame {
public:
    void start(Random& rng);
    // Quotes for the current round; the counterparties act and the next item is revealed.
    // Returns false (doing nothing) for an invalid quote or when the game is over.
    bool quote(Random& rng, double bid, double ask);

    bool started() const { return !values_.empty(); }
    bool finished() const { return started() && revealedCount_ >= scenario_.items; }
    const MarketScenario& scenario() const { return scenario_; }
    int round() const { return revealedCount_; }
    std::vector<int> revealed() const;
    int position() const { return position_; }
    double cash() const { return cash_; }
    // Fair value given what has been revealed so far.
    double fairValue() const;
    double trueValue() const;
    // Your P&L if the position settled at `value`.
    double pnlAt(double value) const { return cash_ + position_ * value; }
    double finalPnl() const { return pnlAt(trueValue()); }
    const std::vector<MarketRound>& history() const { return history_; }
    std::string itemName(int value) const;
    // The label of item `index` as revealed: "4", "Q", "d8: 5", "+Q", "-7" (with a real minus sign).
    std::string itemLabel(int index) const;

private:
    double fairWith(int known) const;

    MarketScenario scenario_;
    std::vector<int> values_;
    int revealedCount_ = 0;
    int position_ = 0;
    double cash_ = 0.0;
    std::vector<MarketRound> history_;
};

} // namespace qp
