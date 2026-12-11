#pragma once

#include "quantcore/random.hpp"
#include "quantcore/rational.hpp"

#include <string>
#include <vector>

namespace qp {

// A hard mental-maths paper in the style of the "80 in 8" trading test: 80 questions in eight minutes,
// mixing big multiplications, decimals, division, percentages, fractions and multi-step sums. Every
// answer is an exact, terminating decimal (possibly negative).
enum class EightyCategory {
    Multiplication,
    Decimals,
    Division,
    AddSubtract,
    Percentages,
    Fractions,
    MultiStep,
    Squares,
};

constexpr int kEightyCategoryCount = 8;
const char* eightyCategoryName(EightyCategory category);

struct EightyQuestion {
    std::string text; // UTF-8, with ×, ÷ and − signs
    Rational answer;
    EightyCategory category = EightyCategory::Multiplication;
};

EightyQuestion generateEightyQuestion(Random& rng, EightyCategory category);
// `count` questions, the categories spread evenly and the order shuffled.
std::vector<EightyQuestion> generateEightyPaper(Random& rng, int count = 80);

// Formats a number the way the questions show it: plain decimals, with − for negatives.
std::string formatEightyNumber(const Rational& value);

} // namespace qp
