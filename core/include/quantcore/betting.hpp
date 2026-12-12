#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Edge & Sizing: a run of gambles to size with the Kelly criterion. Each offer is an event with a probability
// to work out (stated, or counted from dice, cards and urns) and a payout of `payout` to 1: a stake of 1 wins
// `payout` or is lost. Some offers have a positive edge, some a negative one.
struct BetOffer {
    std::string text;    // the event, e.g. "Roll two dice. You win if they add up to 9 or more."
    double p = 0.5;      // exact chance of winning
    double payout = 1.0; // b in "b to 1"
    std::string working; // how p is found, in plain words
    int tier = 1;        // 1 stated, 2 one-step counting, 3 compound events
    // What to simulate (see drawBetOutcome).
    int kind = 0;
    int a = 0;
    int b = 0;
};

// The payouts offers use.
const std::vector<double>& betPayouts();
// Odds as a person would say them: "even money", "3 to 1", "3 to 2", "4 to 5"...
std::string betPayoutText(double payout);

// A random offer of the given tier, with an edge of 2% to 20% either way. A favourable one has a Kelly fraction
// between 3% and 40%.
BetOffer generateBetOffer(Random& rng, int tier);
BetOffer generateBetOffer(Random& rng, int tier, bool favourable);
// The number of different events (kind 0 is a stated chance, with betTierOneWordings() wordings in `b`).
int betEventKindCount();
int betTierOneWordings();
// Plays the event out (rolls the dice, draws the cards) and says whether the bet won.
bool drawBetOutcome(const BetOffer& offer, Random& rng);

// Edge per unit staked: b·p − (1 − p).
double betEdge(double p, double payout);
// The Kelly fraction f* = edge / b, or 0 when the edge is not positive.
double kellyFraction(double p, double payout);
// Expected log growth of the bankroll when staking `fraction` of it: p·ln(1 + f·b) + (1 − p)·ln(1 − f).
double expectedLogGrowth(double p, double payout, double fraction);

struct BetRecord {
    BetOffer offer;
    double fraction = 0.0; // staked share of the bankroll; 0 = passed
    bool won = false;      // the outcome, drawn even on a pass
    double bankrollAfter = 0.0;
    double kellyAfter = 0.0; // a bankroll that always staked f* on the same outcomes
};

class BettingGame {
public:
    static constexpr int kRounds = 20;
    static constexpr double kMaxFraction = 0.5;
    static constexpr double kStartBankroll = 1000.0;

    void start(Random& rng);
    const BetOffer& offer() const { return offers_[static_cast<std::size_t>(round_)]; }
    // Stakes `fraction` of the bankroll (clamped to 0..kMaxFraction; 0 passes) and plays the offer out.
    BetRecord bet(double fraction, Random& rng);

    bool started() const { return !offers_.empty(); }
    bool finished() const { return started() && round_ >= kRounds; }
    int round() const { return round_; }
    double bankroll() const { return bankroll_; }
    double kellyBankroll() const { return kellyBankroll_; }
    // 100 × the expected log growth of your stakes over that of Kelly's, on the offers played so far.
    // 100 is perfect, 0 is passing everything; negative means stakes that shrink the bankroll on average.
    double efficiency() const;
    const std::vector<BetRecord>& history() const { return history_; }
    const std::vector<BetOffer>& offers() const { return offers_; }

    int passedGood() const; // favourable offers passed
    int tookBad() const;    // unfavourable offers taken
    int overbets() const;   // stakes more than twice Kelly

private:
    std::vector<BetOffer> offers_;
    std::vector<BetRecord> history_;
    int round_ = 0;
    double bankroll_ = kStartBankroll;
    double kellyBankroll_ = kStartBankroll;
};

} // namespace qp
