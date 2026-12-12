#include "quantcore/multitask.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace qp {

namespace {

const std::string kMinus = "\xE2\x88\x92"; // −
const std::string kTimes = "\xC3\x97";     // ×
const std::string kLetters = "AEHKMRSTXZ";

int evaluate(int a, char op, int b)
{
    switch (op) {
    case '-': return a - b;
    case '*': return a * b;
    default: return a + b;
    }
}

// Gauge behaviour per level (index 0 = level 1). Tended at once, a gauge leaves its band about every 11 s at
// level 1, 8 s at level 2 and 5 to 6 s at level 3: across three gauges that is a tap every 2 s or so on top of
// the equations and alerts. (Faster drift made level 3 almost one tap a second, which leaves no time for the
// other tasks.)
constexpr double kBandHalfWidth[3] = {0.2, 0.18, 0.17};
constexpr double kVelocityNoise[3] = {0.08, 0.09, 0.10};
constexpr double kJumpRate = 0.05; // per second per gauge, level 3 only

} // namespace

MtEquation generateMtEquation(Random& rng, int level, double now)
{
    MtEquation e;
    e.shownAt = now;
    if (level <= 1) {
        e.op = rng.chance(0.5) ? '+' : '-';
        e.a = rng.uniformInt(2, 60);
        e.b = e.op == '+' ? rng.uniformInt(2, 40) : rng.uniformInt(1, e.a);
    } else if (level == 2) {
        if (rng.chance(0.5)) {
            e.op = '+';
            e.a = rng.uniformInt(10, 99);
            e.b = rng.uniformInt(10, 99);
        } else {
            e.op = '*';
            e.a = rng.uniformInt(2, 12);
            e.b = rng.uniformInt(2, 12);
        }
    } else if (rng.chance(0.6)) {
        e.op = '*';
        e.a = rng.uniformInt(11, 99);
        e.b = rng.uniformInt(2, 9);
    } else {
        e.op = rng.chance(0.5) ? '+' : '-';
        e.a = rng.uniformInt(20, 99);
        e.b = rng.uniformInt(10, 99);
        if (e.op == '-' && e.b > e.a)
            std::swap(e.a, e.b);
    }
    const int truth = evaluate(e.a, e.op, e.b);
    e.isTrue = rng.chance(0.5);
    e.shown = truth;
    if (!e.isTrue) {
        // Near misses: off by a little, digits swapped, or the wrong operation.
        std::vector<int> wrong = {truth + 1, truth - 1, truth + 2, truth - 2, truth + 10, truth - 10};
        const std::string digits = std::to_string(truth);
        if (digits.size() >= 2 && digits[digits.size() - 1] != digits[digits.size() - 2]) {
            std::string swapped = digits;
            std::swap(swapped[swapped.size() - 1], swapped[swapped.size() - 2]);
            if (swapped[0] != '0')
                wrong.push_back(std::stoi(swapped));
        }
        wrong.push_back(e.op == '+' ? std::abs(e.a - e.b) : e.a + e.b);
        std::vector<int> usable;
        for (int w : wrong)
            if (w != truth && w >= 0)
                usable.push_back(w);
        e.shown = rng.pick(usable);
    }
    const std::string sign = e.op == '+' ? "+" : e.op == '-' ? kMinus : kTimes;
    e.text = std::to_string(e.a) + " " + sign + " " + std::to_string(e.b) + " = " + std::to_string(e.shown);
    return e;
}

void MultitaskSim::start(Random& rng, double duration)
{
    *this = MultitaskSim();
    started_ = true;
    duration_ = std::max(1.0, duration);
    target_ = kLetters[static_cast<std::size_t>(rng.uniformInt(0, static_cast<int>(kLetters.size()) - 1))];
    for (int i = 0; i < 2; ++i) {
        MtGauge g;
        g.value = rng.uniformReal(0.42, 0.58);
        g.velocity = rng.normal(0, 0.05);
        gauges_.push_back(g);
    }
    updateBands();
    buckets_.assign(static_cast<std::size_t>(std::ceil(duration_ / kMtBucketSeconds)), MtBucket{});
    nextAlert_ = duration_ * 2 / 3 + rng.uniformReal(1.5, 4.0);
    newEquation(rng);
}

int MultitaskSim::level() const
{
    if (time_ < duration_ / 3)
        return 1;
    if (time_ < duration_ * 2 / 3)
        return 2;
    return 3;
}

MtBucket& MultitaskSim::bucket()
{
    const int i = std::clamp(static_cast<int>(time_ / kMtBucketSeconds), 0, static_cast<int>(buckets_.size()) - 1);
    return buckets_[static_cast<std::size_t>(i)];
}

void MultitaskSim::newEquation(Random& rng)
{
    equation_ = generateMtEquation(rng, level(), time_);
}

void MultitaskSim::scheduleAlert(Random& rng)
{
    nextAlert_ = time_ + rng.uniformReal(6.0, 10.0);
}

void MultitaskSim::updateBands()
{
    const double half = kBandHalfWidth[level() - 1];
    for (MtGauge& g : gauges_) {
        g.low = 0.5 - half;
        g.high = 0.5 + half;
    }
}

void MultitaskSim::step(double dt, Random& rng)
{
    if (!started_ || finished())
        return;
    dt = std::min(dt, duration_ - time_);
    if (dt <= 0)
        return;

    const int lvl = level();
    if (lvl >= 2 && gauges_.size() < 3)
        gauges_.push_back(MtGauge{});
    updateBands();

    // Gauges: the velocity wanders and decays, with a weak pull back towards the centre; jumps at level 3.
    const double noise = kVelocityNoise[lvl - 1];
    MtBucket& here = bucket();
    for (MtGauge& g : gauges_) {
        g.velocity += (-0.8 * g.velocity - 0.05 * (g.value - 0.5)) * dt + noise * std::sqrt(dt) * rng.normal(0, 1);
        g.value += g.velocity * dt;
        if (lvl >= 3 && rng.chance(kJumpRate * dt)) {
            const double sign = rng.chance(0.5) ? 1.0 : -1.0;
            g.value += sign * rng.uniformReal(0.2, 0.3);
        }
        if (g.value < 0) {
            g.value = -g.value;
            g.velocity = std::abs(g.velocity);
        }
        if (g.value > 1) {
            g.value = 2 - g.value;
            g.velocity = -std::abs(g.velocity);
        }
        g.value = std::clamp(g.value, 0.0, 1.0);
        const bool out = g.value < g.low || g.value > g.high;
        if (out && !g.outOfBand)
            g.outSince = time_;
        g.outOfBand = out;
        gaugeSeconds_ += dt;
        if (out) {
            score_ -= kMtGaugePenaltyPerSecond * dt;
            here.gaugePenalty += kMtGaugePenaltyPerSecond * dt;
        } else {
            inBandSeconds_ += dt;
        }
    }

    time_ += dt;

    if (time_ - equation_.shownAt >= kMtEquationSeconds) {
        ++mathMissed_;
        score_ += kMtMathTimeout;
        bucket().mathPoints += kMtMathTimeout;
        newEquation(rng);
    }

    if (alertVisible_ && time_ - alertShownAt_ >= kMtAlertSeconds) {
        alertVisible_ = false;
        if (alertLetter_ == target_) {
            ++alertMiss_;
            score_ += kMtAlertMiss;
            bucket().alertPoints += kMtAlertMiss;
        }
        scheduleAlert(rng);
    }
    if (!alertVisible_ && nextAlert_ < 0)
        scheduleAlert(rng);
    if (!alertVisible_ && level() >= 3 && time_ >= nextAlert_ && !finished()) {
        alertVisible_ = true;
        alertShownAt_ = time_;
        if (rng.chance(0.4)) {
            alertLetter_ = target_;
        } else {
            do
                alertLetter_ = kLetters[static_cast<std::size_t>(rng.uniformInt(0, static_cast<int>(kLetters.size()) - 1))];
            while (alertLetter_ == target_);
        }
    }
}

bool MultitaskSim::answer(bool saysTrue, Random& rng)
{
    if (!started_ || finished())
        return false;
    const bool right = saysTrue == equation_.isTrue;
    answerSeconds_ += time_ - equation_.shownAt;
    const int points = right ? kMtMathCorrect : kMtMathWrong;
    (right ? mathCorrect_ : mathWrong_) += 1;
    score_ += points;
    bucket().mathPoints += points;
    newEquation(rng);
    return right;
}

bool MultitaskSim::tapGauge(int index)
{
    if (!started_ || finished() || index < 0 || index >= static_cast<int>(gauges_.size()))
        return false;
    MtGauge& g = gauges_[static_cast<std::size_t>(index)];
    if (!g.outOfBand) {
        ++wastedTaps_;
        score_ += kMtWastedTap;
        bucket().gaugePenalty -= kMtWastedTap;
        return false;
    }
    ++gaugeFixes_;
    reactionSeconds_ += time_ - g.outSince;
    g.value = 0.5;
    g.velocity = 0;
    g.outOfBand = false;
    return true;
}

bool MultitaskSim::tapAlert()
{
    if (!started_ || finished() || !alertVisible_)
        return false;
    alertVisible_ = false;
    nextAlert_ = -1; // scheduled on the next step
    if (alertLetter_ == target_) {
        ++alertHits_;
        score_ += kMtAlertHit;
        bucket().alertPoints += kMtAlertHit;
        return true;
    }
    ++alertFalse_;
    score_ += kMtAlertFalse;
    bucket().alertPoints += kMtAlertFalse;
    return false;
}

} // namespace qp
