#pragma once

#include "quantcore/random.hpp"

#include <set>
#include <string>
#include <vector>

namespace qp {

// Quick Estimates: rough mental maths against the clock. Each problem has an exact answer; an estimate within
// 5% of it is right and within 15% is close. The operands are awkward on purpose (never a multiple of ten), so
// the trick is to round, work it out, then correct.
enum class EstimationKind {
    Multiply,         // a × b, two digits by three
    Divide,           // four digits ÷ two
    PercentOf,        // p% of N
    DecimalTimes,     // 4.7 × 38
    ThreeDigitProduct,
    LongDivision,     // five digits ÷ three
    RatioPercent,     // "P is what % of W?", answered in percent
    TripleProduct,
    SquareRoot,
    DivideByDecimal,  // n ÷ 0.37
    Mixed,            // a × b ÷ c
    Growth,           // P × 1.07¹⁰
    BigProduct,       // four digits by four, answered in millions
};

constexpr int kEstimationKindCount = 13;
constexpr double kEstimationTight = 0.05; // within this relative error: right
constexpr double kEstimationLoose = 0.15; // within this: close

enum class EstimationGrade { Right, Close, Wrong };

const char* estimationKindName(EstimationKind kind);
// 1 for the first four kinds, 2 for the next five, 3 for the rest.
int estimationKindTier(EstimationKind kind);

struct EstimationProblem {
    std::string text; // UTF-8, with thousands separators: "47 × 389"
    double answer = 0.0;
    EstimationKind kind = EstimationKind::Multiply;
    int tier = 1;
    bool percent = false;         // typed in percent
    std::vector<double> operands; // in the order they appear in the text (Growth: P, r in %, years)
    std::string tip;              // a shortcut for the kind
};

EstimationProblem generateEstimationProblem(Random& rng, EstimationKind kind);
// A problem of a random kind of the tier.
EstimationProblem generateEstimationProblem(Random& rng, int tier);

// The problems of one game, getting harder: the first six from tier 1, the next eight from tier 2, then tier 3
// (or, two times in five, tier 2). The same kind never comes twice in a row, and no text repeats.
class EstimationRun {
public:
    EstimationProblem next(Random& rng);
    int index() const { return index_; }

private:
    int index_ = 0;
    int previousKind_ = -1;
    std::set<std::string> texts_;
};

// Signed relative error (attempt − answer) / |answer|; 1e9 when the answer is 0.
double estimationError(double answer, double attempt);
EstimationGrade gradeEstimation(double answer, double attempt);
// 1 for Right, 0.5 for Close, 0 for Wrong.
double estimationPoints(EstimationGrade grade);
// From 1,000 a whole number with commas; from 10 one decimal, from 1 two, below that three; trailing zeros
// dropped, − for negatives.
std::string formatEstimationNumber(double value);

} // namespace qp
