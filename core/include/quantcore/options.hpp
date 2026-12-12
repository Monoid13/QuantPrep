#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Options basics for trading interviews: payoffs, put-call parity, spreads, straddles, the straddle rule of
// thumb, delta hedging and the signs of the Greeks. Every question is multiple choice with five answers;
// the wrong ones come from common mistakes (premium forgotten, sign flipped, strike and spot swapped...).
// One option is on one share, and interest rates are zero unless a question says otherwise.
enum class OptionsCategory {
    Payoff,
    IntrinsicValue,
    PutCallParity,
    Spreads,
    Straddles,
    StraddleRule,
    Delta,
    GreeksBounds,
};

constexpr int kOptionsCategoryCount = 8;
const char* optionsCategoryName(OptionsCategory category);
// 1 for payoffs and intrinsic value, 2 for parity, spreads and straddles, 3 for the rest.
int optionsCategoryTier(OptionsCategory category);

struct OptionsQuestion {
    std::string text;                 // UTF-8
    std::vector<std::string> choices; // five, distinct
    int correct = 0;
    std::string answer;               // == choices[correct]
    std::string explanation;          // the working, in plain words
    OptionsCategory category = OptionsCategory::Payoff;
    int tier = 1;
    int variant = 0; // which template of the category (0 .. optionsVariantCount - 1)
};

// The number of question templates in a category.
int optionsVariantCount(OptionsCategory category);
// A question from a random template of the category, or from the given one.
OptionsQuestion generateOptionsQuestion(Random& rng, OptionsCategory category);
OptionsQuestion generateOptionsQuestion(Random& rng, OptionsCategory category, int variant);
// `count` questions: the first 30% from tier 1, the next 40% from tier 2, the rest from tier 3, each tier's
// categories spread evenly and shuffled within the tier. No template and no question text comes up twice
// (while there are templates to spare).
std::vector<OptionsQuestion> generateOptionsPaper(Random& rng, int count = 20);

double callPayoff(double spot, double strike);
double putPayoff(double spot, double strike);
// Black-Scholes with zero rates; volatility and time in years.
double bsCall(double spot, double strike, double sigma, double years);
double bsPut(double spot, double strike, double sigma, double years);
double bsCallDelta(double spot, double strike, double sigma, double years);
// The at-the-money straddle rule of thumb: 0.8 × σ × S × √T.
double straddleApprox(double spot, double sigma, double years);

// Up to two decimals, trailing zeros dropped, − for negatives.
std::string formatOptionsNumber(double value);

} // namespace qp
