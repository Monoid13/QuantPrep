#pragma once

#include "quantcore/random.hpp"
#include "quantcore/rational.hpp"

#include <string>
#include <vector>

namespace qp {

// A mental-maths paper in the style of the "80 in 8" trading test: 80 multiple-choice questions in eight
// minutes, mixing multiplication, decimals, division, percentages, fractions, multi-step sums and squares.
// Every answer is an exact, terminating decimal (possibly negative), offered among five choices.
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
    // Five choices, the answer among them at `correct`; the others are near misses.
    std::vector<Rational> choices;
    int correct = 0;
    // Which template of the category the question was made from (0 .. eightyVariantCount - 1).
    int variant = 0;
};

// The number of question templates in a category.
int eightyVariantCount(EightyCategory category);
// A question from a random template of the category, or from the given one.
EightyQuestion generateEightyQuestion(Random& rng, EightyCategory category);
EightyQuestion generateEightyQuestion(Random& rng, EightyCategory category, int variant);
// `count` questions, the categories spread evenly and the order shuffled. Within a category the templates
// take turns (each appears at most ceil(10 / templates) times in ten), and no question text repeats.
std::vector<EightyQuestion> generateEightyPaper(Random& rng, int count = 80);

// Formats a number the way the questions show it: plain decimals, with − for negatives.
std::string formatEightyNumber(const Rational& value);

} // namespace qp
