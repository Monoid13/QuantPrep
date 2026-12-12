#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Stats Sprint: the statistics that trading interviews lean on, as five-choice questions. Means and medians,
// variance, combining random variables, correlation and regression, the normal curve, the common
// distributions, sampling and confidence intervals, and annualising volatility and Sharpe ratios. The wrong
// answers come from named mistakes (n instead of n − 1, adding SDs instead of variances, √252 forgotten...).
enum class StatsCategory {
    Centre,
    Spread,
    Combining,
    Regression,
    Normal,
    Distributions,
    Sampling,
    TradingStats,
};

constexpr int kStatsCategoryCount = 8;
const char* statsCategoryName(StatsCategory category);
// 1 for centre and spread; 2 for combining, regression, normal and distributions; 3 for sampling and trading.
int statsCategoryTier(StatsCategory category);

struct StatsQuestion {
    std::string text;                 // UTF-8
    std::vector<std::string> choices; // five, distinct
    int correct = 0;
    std::string answer;               // == choices[correct]
    std::string explanation;          // the working, with the numbers filled in
    StatsCategory category = StatsCategory::Centre;
    int tier = 1;
    int variant = 0;                  // which template of the category (0 .. statsVariantCount - 1)
    std::vector<double> data;         // the data set, for questions about one
    std::vector<double> params;       // the numbers the answer is worked out from
    double value = 0.0;               // the answer as a number (as rounded for the choices); NaN for text answers
    std::string suffix;               // what every numeric choice ends with ("%" or nothing)
};

// The number of question templates in a category.
int statsVariantCount(StatsCategory category);
// A question from a random template of the category, or from the given one.
StatsQuestion generateStatsQuestion(Random& rng, StatsCategory category);
StatsQuestion generateStatsQuestion(Random& rng, StatsCategory category, int variant);
// `count` questions: the first 30% from tier 1, the next 40% from tier 2, the rest from tier 3, each tier's
// categories spread evenly and shuffled within the tier. No template and no question text comes up twice
// (while there are templates to spare).
std::vector<StatsQuestion> generateStatsPaper(Random& rng, int count = 20);

// Up to two decimals, trailing zeros dropped, − for negatives.
std::string formatStatsNumber(double value);

} // namespace qp
