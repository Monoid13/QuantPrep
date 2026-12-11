#include "quantcore/answer_check.hpp"
#include "quantcore/balloon.hpp"
#include "quantcore/eighty.hpp"
#include "quantcore/arithmetic.hpp"
#include "quantcore/highlights.hpp"
#include "quantcore/rational.hpp"

#include <cmath>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace {

int failures = 0;
int checks = 0;

void check(bool condition, const std::string& what)
{
    ++checks;
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << what << '\n';
    }
}

void testRational()
{
    using qp::Rational;
    check(Rational(2, 4) == Rational(1, 2), "2/4 normalises to 1/2");
    check(Rational(1, -3).num() == -1 && Rational(1, -3).den() == 3, "sign moves to numerator");
    check(Rational::fromScaled(1, 1) + Rational::fromScaled(2, 1) == Rational::fromScaled(3, 1), "0.1 + 0.2 == 0.3");
    check(Rational(3, 8).toString() == "0.375", "3/8 prints as 0.375");
    check(Rational(1, 3).toString() == "1/3", "1/3 prints as fraction");
    check(Rational(-5, 4).toDecimalString() == "-1.25", "negative decimals");
    check(Rational(7).toString() == "7", "integers print plainly");
    check(Rational::fromScaled(5, 2).toString() == "0.05", "leading zeros in fraction part");
    check((Rational(2, 3) * Rational(9, 4)) == Rational(3, 2), "multiplication");
    check((Rational(2, 3) / Rational(4, 9)) == Rational(3, 2), "division");
    check(Rational(1, 3) < Rational(1, 2), "comparison");

    check(Rational::parse("1.25") == Rational(5, 4), "parse decimal");
    check(Rational::parse("-3/4") == Rational(-3, 4), "parse fraction");
    check(Rational::parse(".5") == Rational(1, 2), "parse leading point");
    check(Rational::parse("\xE2\x88\x92" "2") == Rational(-2), "parse unicode minus");
    check(!Rational::parse("abc").has_value(), "reject garbage");
    check(!Rational::parse("1/0").has_value(), "reject zero denominator");
    check(!Rational::parse("").has_value(), "reject empty");
}

void testArithmetic()
{
    qp::Random rng(42);
    qp::ArithmeticGenerator gen;
    for (int i = 0; i < 2000; ++i) {
        const auto p = gen.next(rng);
        check(p.answer >= 0, "zetamac answers are non-negative");
        if (p.operation == '+' || p.operation == '-')
            check(p.answer >= 2 && p.answer <= 200, "add/sub answer range");
        if (p.operation == '*')
            check(p.answer >= 4 && p.answer <= 1200, "mul answer range");
        if (p.operation == '/')
            check(p.answer >= 2 && p.answer <= 100, "div answer range");
    }

    qp::ArithmeticSettings onlyDivision;
    onlyDivision.addition = onlyDivision.subtraction = onlyDivision.multiplication = false;
    onlyDivision.mulLeftMin = 0;
    gen.setSettings(onlyDivision);
    for (int i = 0; i < 200; ++i)
        check(gen.next(rng).operation == '/', "only division when configured");

    qp::ArithmeticSettings none;
    none.addition = none.subtraction = none.multiplication = none.division = false;
    gen.setSettings(none);
    check(gen.next(rng).operation == '+', "falls back to addition when nothing enabled");
}

void testAnswerCheck()
{
    using qp::AnswerKey;
    using qp::AnswerVerdict;
    using qp::checkAnswer;
    using qp::Rational;

    check(qp::parseNumber("37.5%") == Rational(3, 8), "percentages");
    check(qp::parseNumber("$1,200") == Rational(1200), "currency and thousands separators");
    check(qp::parseNumber("2,598,960") == Rational(2598960), "several separators");
    check(!qp::parseNumber("1,2").has_value(), "a comma that is not a thousands separator");
    check(qp::parseNumber("7.5\xC2\xB0") == Rational(15, 2), "degree sign");
    check(qp::parseNumber("48 mph") == Rational(48), "trailing unit");
    check(!qp::parseNumber("e").has_value(), "a letter is not a number");
    check(!qp::parseNumber("92 and 108").has_value(), "two numbers are not one");
    check(qp::normalizeAnswerText("  The   Same. ") == "the same", "text normalisation");

    const AnswerKey sixth{{"1/6"}, std::nullopt};
    check(checkAnswer(sixth, "1/6") == AnswerVerdict::Correct, "exact fraction");
    check(checkAnswer(sixth, "2/12") == AnswerVerdict::Correct, "equivalent fraction");
    check(checkAnswer(sixth, "0.167") == AnswerVerdict::Correct, "rounded to three significant figures");
    check(checkAnswer(sixth, "16.7%") == AnswerVerdict::Correct, "rounded percentage");
    check(checkAnswer(sixth, "0.17") == AnswerVerdict::Close, "two significant figures is close");
    check(checkAnswer(sixth, "0.166") == AnswerVerdict::Close, "truncated is close");
    check(checkAnswer(sixth, "1/5") == AnswerVerdict::Wrong, "wrong fraction");
    check(checkAnswer(sixth, "") == AnswerVerdict::Wrong, "empty attempt");

    const AnswerKey half{{"0.5"}, std::nullopt};
    check(checkAnswer(half, "50%") == AnswerVerdict::Correct, "percentage equals decimal");
    check(checkAnswer(half, "1/2") == AnswerVerdict::Correct, "fraction equals decimal");

    const AnswerKey e{{"e"}, 2.718281828459045};
    check(checkAnswer(e, "E") == AnswerVerdict::Correct, "text answers ignore case");
    check(checkAnswer(e, "2.718") == AnswerVerdict::Correct, "rounded irrational");
    check(checkAnswer(e, "2.7") == AnswerVerdict::Close, "coarse irrational");
    check(checkAnswer(e, "3") == AnswerVerdict::Wrong, "far from e");

    const AnswerKey cents{{"0.05", "5 cents"}, std::nullopt};
    check(checkAnswer(cents, "$0.05") == AnswerVerdict::Correct, "dollar sign");
    check(checkAnswer(cents, "5 Cents") == AnswerVerdict::Correct, "alternative spelling");
    check(checkAnswer(cents, "0.10") == AnswerVerdict::Wrong, "intuitive wrong answer");

    const AnswerKey big{{"2496"}, std::nullopt};
    check(checkAnswer(big, "2,496") == AnswerVerdict::Correct, "integer with separator");
    check(checkAnswer(big, "2490") == AnswerVerdict::Close, "near miss on an integer");
    check(checkAnswer(big, "2596") == AnswerVerdict::Wrong, "arithmetic slip");

    const AnswerKey negative{{"-1/6"}, std::nullopt};
    check(checkAnswer(negative, "\xE2\x88\x92" "1/6") == AnswerVerdict::Correct, "unicode minus");
    check(checkAnswer(negative, "-0.167") == AnswerVerdict::Correct, "negative rounded");
}

void testHighlights()
{
    using qp::HighlightSpan;
    using qp::paintSpan;
    using Spans = std::vector<HighlightSpan>;

    Spans s = paintSpan({}, 5, 10, 0);
    check(s == Spans{{5, 10, 0}}, "first span");
    s = paintSpan(s, 10, 14, 0);
    check(s == Spans{{5, 14, 0}}, "adjacent same colour merges");
    s = paintSpan(s, 8, 11, 2);
    check(s == Spans{{5, 8, 0}, {8, 11, 2}, {11, 14, 0}}, "painting splits the span underneath");
    s = paintSpan(s, 0, 20, 1);
    check(s == Spans{{0, 20, 1}}, "painting over everything replaces it");
    s = paintSpan(s, 4, 6, -1);
    check(s == Spans{{0, 4, 1}, {6, 20, 1}}, "erasing cuts a hole");
    s = paintSpan(s, 18, 3, -1);
    check(s == Spans{{0, 3, 1}, {18, 20, 1}}, "reversed range erases too");
    s = paintSpan(s, 3, 3, 2);
    check(s == Spans{{0, 3, 1}, {18, 20, 1}}, "empty paint is ignored");

    const Spans n = qp::normalizeSpans({{2, 9, 0}, {5, 7, 1}, {-4, 1, 3}, {30, 40, 2}, {8, 8, 1}}, 20);
    check(n == Spans{{0, 1, 3}, {2, 5, 0}, {5, 7, 1}, {7, 9, 0}}, "normalise clips, orders and resolves overlaps");
}


void testBalloons()
{
    // Brute-force the optimum and compare with the closed form.
    for (double p : {0.02, 0.05, 0.1, 0.15, 0.2, 0.25, 0.35, 0.5, 0.6}) {
        int best = 0;
        for (int n = 1; n < 500; ++n)
            if (qp::balloonExpectedValue(p, 1, n) > qp::balloonExpectedValue(p, 1, best) + 1e-12)
                best = n;
        check(qp::balloonOptimalPumps(p) == best, "optimal pumps match brute force");
    }
    check(qp::balloonOptimalPumps(0.05) == 19, "green optimum");
    check(qp::balloonOptimalPumps(0.10) == 9, "blue optimum");
    check(qp::balloonOptimalPumps(0.20) == 4, "yellow optimum");
    check(qp::balloonOptimalPumps(0.35) == 2, "red optimum");
    check(std::abs(qp::balloonExpectedValue(0.5, 3, 2) - 1.5) < 1e-12, "expected value formula");

    qp::Random rng(7);
    for (bool hidden : {false, true}) {
        for (int game = 0; game < 200; ++game) {
            qp::BalloonRound round;
            round.start(rng, hidden);
            int banked = 0;
            int balloons = 0;
            while (!round.finished()) {
                const int target = 1 + game % 6;
                const int before = round.index();
                const auto& t = round.types()[static_cast<std::size_t>(round.currentType())];
                for (int i = 0; i < target && round.index() == before; ++i)
                    if (round.pump(rng) == qp::PumpResult::Popped)
                        check(round.pumps() == 0, "a pop moves to the next balloon");
                if (round.index() == before) {
                    check(round.pot() == target * t.pointsPerPump, "pot grows by points per pump");
                    banked += round.bank();
                }
                ++balloons;
            }
            check(balloons == qp::BalloonRound::kBalloons, "ten balloons a game");
            check(round.score() == banked, "score is the banked total");
            check(round.pump(rng) == qp::PumpResult::Ignored, "no pumps after the game");
            check(round.decisionExpected() <= round.optimalExpected() + 1e-9, "no plan beats the optimum");
            for (const auto& t : round.types())
                check(t.popChance >= 0.02 && t.popChance <= 0.6, "pop chances stay in range");
        }
    }
}

void testEighty()
{
    qp::Random rng(80);
    for (int paperNo = 0; paperNo < 50; ++paperNo) {
        const auto paper = qp::generateEightyPaper(rng);
        check(paper.size() == 80, "80 questions");
        int perCategory[qp::kEightyCategoryCount] = {};
        for (std::size_t i = 0; i < paper.size(); ++i) {
            const auto& q = paper[i];
            ++perCategory[static_cast<int>(q.category)];
            check(!q.text.empty(), "question has text");
            check(q.answer.isTerminating(), "answers are terminating decimals: " + q.text);
            check(q.answer.decimalPlaces() <= 6, "answers have at most 6 decimals: " + q.text);
            const auto typed = qp::parseNumber(qp::formatEightyNumber(q.answer));
            check(typed && *typed == q.answer, "formatted answer parses back: " + q.text);
            if (i > 0)
                check(q.text != paper[i - 1].text, "no repeat in a row");
        }
        for (int c : perCategory)
            check(c == 10, "categories spread evenly");
    }
    check(qp::formatEightyNumber(qp::Rational(-25)) == "\xE2\x88\x92" "25", "negatives use the minus sign");
    check(qp::formatEightyNumber(qp::Rational(13, 8)) == "1.625", "decimals print exactly");
}

} // namespace

int main()
{
    testRational();
    testArithmetic();
    testAnswerCheck();
    testHighlights();
    testBalloons();
    testEighty();
    std::cout << checks - failures << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
