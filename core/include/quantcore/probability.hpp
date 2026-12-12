#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Probability and expected-value questions of medium difficulty. Half have clean exact answers (typed
// to one decimal place); half have messy answers meant to be estimated: a sensible estimate gets full marks
// (within 20% of the answer, at least 5 percentage points or 10% of a value), and only clearly wrong ones
// get nothing.
struct ProbabilityQuestion {
    std::string text;
    double answer = 0.0;
    bool percent = false;  // the answer is typed as a percentage
    double tight = 0.0;    // within this: full marks
    double loose = 0.0;    // within this: half marks
    std::string explanation;
    std::string topic;     // "Exact · Dice", "Estimate · Coins", ...
    bool estimate = false; // an estimate (wide tolerance) rather than an exact answer
    int kind = 0;          // 0..19 exact, 20..39 estimates
};

enum class EstimateGrade { Exact, Close, Wrong };

EstimateGrade gradeEstimate(const ProbabilityQuestion& q, double attempt);

ProbabilityQuestion generateProbabilityQuestion(Random& rng, int kind);
int probabilityKindCount();
// `count` questions, half exact and half estimates, each kind at most once (for count up to 40), shuffled.
std::vector<ProbabilityQuestion> generateProbabilitySet(Random& rng, int count);

// Building blocks, exposed for tests.
double choose(int n, int k);
// P(Z > z) for a standard normal Z.
double normalUpperTail(double z);
// Expected tosses of a fair coin until `pattern` (of H and T) first appears.
double expectedTossesForPattern(const std::string& pattern);
// Expected value of a d-sided die when you may reroll up to `rerolls` times, playing optimally.
double rerollValue(int sides, int rerolls);

} // namespace qp
