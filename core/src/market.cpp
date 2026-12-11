#include "quantcore/market.hpp"

#include <algorithm>
#include <cmath>

namespace qp {

void MarketGame::start(Random& rng)
{
    scenario_ = MarketScenario();
    values_.clear();
    if (rng.chance(0.5)) {
        scenario_.kind = MarketScenario::Kind::Dice;
        scenario_.items = rng.uniformInt(6, 10);
        scenario_.title = "Sum of " + std::to_string(scenario_.items) + " dice";
        scenario_.description = std::to_string(scenario_.items) + " fair six-sided dice are rolled in secret. "
                                "One is revealed after each round.";
        scenario_.maxWidth = 3.0;
        scenario_.tick = 0.5;
        for (int i = 0; i < scenario_.items; ++i)
            values_.push_back(rng.uniformInt(1, 6));
    } else {
        scenario_.kind = MarketScenario::Kind::Cards;
        scenario_.items = rng.uniformInt(5, 8);
        scenario_.title = "Sum of " + std::to_string(scenario_.items) + " cards";
        scenario_.description = std::to_string(scenario_.items) + " cards are dealt face down from a shuffled 52-card deck. "
                                "Ace = 1, J = 11, Q = 12, K = 13. One is turned over after each round.";
        scenario_.maxWidth = 6.0;
        scenario_.tick = 0.5;
        std::vector<int> deck;
        for (int v = 1; v <= 13; ++v)
            for (int s = 0; s < 4; ++s)
                deck.push_back(v);
        rng.shuffle(deck.begin(), deck.end());
        values_.assign(deck.begin(), deck.begin() + scenario_.items);
    }
    revealedCount_ = 0;
    position_ = 0;
    cash_ = 0.0;
    history_.clear();
}

std::vector<int> MarketGame::revealed() const
{
    return std::vector<int>(values_.begin(), values_.begin() + std::min<int>(revealedCount_, static_cast<int>(values_.size())));
}

double MarketGame::fairWith(int known) const
{
    double sum = 0.0;
    for (int i = 0; i < known; ++i)
        sum += values_[static_cast<std::size_t>(i)];
    const int hidden = scenario_.items - known;
    if (scenario_.kind == MarketScenario::Kind::Dice)
        return sum + 3.5 * hidden;
    // Cards: the hidden ones are drawn from what is left of the deck (total of a full deck: 364).
    const double remainingMean = (364.0 - sum) / (52 - known);
    return sum + remainingMean * hidden;
}

double MarketGame::fairValue() const
{
    return started() ? fairWith(revealedCount_) : 0.0;
}

double MarketGame::trueValue() const
{
    double sum = 0.0;
    for (int v : values_)
        sum += v;
    return sum;
}

std::string MarketGame::itemName(int value) const
{
    if (scenario_.kind == MarketScenario::Kind::Dice)
        return std::to_string(value);
    switch (value) {
    case 1: return "A";
    case 11: return "J";
    case 12: return "Q";
    case 13: return "K";
    default: return std::to_string(value);
    }
}

bool MarketGame::quote(Random& rng, double bid, double ask)
{
    if (!started() || finished())
        return false;
    const double width = ask - bid;
    if (width < scenario_.tick - 1e-9 || width > scenario_.maxWidth + 1e-9)
        return false;

    MarketRound r;
    r.bid = bid;
    r.ask = ask;
    r.fair = fairValue();

    auto trade = [&](const std::string& who, int qty, double price) {
        position_ += qty;
        cash_ -= qty * price;
        r.trades.push_back({who, qty, price});
    };

    // The sharp trader knows the next item, plus a little noise.
    const double scale = scenario_.kind == MarketScenario::Kind::Dice ? 1.0 : 2.5;
    // They do not show up every round.
    const double sharpView = fairWith(revealedCount_ + 1) + rng.normal(0.0, scale);
    const bool sharpHere = rng.chance(0.6);
    if (sharpHere && sharpView > ask)
        trade("Sharp", -(sharpView - ask > 2 * scale ? 2 : 1), ask); // they buy: you sell at your ask
    else if (sharpHere && sharpView < bid)
        trade("Sharp", (bid - sharpView > 2 * scale ? 2 : 1), bid);

    // Customers trade at random, and less often the wider you quote.
    const double relativeWidth = (width - scenario_.tick) / scenario_.maxWidth;
    const double chance = 0.85 * std::exp(-3.0 * relativeWidth);
    for (int c = 0; c < 3; ++c) {
        if (!rng.chance(chance))
            continue;
        const int lots = rng.uniformInt(1, 3);
        if (rng.chance(0.5))
            trade("Customer", -lots, ask);
        else
            trade("Customer", lots, bid);
    }

    r.revealed = values_[static_cast<std::size_t>(revealedCount_)];
    ++revealedCount_;
    history_.push_back(r);
    return true;
}

} // namespace qp
