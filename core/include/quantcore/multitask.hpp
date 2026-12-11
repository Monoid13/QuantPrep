#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Split Focus: a multitasking test in the style of trading-firm assessments. Three tasks run at once:
// - equations to mark true or false, each with a few seconds to answer;
// - gauges that drift and must be tapped back to the centre whenever they leave their green band;
// - in the last third only, letters that flash briefly: tap ALERT for the target letter, ignore the rest.
// The simulation is stepped with an explicit time step, so it runs (and is tested) without any clock.

// Scoring.
constexpr int kMtMathCorrect = 10;
constexpr int kMtMathWrong = -10;
constexpr int kMtMathTimeout = -5;
constexpr double kMtGaugePenaltyPerSecond = 5.0; // per gauge out of its band
constexpr int kMtWastedTap = -2;                 // tapping a gauge that was in its band
constexpr int kMtAlertHit = 10;
constexpr int kMtAlertFalse = -10;
constexpr int kMtAlertMiss = -10;

constexpr double kMtEquationSeconds = 6.0;
constexpr double kMtAlertSeconds = 1.2;
constexpr double kMtBucketSeconds = 15.0;

struct MtEquation {
    std::string text; // "47 + 38 = 85", with − and ×
    bool isTrue = true;
    double shownAt = 0.0;
    int a = 0;
    int b = 0;
    char op = '+'; // '+', '-' or '*'
    int shown = 0; // the result on the right-hand side
};

// Values are in 0..1; the band is [low, high].
struct MtGauge {
    double value = 0.5;
    double low = 0.3;
    double high = 0.7;
    bool outOfBand = false;
    double outSince = 0.0;
    double velocity = 0.0;
};

struct MtBucket {
    double mathPoints = 0.0;
    double gaugePenalty = 0.0; // positive: points lost to gauges
    double alertPoints = 0.0;
};

// An equation for the level (1 to 3), true about half the time.
MtEquation generateMtEquation(Random& rng, int level, double now);

class MultitaskSim {
public:
    void start(Random& rng, double duration = 180.0);
    void step(double dt, Random& rng);

    // Marks the equation; returns whether that was right. A new equation follows straight away.
    bool answer(bool saysTrue, Random& rng);
    // Snaps a gauge back to the centre; returns false (and costs a little) when it was in its band.
    bool tapGauge(int index);
    // Returns true for a hit. Tapping a letter that is not the target is a false alarm; with no letter showing,
    // nothing happens.
    bool tapAlert();

    bool started() const { return started_; }
    bool finished() const { return started_ && time_ >= duration_; }
    double time() const { return time_; }
    double duration() const { return duration_; }
    int level() const;
    const MtEquation& equation() const { return equation_; }
    const std::vector<MtGauge>& gauges() const { return gauges_; }
    bool alertVisible() const { return alertVisible_; }
    char alertLetter() const { return alertLetter_; }
    char targetLetter() const { return target_; }
    double score() const { return score_; }

    int mathCorrect() const { return mathCorrect_; }
    int mathWrong() const { return mathWrong_; }
    int mathMissed() const { return mathMissed_; }
    // Mean seconds to answer an equation (answered ones only).
    double mathAverageSeconds() const { return answered() > 0 ? answerSeconds_ / answered() : 0.0; }
    // Share of gauge-time spent inside the band, in percent.
    double inBandPercent() const { return gaugeSeconds_ > 0 ? 100.0 * inBandSeconds_ / gaugeSeconds_ : 100.0; }
    // Mean seconds from a gauge leaving its band to the tap that fixed it.
    double gaugeReactionSeconds() const { return gaugeFixes_ > 0 ? reactionSeconds_ / gaugeFixes_ : 0.0; }
    int gaugeFixes() const { return gaugeFixes_; }
    int wastedTaps() const { return wastedTaps_; }
    int alertHits() const { return alertHits_; }
    int alertFalse() const { return alertFalse_; }
    int alertMiss() const { return alertMiss_; }
    // Points per 15-second stretch, for the results chart.
    const std::vector<MtBucket>& buckets() const { return buckets_; }

private:
    int answered() const { return mathCorrect_ + mathWrong_; }
    MtBucket& bucket();
    void newEquation(Random& rng);
    void scheduleAlert(Random& rng);
    void updateBands();

    bool started_ = false;
    double time_ = 0.0;
    double duration_ = 180.0;
    double score_ = 0.0;
    MtEquation equation_;
    std::vector<MtGauge> gauges_;
    char target_ = 'X';
    bool alertVisible_ = false;
    char alertLetter_ = ' ';
    double alertShownAt_ = 0.0;
    double nextAlert_ = 0.0;

    int mathCorrect_ = 0;
    int mathWrong_ = 0;
    int mathMissed_ = 0;
    double answerSeconds_ = 0.0;
    double gaugeSeconds_ = 0.0;
    double inBandSeconds_ = 0.0;
    double reactionSeconds_ = 0.0;
    int gaugeFixes_ = 0;
    int wastedTaps_ = 0;
    int alertHits_ = 0;
    int alertFalse_ = 0;
    int alertMiss_ = 0;
    std::vector<MtBucket> buckets_;
};

} // namespace qp
