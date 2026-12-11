#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Probability and expected-value questions of medium to hard difficulty, many of which have messy
// answers that are meant to be estimated. Answers are scored by how close they are.
struct ProbabilityQuestion {
    std::string text;
    double answer = 0.0;
    bool percent = false;  // the answer is typed as a percentage
    double tight = 0.0;    // within this: full marks
    double loose = 0.0;    // within this: half marks
    std::string explanation;
    std::string topic;
};

enum class EstimateGrade { Exact, Close, Wrong };

EstimateGrade gradeEstimate(const ProbabilityQuestion& q, double attempt);

ProbabilityQuestion generateProbabilityQuestion(Random& rng, int kind);
int probabilityKindCount();
// `count` questions with the kinds spread out and shuffled.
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
