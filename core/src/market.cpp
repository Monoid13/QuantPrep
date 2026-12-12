#include "quantcore/market.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace qp {

namespace {

const std::string kMinus = "\xE2\x88\x92"; // −

std::string rankName(int rank)
{
    switch (rank) {
    case 1: return "A";
    case 11: return "J";
    case 12: return "Q";
    case 13: return "K";
    default: return std::to_string(rank);
    }
}

} // namespace

void MarketGame::start(Random& rng)
{
    scenario_ = MarketScenario();
    values_.clear();
    const int kind = rng.uniformInt(0, 6);
    switch (kind) {
    case 0: {
        scenario_.kind = MarketScenario::Kind::Dice;
        scenario_.items = rng.uniformInt(6, 10);
        scenario_.title = "Sum of " + std::to_string(scenario_.items) + " dice";
        scenario_.description = std::to_string(scenario_.items) + " fair six-sided dice are rolled in secret. "
                                "One is revealed after each round.";
        scenario_.fairRule = "Fair = revealed dice + 3.5 for every hidden die.";
        scenario_.maxWidth = 3.0;
        scenario_.tick = 0.5;
        scenario_.noise = 1.0;
        for (int i = 0; i < scenario_.items; ++i)
            values_.push_back(rng.uniformInt(1, 6));
        break;
    }
    case 1: {
        scenario_.kind = MarketScenario::Kind::Cards;
        scenario_.items = rng.uniformInt(5, 8);
        scenario_.title = "Sum of " + std::to_string(scenario_.items) + " cards";
        scenario_.description = std::to_string(scenario_.items) + " cards are dealt face down from a shuffled 52-card deck. "
                                "Ace = 1, J = 11, Q = 12, K = 13. One is turned over after each round.";
        scenario_.fairRule = "Fair = revealed cards + hidden cards \xC3\x97 the average of the cards left in the deck "
                             "(a full deck adds up to 364, so 7 per card on average).";
        scenario_.maxWidth = 6.0;
        scenario_.tick = 0.5;
        scenario_.noise = 2.5;
        std::vector<int> deck;
        for (int v = 1; v <= 13; ++v)
            for (int s = 0; s < 4; ++s)
                deck.push_back(v);
        rng.shuffle(deck.begin(), deck.end());
        values_.assign(deck.begin(), deck.begin() + scenario_.items);
        break;
    }
    case 2: {
        static const std::vector<int> sizes = {4, 8, 10, 12, 20};
        scenario_.kind = MarketScenario::Kind::BigDice;
        scenario_.items = rng.uniformInt(6, 10);
        const int s = rng.pick(sizes);
        scenario_.sides = {s};
        scenario_.title = "Sum of " + std::to_string(scenario_.items) + " d" + std::to_string(s);
        scenario_.description = std::to_string(scenario_.items) + " fair " + std::to_string(s) + "-sided dice (faces 1 to "
                                + std::to_string(s) + ") are rolled in secret. One is revealed after each round.";
        scenario_.fairRule = "Fair = revealed dice + " + std::to_string(s / 2) + ".5 for every hidden die (the average face of a d"
                             + std::to_string(s) + ").";
        scenario_.maxWidth = s / 2.0;
        scenario_.tick = s <= 8 ? 0.5 : 1.0;
        scenario_.noise = std::sqrt((s * s - 1) / 12.0);
        for (int i = 0; i < scenario_.items; ++i)
            values_.push_back(rng.uniformInt(1, s));
        break;
    }
    case 3: {
        scenario_.kind = MarketScenario::Kind::MixedDice;
        scenario_.items = 8;
        scenario_.sides = {4, 4, 6, 6, 8, 8, 12, 12};
        rng.shuffle(scenario_.sides.begin(), scenario_.sides.end());
        std::string order;
        for (std::size_t i = 0; i < scenario_.sides.size(); ++i)
            order += (i ? ", d" : "d") + std::to_string(scenario_.sides[i]);
        scenario_.title = "Sum of 8 mixed dice";
        scenario_.description = "Two each of d4, d6, d8 and d12 are rolled in secret and revealed one a round, in this order: "
                                + order + ".";
        scenario_.fairRule = "Fair = revealed dice + the average of each hidden die: 2.5 for a d4, 3.5 for a d6, 4.5 for a d8, "
                             "6.5 for a d12.";
        scenario_.maxWidth = 5.0;
        scenario_.tick = 0.5;
        scenario_.noise = 2.0;
        for (int s : scenario_.sides)
            values_.push_back(rng.uniformInt(1, s));
        break;
    }
    case 4: {
        scenario_.kind = MarketScenario::Kind::Coins;
        scenario_.items = rng.uniformInt(8, 12);
        scenario_.title = std::to_string(scenario_.items) + " coins, 10 for each head";
        scenario_.description = std::to_string(scenario_.items) + " fair coins are tossed in secret; each head scores 10 and each "
                                "tail 0. One is revealed after each round.";
        scenario_.fairRule = "Fair = revealed coins + 5 for every hidden coin.";
        scenario_.maxWidth = 10.0;
        scenario_.tick = 1.0;
        scenario_.noise = 5.0;
        for (int i = 0; i < scenario_.items; ++i)
            values_.push_back(rng.chance(0.5) ? 10 : 0);
        break;
    }
    case 5: {
        scenario_.kind = MarketScenario::Kind::SignedCards;
        scenario_.items = rng.uniformInt(5, 8);
        scenario_.title = "Red minus black: " + std::to_string(scenario_.items) + " cards";
        scenario_.description = std::to_string(scenario_.items) + " cards are dealt face down from a shuffled deck. Red cards count "
                                "plus their rank, black cards minus (A = 1, J = 11, Q = 12, K = 13). One is turned over after each round.";
        scenario_.fairRule = "The whole deck adds up to 0, so the cards left average minus the revealed total spread over them: "
                             "fair = revealed + hidden cards \xC3\x97 that average.";
        // A card moves the total by about 8 either way, so the market is wider than for plain cards.
        scenario_.maxWidth = 12.0;
        scenario_.tick = 0.5;
        scenario_.noise = 5.0;
        std::vector<int> deck;
        for (int v = 1; v <= 13; ++v)
            for (int s = 0; s < 4; ++s)
                deck.push_back(s < 2 ? v : -v);
        rng.shuffle(deck.begin(), deck.end());
        values_.assign(deck.begin(), deck.begin() + scenario_.items);
        break;
    }
    default: {
        static const std::vector<int> sizes = {20, 50, 100};
        scenario_.kind = MarketScenario::Kind::Urn;
        scenario_.items = rng.uniformInt(5, 8);
        const int n = rng.pick(sizes);
        scenario_.urnSize = n;
        scenario_.title = "Sum of " + std::to_string(scenario_.items) + " balls numbered 1 to " + std::to_string(n);
        scenario_.description = "An urn holds balls numbered 1 to " + std::to_string(n) + ". " + std::to_string(scenario_.items)
                                + " are drawn without replacement in secret; one is shown after each round.";
        scenario_.fairRule = "Fair = revealed + hidden balls \xC3\x97 the average of the numbers still in the urn (all " + std::to_string(n)
                             + " add up to " + std::to_string(n * (n + 1) / 2) + ").";
        // A ball moves the total by about 0.29 n either way: the market is half the range wide.
        scenario_.maxWidth = n / 2.0;
        scenario_.tick = n == 20 ? 0.5 : 1.0;
        scenario_.noise = n / 5.0;
        std::vector<int> urn;
        for (int v = 1; v <= n; ++v)
            urn.push_back(v);
        rng.shuffle(urn.begin(), urn.end());
        values_.assign(urn.begin(), urn.begin() + scenario_.items);
        break;
    }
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
    switch (scenario_.kind) {
    case MarketScenario::Kind::Dice:
        return sum + 3.5 * hidden;
    case MarketScenario::Kind::Cards:
        // The hidden ones are drawn from what is left of the deck (total of a full deck: 364).
        return sum + (364.0 - sum) / (52 - known) * hidden;
    case MarketScenario::Kind::BigDice:
        return sum + (scenario_.sides[0] + 1) / 2.0 * hidden;
    case MarketScenario::Kind::MixedDice: {
        double rest = 0.0;
        for (int i = known; i < scenario_.items; ++i)
            rest += (scenario_.sides[static_cast<std::size_t>(i)] + 1) / 2.0;
        return sum + rest;
    }
    case MarketScenario::Kind::Coins:
        return sum + 5.0 * hidden;
    case MarketScenario::Kind::SignedCards:
        return sum + (0.0 - sum) / (52 - known) * hidden;
    case MarketScenario::Kind::Urn: {
        const int n = scenario_.urnSize;
        return sum + (n * (n + 1) / 2.0 - sum) / (n - known) * hidden;
    }
    }
    return sum;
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
    switch (scenario_.kind) {
    case MarketScenario::Kind::Cards:
        return rankName(value);
    case MarketScenario::Kind::SignedCards:
        return (value < 0 ? kMinus : std::string("+")) + rankName(std::abs(value));
    default:
        return std::to_string(value);
    }
}

std::string MarketGame::itemLabel(int index) const
{
    if (index < 0 || index >= static_cast<int>(values_.size()))
        return "";
    const int value = values_[static_cast<std::size_t>(index)];
    if (scenario_.kind == MarketScenario::Kind::MixedDice)
        return "d" + std::to_string(scenario_.sides[static_cast<std::size_t>(index)]) + ": " + std::to_string(value);
    return itemName(value);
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
    const double scale = scenario_.noise;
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
