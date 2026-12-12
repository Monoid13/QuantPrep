#include "quantcore/balloon.hpp"

#include <algorithm>
#include <cmath>

namespace qp {

const std::vector<BalloonType>& standardBalloonTypes()
{
    static const std::vector<BalloonType> types = {
        {"Green", 0.15, 1},
        {"Blue", 0.25, 1},
        {"Yellow", 0.35, 1},
        {"Red", 0.45, 1},
    };
    return types;
}

double balloonExpectedValue(double popChance, int pointsPerPump, int pumps)
{
    if (pumps <= 0)
        return 0.0;
    return static_cast<double>(pointsPerPump) * pumps * std::pow(1.0 - popChance, pumps);
}

int balloonOptimalPumps(double popChance)
{
    if (popChance <= 0.0)
        return 1000; // never pops: no finite optimum, cap it
    if (popChance >= 1.0)
        return 0;
    // n (1 - p)^n rises while n < (1 - p) / p, so the optimum is that bound rounded down or up.
    const int lo = std::max(1, static_cast<int>(std::floor((1.0 - popChance) / popChance)));
    return balloonExpectedValue(popChance, 1, lo + 1) > balloonExpectedValue(popChance, 1, lo) + 1e-12 ? lo + 1 : lo;
}

void BalloonRound::start(Random& rng, bool hiddenOdds)
{
    hiddenOdds_ = hiddenOdds;
    types_ = standardBalloonTypes();
    // One colour in each band (10-20%, 20-30%, 30-40%, 40-50%), with the bands shuffled between
    // the colours each game, so the odds are always spread out but no colour is reliably safer.
    // Whole percentages, so the odds read cleanly when revealed.
    std::vector<int> bands(types_.size());
    for (std::size_t i = 0; i < bands.size(); ++i)
        bands[i] = static_cast<int>(i);
    rng.shuffle(bands.begin(), bands.end());
    for (std::size_t i = 0; i < types_.size(); ++i) {
        const int lo = static_cast<int>(kBalloonMinPopChance * 100) + bands[i] * kBalloonBandWidth;
        types_[i].popChance = rng.uniformInt(lo, lo + kBalloonBandWidth) / 100.0;
    }
    sequence_.clear();
    for (int i = 0; i < kBalloons; ++i)
        sequence_.push_back(rng.uniformInt(0, static_cast<int>(types_.size()) - 1));
    history_.clear();
    index_ = 0;
    pumps_ = 0;
    score_ = 0;
}

int BalloonRound::currentType() const
{
    if (!started())
        return 0;
    return sequence_[static_cast<std::size_t>(std::min(index_, kBalloons - 1))];
}

int BalloonRound::pot() const
{
    if (!started() || finished())
        return 0;
    return pumps_ * types_[static_cast<std::size_t>(currentType())].pointsPerPump;
}

PumpResult BalloonRound::pump(Random& rng)
{
    if (!started() || finished())
        return PumpResult::Ignored;
    ++pumps_;
    if (rng.chance(types_[static_cast<std::size_t>(currentType())].popChance)) {
        finishBalloon(true);
        return PumpResult::Popped;
    }
    return PumpResult::Inflated;
}

int BalloonRound::bank()
{
    if (!started() || finished())
        return 0;
    const int points = pot();
    finishBalloon(false);
    return points;
}

void BalloonRound::finishBalloon(bool popped)
{
    BalloonRecord record;
    record.type = currentType();
    record.pumps = pumps_;
    record.popped = popped;
    record.points = popped ? 0 : pot();
    score_ += record.points;
    history_.push_back(record);
    ++index_;
    pumps_ = 0;
}

double BalloonRound::optimalExpected() const
{
    double total = 0.0;
    for (int type : sequence_) {
        const BalloonType& t = types_[static_cast<std::size_t>(type)];
        total += balloonExpectedValue(t.popChance, t.pointsPerPump, balloonOptimalPumps(t.popChance));
    }
    return total;
}

double BalloonRound::decisionExpected() const
{
    double total = 0.0;
    for (const BalloonRecord& r : history_) {
        const BalloonType& t = types_[static_cast<std::size_t>(r.type)];
        total += balloonExpectedValue(t.popChance, t.pointsPerPump, r.pumps);
    }
    return total;
}

} // namespace qp
