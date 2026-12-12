#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// A risk game in the style of trading-firm assessments: inflate balloons for points, bank
// before they pop. A balloon starts at size 0; each pump adds 1 to its size (its points) and pops
// it with a fixed chance; a popped balloon loses everything.
//
// With a constant pop chance p, one more pump on a pot of k pumps gains one pump's points
// with probability 1 - p and loses k pumps' with probability p, so it pays while k < (1 - p) / p.
// Equivalently, stopping after n pumps is worth points * n * (1 - p)^n, maximised at
// n near -1 / ln(1 - p).
struct BalloonType {
    std::string name;
    double popChance = 0.1; // per pump
    int pointsPerPump = 1;
};

// Green, blue, yellow and red. Every pump adds one point. The pop chances
// here are placeholders: each game draws new ones (see BalloonRound::start).
const std::vector<BalloonType>& standardBalloonTypes();

// Every game, each colour's pop chance per pump falls in its own 10-point band within this range:
// one colour in 10-20%, one in 20-30%, one in 30-40% and one in 40-50%, shuffled between colours.
constexpr double kBalloonMinPopChance = 0.10;
constexpr double kBalloonMaxPopChance = 0.50;
constexpr int kBalloonBandWidth = 10; // percentage points

// Expected points of a plan to pump `pumps` times then bank.
double balloonExpectedValue(double popChance, int pointsPerPump, int pumps);
// The number of pumps that maximises the expected points (the smallest one on a tie).
int balloonOptimalPumps(double popChance);

struct BalloonRecord {
    int type = 0;
    int pumps = 0;      // pumps attempted, including the one that popped it
    bool popped = false;
    int points = 0;     // points banked (0 when popped)
};

enum class PumpResult { Inflated, Popped, Ignored };

class BalloonRound {
public:
    static constexpr int kBalloons = 10;

    // Gives each colour a pop chance in a different band (10-20%, 20-30%, 30-40%, 40-50%), with the
    // bands shuffled between colours, so any colour can be the safest. With hidden odds they stay secret until the end and must be estimated from the
    // pops seen along the way.
    void start(Random& rng, bool hiddenOdds);

    PumpResult pump(Random& rng);
    // Banks the current pot and moves to the next balloon. Returns the points banked.
    int bank();

    bool started() const { return !sequence_.empty(); }
    bool finished() const { return started() && index_ >= kBalloons; }
    bool hiddenOdds() const { return hiddenOdds_; }
    int index() const { return index_; }
    int currentType() const;
    int pumps() const { return pumps_; }
    int pot() const;
    int score() const { return score_; }

    // This game's balloon types (with the pop chances actually used).
    const std::vector<BalloonType>& types() const { return types_; }
    const std::vector<int>& sequence() const { return sequence_; }
    const std::vector<BalloonRecord>& history() const { return history_; }

    // Expected score of the optimal plan over this game's balloons, knowing the true odds.
    double optimalExpected() const;
    // Expected score of the plans you showed: each balloon valued as a plan to stop after the
    // pumps you made (for a popped balloon, the pump that popped it).
    double decisionExpected() const;

private:
    void finishBalloon(bool popped);

    std::vector<BalloonType> types_;
    std::vector<int> sequence_;
    std::vector<BalloonRecord> history_;
    bool hiddenOdds_ = false;
    int index_ = 0;
    int pumps_ = 0;
    int score_ = 0;
};

} // namespace qp
