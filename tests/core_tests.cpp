#include "quantcore/answer_check.hpp"
#include "quantcore/balloon.hpp"
#include "quantcore/betting.hpp"
#include "quantcore/calendar.hpp"
#include "quantcore/drill.hpp"
#include "quantcore/eighty.hpp"
#include "quantcore/estimation.hpp"
#include "quantcore/fermi.hpp"
#include "quantcore/etfsim.hpp"
#include "quantcore/market.hpp"
#include "quantcore/matrix.hpp"
#include "quantcore/multitask.hpp"
#include "quantcore/options.hpp"
#include "quantcore/orderbook.hpp"
#include "quantcore/probability.hpp"
#include "quantcore/sequences.hpp"
#include "quantcore/statistics.hpp"
#include "quantcore/arithmetic.hpp"
#include "quantcore/highlights.hpp"
#include "quantcore/leitner.hpp"
#include "quantcore/rational.hpp"
#include "quantcore/workout.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <set>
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
    int safestCount[4] = {};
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
            for (std::size_t i = 0; i < round.types().size(); ++i) {
                const double p = round.types()[i].popChance;
                check(p >= 0.10 - 1e-9 && p <= 0.50 + 1e-9, "pop chances stay between 10% and 50%");
            }
            std::vector<double> sorted;
            for (const auto& t : round.types())
                sorted.push_back(t.popChance);
            std::sort(sorted.begin(), sorted.end());
            for (std::size_t k = 0; k < sorted.size(); ++k)
                check(sorted[k] >= 0.10 + 0.10 * k - 1e-9 && sorted[k] <= 0.20 + 0.10 * k + 1e-9,
                      "one colour in each 10-point band");
            std::size_t safest = 0;
            for (std::size_t i = 1; i < round.types().size(); ++i)
                if (round.types()[i].popChance < round.types()[safest].popChance)
                    safest = i;
            ++safestCount[safest];
        }
    }
    for (int c : safestCount)
        check(c > 0, "every colour is sometimes the safest");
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
            check(q.answer.decimalPlaces() <= 4, "answers have at most 4 decimals: " + q.text);
            check(q.choices.size() == 5, "five choices: " + q.text);
            check(q.correct >= 0 && q.correct < 5 && q.choices[static_cast<std::size_t>(q.correct)] == q.answer,
                  "the answer is among the choices at the right place: " + q.text);
            for (std::size_t a = 0; a < q.choices.size(); ++a)
                for (std::size_t b = a + 1; b < q.choices.size(); ++b)
                    check(q.choices[a] != q.choices[b], "choices are distinct: " + q.text);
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

void testSequences()
{
    qp::Random rng(11);
    for (int i = 0; i < 300; ++i) {
        const auto set = qp::generateSequenceSet(rng, 20);
        check(set.size() == 20, "20 sequence puzzles");
        for (const auto& p : set) {
            check(p.shown.size() >= 6, "at least six terms shown");
            check(!p.rule.empty(), "every puzzle explains its rule");
            check(std::llabs(p.answer) < 100000, "answers stay manageable");
        }
    }
    // A known rule: sum of previous two.
    bool sawFib = false;
    for (int i = 0; i < 500 && !sawFib; ++i) {
        const auto p = qp::generateSequence(rng);
        if (p.rule == "Each term is the sum of the previous two.") {
            const auto n = p.shown.size();
            check(p.answer == p.shown[n - 1] + p.shown[n - 2], "Fibonacci-like answer");
            sawFib = true;
        }
    }
    check(sawFib, "Fibonacci-like puzzles appear");
}

void testProbability()
{
    check(std::abs(qp::choose(52, 5) - 2598960.0) < 0.5, "C(52,5)");
    check(std::abs(qp::expectedTossesForPattern("HH") - 6) < 1e-9, "HH takes 6 tosses");
    check(std::abs(qp::expectedTossesForPattern("HT") - 4) < 1e-9, "HT takes 4 tosses");
    check(std::abs(qp::expectedTossesForPattern("HTH") - 10) < 1e-9, "HTH takes 10 tosses");
    check(std::abs(qp::expectedTossesForPattern("HHH") - 14) < 1e-9, "HHH takes 14 tosses");
    check(std::abs(qp::normalUpperTail(0.0) - 0.5) < 1e-12, "half the normal lies above 0");
    check(std::abs(qp::normalUpperTail(1.96) - 0.025) < 1e-3, "2.5% lies above 1.96");
    check(std::abs(qp::rerollValue(6, 0) - 3.5) < 1e-9, "die is worth 3.5");
    check(std::abs(qp::rerollValue(6, 1) - 4.25) < 1e-9, "one reroll is worth 4.25");
    check(std::abs(qp::rerollValue(6, 2) - 14.0 / 3.0) < 1e-9, "two rerolls are worth 4.67");

    qp::Random rng(5);
    for (int i = 0; i < 200; ++i) {
        const auto set = qp::generateProbabilitySet(rng, 12);
        int estimates = 0;
        for (const auto& q : set)
            estimates += q.estimate ? 1 : 0;
        check(estimates == 6, "half the questions are estimates, half exact");
        for (const auto& q : set) {
            check(!q.text.empty() && !q.explanation.empty(), "question and explanation");
            check(std::isfinite(q.answer), "finite answer: " + q.text);
            if (q.percent)
                check(q.answer >= 0.0 && q.answer <= 100.0, "percentages in range: " + q.text);
            check(q.tight > 0 && q.loose >= q.tight, "tolerances ordered");
            check(qp::gradeEstimate(q, q.answer) == qp::EstimateGrade::Exact, "the answer scores full marks");
            if (q.text.find("100 times. Estimate the chance of at least") != std::string::npos)
                check(q.explanation.find("so about ") != std::string::npos, "the normal estimate is worked out, not just named");
            if (!q.estimate)
                check(q.tight <= 0.11 || !q.percent, "exact percentages must be right to one decimal place");
            check(qp::gradeEstimate(q, q.answer + 0.9 * q.tight) == qp::EstimateGrade::Exact
                      && qp::gradeEstimate(q, q.answer - 0.9 * q.tight) == qp::EstimateGrade::Exact, "inside the tight band scores full marks");
            check(qp::gradeEstimate(q, q.answer + (q.tight + q.loose) / 2) == qp::EstimateGrade::Close, "near misses score half");
            check(qp::gradeEstimate(q, q.answer + q.loose * 1.1 + 1e-6) == qp::EstimateGrade::Wrong, "far misses score nothing");
            if (q.estimate && q.percent)
                check(std::abs(q.tight - std::max(5.0, 0.2 * q.answer)) < 1e-9 && std::abs(q.loose - std::max(10.0, 0.4 * q.answer)) < 1e-9,
                      "estimates are lenient: within 20% (5 points) full marks, 40% (10 points) half");
            if (q.estimate && !q.percent)
                check(std::abs(q.tight - std::max(0.05, 0.1 * std::abs(q.answer))) < 1e-9
                          && std::abs(q.loose - std::max(0.15, 0.25 * std::abs(q.answer))) < 1e-9,
                      "value estimates: within 10% full marks, 25% half");
        }
    }
}

void testMarket()
{
    qp::Random rng(21);
    const int kinds = 7;
    std::vector<double> good(kinds, 0.0), bad(kinds, 0.0), bias(kinds, 0.0), biasSq(kinds, 0.0);
    std::vector<int> games(kinds, 0);
    bool exact = true, rounds = true, valid = true, labels = true;
    for (int g = 0; g < 6000; ++g) {
        qp::MarketGame a, b;
        a.start(rng);
        b.start(rng);
        const int k = static_cast<int>(a.scenario().kind);
        ++games[static_cast<std::size_t>(k)];
        const double z = (a.trueValue() - a.fairValue()) / a.scenario().maxWidth;
        bias[static_cast<std::size_t>(k)] += z;
        biasSq[static_cast<std::size_t>(k)] += z * z;
        valid = valid && !a.quote(rng, 10, 10 + a.scenario().maxWidth + 1) && !a.scenario().fairRule.empty();
        while (!a.finished()) {
            const double f = a.fairValue();
            const double w = a.scenario().maxWidth / 2;
            valid = valid && a.quote(rng, f - w / 2, f + w / 2);
        }
        for (int i = 0; i < a.scenario().items; ++i)
            labels = labels && !a.itemLabel(i).empty();
        while (!b.finished()) {
            const double f = b.fairValue() + 1.5 * b.scenario().maxWidth; // persistently too high
            b.quote(rng, f - b.scenario().tick, f + b.scenario().tick);
        }
        rounds = rounds && static_cast<int>(a.history().size()) == a.scenario().items;
        exact = exact && std::abs(a.fairValue() - a.trueValue()) < 1e-9;
        good[static_cast<std::size_t>(k)] += a.finalPnl();
        bad[static_cast<std::size_t>(static_cast<int>(b.scenario().kind))] += b.finalPnl();
    }
    check(valid, "fair quotes accepted, too wide refused, every game explains fair value");
    check(rounds && exact && labels, "one round per item; fair value exact once all is revealed; items labelled");
    for (int k = 0; k < kinds; ++k) {
        const auto i = static_cast<std::size_t>(k);
        check(games[i] > 400, "every market kind comes up: " + std::to_string(k));
        if (games[i] == 0)
            continue;
        // (true − fair at the start) / max width averages to about 0: within 0.05, or four standard errors.
        const double mean = bias[i] / games[i];
        const double se = std::sqrt(std::max(0.0, biasSq[i] / games[i] - mean * mean) / games[i]);
        check(std::abs(mean) < std::max(0.05, 4 * se), "fair value is unbiased at the start: kind " + std::to_string(k));
        check(good[i] / games[i] > 0, "quoting around fair value makes money: kind " + std::to_string(k));
    }
    double badTotal = 0;
    for (double v : bad)
        badTotal += v;
    check(badTotal / 6000 < -2.0, "quoting off fair value loses on average");
    for (int k = 0; k < kinds; ++k)
        check(bad[static_cast<std::size_t>(k)] < 0, "quoting off fair value loses: kind " + std::to_string(k));
}

void testEtfSim()
{
    qp::Random rng(9);
    qp::EtfSim sim;
    sim.start(rng);
    check(sim.trade(qp::EtfSim::kEtf, true), "can buy the ETF");
    for (int i = 0; i < qp::EtfSim::kStocks; ++i)
        check(sim.trade(i, false), "can sell a stock");
    for (int i = 0; i < qp::EtfSim::kStocks; ++i)
        check(sim.delta(i) == 0, "ETF against the basket is hedged");
    for (int i = 0; i < 20; ++i)
        sim.trade(0, true);
    check(sim.position(0) == qp::EtfSim::kPositionLimit, "position limit holds");

    // An arbitrageur that only trades when the ETF is clear of the basket should make money.
    double total = 0.0;
    for (int run = 0; run < 100; ++run) {
        qp::EtfSim s;
        s.start(rng);
        for (int t = 0; t < 480; ++t) {
            s.tick(rng);
            const auto etf = s.quote(qp::EtfSim::kEtf);
            const auto basket = s.basket();
            if (etf.ask < basket.bid && s.position(qp::EtfSim::kEtf) < qp::EtfSim::kPositionLimit) {
                s.trade(qp::EtfSim::kEtf, true);
                for (int i = 0; i < qp::EtfSim::kStocks; ++i)
                    s.trade(i, false);
            } else if (etf.bid > basket.ask && s.position(qp::EtfSim::kEtf) > -qp::EtfSim::kPositionLimit) {
                s.trade(qp::EtfSim::kEtf, false);
                for (int i = 0; i < qp::EtfSim::kStocks; ++i)
                    s.trade(i, true);
            }
            check(s.quote(0).bid < s.quote(0).ask && s.quote(qp::EtfSim::kEtf).bid < s.quote(qp::EtfSim::kEtf).ask, "quotes are not crossed");
        }
        for (int i = 0; i < qp::EtfSim::kStocks; ++i)
            check(s.delta(i) == 0, "the arbitrageur stays hedged");
        total += s.pnlIfClosed();
    }
    check(total / 100 > 0, "arbitrage pays on average");
    std::cout << "etf arb average $" << total / 100 << "\n";
}

void testOptions()
{
    qp::Random rng(2027);
    for (int c = 0; c < qp::kOptionsCategoryCount; ++c) {
        const auto category = static_cast<qp::OptionsCategory>(c);
        for (int i = 0; i < 300; ++i) {
            const auto q = qp::generateOptionsQuestion(rng, category);
            check(q.category == category && q.tier == qp::optionsCategoryTier(category), "options question category");
            check(!q.text.empty() && !q.explanation.empty(), "options question has text and working: " + q.text);
            check(q.choices.size() == 5, "five options choices: " + q.text);
            check(q.correct >= 0 && q.correct < 5 && q.choices[static_cast<std::size_t>(q.correct)] == q.answer,
                  "options answer among the choices: " + q.text);
            for (std::size_t a = 0; a < q.choices.size(); ++a)
                for (std::size_t b = a + 1; b < q.choices.size(); ++b)
                    check(q.choices[a] != q.choices[b], "options choices are distinct: " + q.text);
        }
    }
    // Recompute answers from the question text, and check the grammar of "a"/"an" before numbers.
    {
        const auto numberAfter = [](const std::string& text, const std::string& key) {
            const std::size_t at = text.find(key);
            return at == std::string::npos ? -1 : std::atoi(text.c_str() + at + key.size());
        };
        int recomputed = 0;
        for (int i = 0; i < 3000; ++i) {
            const auto q = qp::generateOptionsQuestion(rng, static_cast<qp::OptionsCategory>(i % qp::kOptionsCategoryCount));
            for (const char* bad : {" a 8", "A 8", " a at", " a in", " a out", " an 1", " an 2", " an 3", " an 4", " an 5",
                                    " an 6", " an 7", " an 9"})
                check(q.text.find(bad) == std::string::npos, "options article before a word: " + q.text);
            const std::size_t strikeAt = q.text.find("-strike ");
            if (q.text.rfind("You are long ", 0) == 0 && strikeAt != std::string::npos) {
                const std::size_t start = q.text.rfind(' ', strikeAt) + 1;
                const int strike = std::atoi(q.text.c_str() + start);
                const int spot = numberAfter(q.text, "the stock is at ");
                const bool isCall = q.text.compare(strikeAt + 8, 4, "call") == 0;
                const double payoff = isCall ? qp::callPayoff(spot, strike) : qp::putPayoff(spot, strike);
                check(q.answer == qp::formatOptionsNumber(payoff), "long option payoff recomputed: " + q.text);
                ++recomputed;
            }
            if (q.text.find("straddle: the call for") != std::string::npos && q.text.find("What is your profit?") != std::string::npos) {
                const int strike = numberAfter(q.text, "You buy the ");
                const double call = std::atof(q.text.c_str() + q.text.find("the call for ") + 13);
                const double put = std::atof(q.text.c_str() + q.text.find("the put for ") + 12);
                const int spot = numberAfter(q.text, "the stock is at ");
                check(q.answer == qp::formatOptionsNumber(std::abs(spot - strike) - call - put), "straddle profit recomputed: " + q.text);
                ++recomputed;
            }
            if (q.text.find("expires in the money?") != std::string::npos) {
                const double answer = std::atof(q.answer.c_str());
                for (const std::string& c : q.choices)
                    check(c == q.answer || std::abs(std::atof(c.c_str()) - answer) >= 8,
                          "no near-equal choice for a rough delta question: " + q.text);
            }
        }
        check(recomputed > 50, "options answers recomputed");
    }

    for (int p = 0; p < 50; ++p) {
        const auto paper = qp::generateOptionsPaper(rng);
        check(paper.size() == 20, "20 options questions");
        for (std::size_t i = 0; i < paper.size(); ++i)
            check(paper[i].tier == (i < 6 ? 1 : i < 14 ? 2 : 3), "options paper gets harder in tiers");
    }

    check(qp::callPayoff(110, 100) == 10 && qp::callPayoff(90, 100) == 0, "call payoff");
    check(qp::putPayoff(90, 100) == 10 && qp::putPayoff(110, 100) == 0, "put payoff");
    for (double s : {80.0, 100.0, 125.0})
        check(std::abs(qp::bsCall(s, 100, 0.3, 0.5) - qp::bsPut(s, 100, 0.3, 0.5) - (s - 100)) < 1e-9,
              "Black-Scholes prices satisfy put-call parity");
    for (double sigma : {0.1, 0.2, 0.3, 0.5})
        for (double t : {1.0 / 52, 1.0 / 12, 0.25, 1.0}) {
            if (sigma * std::sqrt(t) > 0.3)
                continue;
            const double exact = qp::bsCall(100, 100, sigma, t) + qp::bsPut(100, 100, sigma, t);
            check(std::abs(qp::straddleApprox(100, sigma, t) / exact - 1) < 0.02, "straddle rule within 2%");
        }
    for (double s : {60.0, 100.0, 150.0}) {
        const double d = qp::bsCallDelta(s, 100, 0.25, 0.5);
        check(d > 0 && d < 1, "call delta between 0 and 1");
    }
    check(std::abs(qp::bsCallDelta(100, 100, 0.1, 1.0 / 12) - 0.5) < 0.02, "at-the-money delta about 0.5");
    check(qp::formatOptionsNumber(-2.5) == "\xE2\x88\x92" "2.5", "options numbers use the minus sign");
    check(qp::formatOptionsNumber(7.0) == "7" && qp::formatOptionsNumber(0.35) == "0.35" && qp::formatOptionsNumber(-0.001) == "0",
          "options numbers drop trailing zeros");
}

void testBetting()
{
    check(std::abs(qp::kellyFraction(0.6, 1) - 0.2) < 1e-12, "Kelly at 60% even money is 20%");
    check(qp::kellyFraction(0.4, 1) == 0 && qp::kellyFraction(0.2, 3) == 0, "no Kelly stake without an edge");
    check(std::abs(qp::kellyFraction(0.3, 3) - (0.9 - 0.7) / 3) < 1e-12, "Kelly is edge over odds");
    for (double p : {0.3, 0.55, 0.7})
        for (double b : {0.8, 1.0, 3.0}) {
            const double f = qp::kellyFraction(p, b);
            if (f <= 0)
                continue;
            const double best = qp::expectedLogGrowth(p, b, f);
            for (double g = 0; g <= 0.6; g += 0.005)
                check(qp::expectedLogGrowth(p, b, g) <= best + 1e-12, "Kelly maximises expected log growth");
        }
    {
        const double f = qp::kellyFraction(0.53, 1);
        const double ratio = qp::expectedLogGrowth(0.53, 1, f / 2) / qp::expectedLogGrowth(0.53, 1, f);
        check(std::abs(ratio - 0.75) < 0.01, "half Kelly earns about 3/4 of the growth");
        check(qp::expectedLogGrowth(0.53, 1, 2 * f) < 0.01 * qp::expectedLogGrowth(0.53, 1, f) &&
              qp::expectedLogGrowth(0.53, 1, 2.2 * f) < 0, "twice Kelly earns nothing; more loses");
    }
    check(qp::betPayoutText(1) == "even money" && qp::betPayoutText(1.5) == "3 to 2" && qp::betPayoutText(0.8) == "4 to 5"
              && qp::betPayoutText(9) == "9 to 1", "payout wording");

    qp::Random rng(1000);
    for (int tier = 1; tier <= 3; ++tier)
        for (int i = 0; i < 2000; ++i) {
            const auto o = qp::generateBetOffer(rng, tier);
            check(o.tier == tier && o.p > 0 && o.p < 1 && !o.text.empty() && !o.working.empty(), "bet offer is well formed");
            const double edge = qp::betEdge(o.p, o.payout);
            const double f = qp::kellyFraction(o.p, o.payout);
            check(std::abs(edge) >= 0.02 - 1e-9 && std::abs(edge) <= 0.20 + 1e-9, "bet edges are small: " + o.text);
            check(f == 0 || (f >= 0.03 - 1e-9 && f <= 0.40 + 1e-9), "Kelly fractions between 3% and 40%: " + o.text);
        }
    // The simulated events win as often as the stated chance says.
    for (int tier = 2; tier <= 3; ++tier)
        for (int i = 0; i < 40; ++i) {
            const auto o = qp::generateBetOffer(rng, tier);
            int wins = 0;
            const int trials = 20000;
            for (int t = 0; t < trials; ++t)
                wins += qp::drawBetOutcome(o, rng) ? 1 : 0;
            check(std::abs(static_cast<double>(wins) / trials - o.p) < 0.015, "exact chance matches simulation: " + o.text);
        }

    for (int g = 0; g < 200; ++g) {
        qp::BettingGame kelly, idle;
        qp::Random a(g), b(g);
        kelly.start(a);
        idle.start(b);
        check(kelly.offers().size() == 20, "20 offers");
        int good = 0;
        for (const auto& o : kelly.offers())
            good += qp::kellyFraction(o.p, o.payout) > 0 ? 1 : 0;
        check(good >= 10 && good <= 13, "at least 10 favourable offers");
        for (std::size_t i = 0; i < kelly.offers().size(); ++i)
            for (std::size_t j = i + 1; j < kelly.offers().size(); ++j)
                check(kelly.offers()[i].text != kelly.offers()[j].text || kelly.offers()[i].payout != kelly.offers()[j].payout,
                      "no offer twice in a game: " + kelly.offers()[i].text);
        while (!kelly.finished()) {
            kelly.bet(qp::kellyFraction(kelly.offer().p, kelly.offer().payout), a);
            idle.bet(0, b);
        }
        check(kelly.round() == 20 && kelly.history().size() == 20, "20 rounds");
        check(std::abs(kelly.efficiency() - 100) < 1e-9, "always Kelly is 100% efficient");
        check(std::abs(kelly.bankroll() - kelly.kellyBankroll()) < 1e-6, "Kelly's bankroll tracks the Kelly bettor");
        check(idle.efficiency() == 0 && idle.bankroll() == 1000, "passing everything is 0% and keeps the bankroll");
        check(idle.passedGood() == good && idle.tookBad() == 0, "passes counted");
    }
    qp::BettingGame wild;
    wild.start(rng);
    while (!wild.finished()) {
        wild.bet(0.9, rng); // clamped to 50%
        check(wild.bankroll() > 0, "the bankroll never hits zero");
    }
    check(wild.history().front().fraction == qp::BettingGame::kMaxFraction, "stakes are capped at half the bankroll");
    check(wild.efficiency() < 0 && wild.overbets() > 0, "betting half every time destroys growth");
}

void testMultitask()
{
    qp::Random rng(180);
    for (int level = 1; level <= 3; ++level) {
        int trueCount = 0;
        for (int i = 0; i < 1000; ++i) {
            const auto e = qp::generateMtEquation(rng, level, 0);
            const int value = e.op == '+' ? e.a + e.b : e.op == '-' ? e.a - e.b : e.a * e.b;
            check(e.isTrue == (value == e.shown), "equation truth matches its sum: " + e.text);
            check(e.shown >= 0 && value >= 0, "equations stay non-negative: " + e.text);
            check(!e.text.empty() && e.text.find(" = " + std::to_string(e.shown)) != std::string::npos, "equation text shows the result");
            trueCount += e.isTrue ? 1 : 0;
        }
        check(trueCount > 420 && trueCount < 580, "about half the equations are true");
    }

    const double dt = 0.05;
    // Levels and gauges.
    {
        qp::Random r(1);
        qp::MultitaskSim sim;
        sim.start(r, 180);
        check(sim.level() == 1 && sim.gauges().size() == 2, "level 1 with two gauges");
        while (sim.time() < 59.9)
            sim.step(dt, r);
        check(sim.level() == 1 && !sim.alertVisible(), "still level 1 before a minute");
        while (sim.time() < 61)
            sim.step(dt, r);
        check(sim.level() == 2 && sim.gauges().size() == 3, "level 2 after a minute, with three gauges");
        while (sim.time() < 119.9)
            sim.step(dt, r);
        check(sim.alertMiss() + sim.alertHits() + sim.alertFalse() == 0, "no alerts before level 3");
        while (sim.time() < 121)
            sim.step(dt, r);
        check(sim.level() == 3, "level 3 after two minutes");
        while (!sim.finished())
            sim.step(dt, r);
        check(std::abs(sim.time() - 180) < 1e-9, "the simulation stops at its duration");
        check(sim.score() < 0 && sim.mathMissed() > 20 && sim.mathCorrect() == 0, "an idle player loses points");
        check(sim.inBandPercent() < 80, "untended gauges drift out of their band");
        check(sim.buckets().size() == 12, "one bucket per 15 seconds");
        double total = 0;
        for (const auto& b : sim.buckets())
            total += b.mathPoints - b.gaugePenalty + b.alertPoints;
        check(std::abs(total - sim.score()) < 1e-6, "buckets add up to the score");
    }

    // A scripted player who answers right, fixes gauges at once and taps only the target letter.
    for (int seed = 0; seed < 10; ++seed) {
        qp::Random a(seed), b(seed);
        qp::MultitaskSim good, idle;
        good.start(a, 180);
        idle.start(b, 180);
        while (!good.finished()) {
            good.step(dt, a);
            if (good.time() - good.equation().shownAt >= 1.5)
                good.answer(good.equation().isTrue, a);
            for (int i = 0; i < static_cast<int>(good.gauges().size()); ++i)
                if (good.gauges()[static_cast<std::size_t>(i)].outOfBand)
                    good.tapGauge(i);
            if (good.alertVisible() && good.alertLetter() == good.targetLetter())
                good.tapAlert();
        }
        while (!idle.finished())
            idle.step(dt, b);
        check(good.mathWrong() == 0 && good.mathMissed() == 0 && good.mathCorrect() > 100, "the scripted player gets every equation");
        check(good.alertFalse() == 0 && good.alertMiss() == 0 && good.wastedTaps() == 0, "the scripted player makes no slips");
        check(good.inBandPercent() > 95, "tended gauges stay in band");
        check(good.score() > 0 && good.score() > idle.score(), "the scripted player beats the idle one");
    }

    // Wasted taps and false alarms cost points.
    {
        qp::Random r(3);
        qp::MultitaskSim sim;
        sim.start(r, 180);
        const double before = sim.score();
        check(!sim.tapGauge(0) && sim.wastedTaps() == 1 && sim.score() == before + qp::kMtWastedTap, "tapping an in-band gauge is wasted");
        check(!sim.tapAlert() && sim.alertFalse() == 0, "tapping ALERT with nothing showing does nothing");
    }

    // Gauges need tending more often at each level, but never so often that nothing else gets done: a player
    // who fixes them at once taps a gauge every 1.5 to 6 seconds on average across the gauges.
    {
        double fixes[3] = {0, 0, 0};
        const int games = 40;
        for (int g = 0; g < games; ++g) {
            qp::Random r(500 + g);
            qp::MultitaskSim sim;
            sim.start(r, 180);
            while (!sim.finished()) {
                sim.step(1.0 / 30, r);
                for (int i = 0; i < static_cast<int>(sim.gauges().size()); ++i)
                    if (sim.gauges()[static_cast<std::size_t>(i)].outOfBand && sim.tapGauge(i))
                        fixes[sim.level() - 1] += 1;
            }
        }
        for (double& f : fixes)
            f /= games; // per minute
        check(fixes[0] < fixes[1] && fixes[1] < fixes[2], "gauges drift faster at each level");
        check(fixes[0] > 6 && fixes[2] < 40, "gauge drift is neither idle nor frantic");
    }

    // Same seed, same steps, same game.
    {
        qp::Random a(42), b(42);
        qp::MultitaskSim x, y;
        x.start(a, 180);
        y.start(b, 180);
        while (!x.finished()) {
            x.step(1.0 / 30, a);
            y.step(1.0 / 30, b);
            if (x.time() - x.equation().shownAt > 2) {
                x.answer(true, a);
                y.answer(true, b);
            }
        }
        check(x.score() == y.score() && x.equation().text == y.equation().text && x.mathCorrect() == y.mathCorrect(),
              "the simulation is reproducible");
    }
}

// Replays "1. Limit BUY 1,500 @ 25.41", "2. Market SELL 700" or "3. Cancel 500 of the bid @ 25.40" on `book`.
// False when the text does not parse or a cancel names a level (or more size) that the book does not have.
bool replayBookEvent(qp::OrderBook& book, const std::string& event)
{
    std::string text = event.substr(event.find(". ") + 2);
    const auto number = [](const std::string& s) {
        std::string digits;
        for (char c : s)
            if (std::isdigit(static_cast<unsigned char>(c)))
                digits += c;
        return std::atoi(digits.c_str());
    };
    const std::size_t at = text.find(" @ ");
    const int price = at == std::string::npos ? 0 : number(text.substr(at + 3));
    if (text.rfind("Market ", 0) == 0) {
        const bool buy = text.find("BUY") != std::string::npos;
        book = qp::applyMarket(book, buy ? qp::Side::Buy : qp::Side::Sell, number(text.substr(text.find(' ', 7))));
        return true;
    }
    if (text.rfind("Limit ", 0) == 0 && at != std::string::npos) {
        const bool buy = text.find("BUY") != std::string::npos;
        const std::size_t sizeAt = text.find(' ', 6);
        book = qp::applyLimit(book, buy ? qp::Side::Buy : qp::Side::Sell, price, number(text.substr(sizeAt, at - sizeAt)));
        return true;
    }
    if (text.rfind("Cancel ", 0) == 0 && at != std::string::npos) {
        const bool bid = text.find("of the bid") != std::string::npos;
        const int quantity = number(text.substr(7, text.find(" of the") - 7));
        const auto& levels = bid ? book.bids : book.asks;
        bool found = false;
        for (const auto& l : levels)
            found = found || (l.price == price && l.size >= quantity);
        if (!found)
            return false;
        book = qp::applyCancel(book, bid ? qp::Side::Buy : qp::Side::Sell, price, quantity);
        return true;
    }
    return false;
}

std::string withThousands(int n)
{
    std::string s = std::to_string(n);
    for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3)
        s.insert(static_cast<std::size_t>(i), ",");
    return s;
}

void testOrderBook()
{
    qp::OrderBook book;
    book.bids = {{2540, 600}, {2539, 300}, {2538, 500}};
    book.asks = {{2542, 200}, {2543, 300}, {2544, 400}};
    check(book.valid() && book.spread() == 2 && book.mid() == 2541, "book spread and mid");

    const qp::SweepResult r = qp::sweep(book, qp::Side::Buy, 600);
    check(r.fills.size() == 3 && r.fills[0].price == 2542 && r.fills[0].size == 200 && r.fills[1].size == 300
              && r.fills[2].price == 2544 && r.fills[2].size == 100 && r.filled == 600,
          "a market buy sweeps the asks from the best outward");
    check(std::abs(r.vwap - (2542.0 * 200 + 2543.0 * 300 + 2544.0 * 100) / 600) < 1e-9 && r.lastPrice == 2544, "sweep VWAP and last price");

    const qp::OrderBook m = qp::applyMarket(book, qp::Side::Buy, 200);
    check(m.bestAsk() == 2543 && m.asks.size() == 2 && m.valid(), "a market buy for the best ask size removes the level");

    std::vector<qp::Fill> fills;
    const qp::OrderBook l = qp::applyLimit(book, qp::Side::Buy, 2543, 600, &fills);
    check(fills.size() == 2 && fills[0].size == 200 && fills[1].size == 300, "a marketable limit trades first");
    check(l.bestBid() == 2543 && l.bids.front().size == 100 && l.bestAsk() == 2544 && l.valid(), "the rest of a marketable limit rests");
    const qp::OrderBook joined = qp::applyLimit(book, qp::Side::Sell, 2542, 300);
    check(joined.asks.front().size == 500 && joined.bestAsk() == 2542, "a limit at the best ask joins it");

    const qp::OrderBook c = qp::applyCancel(book, qp::Side::Buy, 2540, 600);
    check(c.bestBid() == 2539 && c.bids.size() == 2, "cancelling a whole level removes it");
    check(qp::applyCancel(book, qp::Side::Sell, 2543, 100).asks[1].size == 200, "a partial cancel shrinks the level");

    check(std::abs(qp::microprice(book) - 2541.5) < 1e-9, "microprice leans to the side with less size");
    check(std::abs(qp::topImbalance(book) - 0.75) < 1e-12, "top-of-book imbalance");

    const std::vector<qp::TapePrint> tape = {{2542, 300, true}, {2540, 100, false}, {2542, 200, true}, {2541, 400, false}};
    check(std::abs(qp::tapeVwap(tape) - (2542.0 * 500 + 2540.0 * 100 + 2541.0 * 400) / 1000) < 1e-9, "tape VWAP");
    check(qp::formatCents(2541) == "25.41" && qp::formatCents(1000) == "10.00" && qp::formatCents(5) == "0.05", "cents format as dollars");
    check(qp::formatPrice(2541.5, 3) == "25.415" && qp::formatPrice(2540.25, 4) == "25.4025" && qp::formatPrice(-150, 2) == "\xE2\x88\x92" "1.50",
          "prices with fixed decimals");
    check(qp::describeBook(book) == "Asks 25.44\xC3\x97" "400, 25.43\xC3\x97" "300, 25.42\xC3\x97" "200 | Bids 25.40\xC3\x97" "600, 25.39\xC3\x97"
                                    "300, 25.38\xC3\x97" "500",
          "describe a book");

    qp::Random rng(2028);
    for (int cat = 0; cat < qp::kBookCategoryCount; ++cat) {
        const auto category = static_cast<qp::BookCategory>(cat);
        for (int i = 0; i < 300; ++i) {
            const auto q = qp::generateBookQuestion(rng, category);
            check(q.category == category && q.tier == qp::bookCategoryTier(category), "book question category");
            check(!q.text.empty() && !q.explanation.empty(), "book question has text and working: " + q.text);
            check(q.choices.size() == 5, "five book choices: " + q.text);
            check(q.correct >= 0 && q.correct < 5 && q.choices[static_cast<std::size_t>(q.correct)] == q.answer,
                  "book answer among the choices: " + q.text);
            for (std::size_t a = 0; a < q.choices.size(); ++a)
                for (std::size_t b = a + 1; b < q.choices.size(); ++b)
                    check(q.choices[a] != q.choices[b], "book choices are distinct: " + q.text);
            check(q.book.valid() && q.book.bids.size() == 4 && q.book.asks.size() == 4, "the book shown is valid: " + q.text);
            // The sweep templates that start "A market BUY/SELL order for N lots", and every slippage one.
            if ((category == qp::BookCategory::Sweep && q.variant <= 5) || category == qp::BookCategory::Slippage) {
                const std::size_t at = q.text.find(category == qp::BookCategory::Sweep ? "order for " : "You ");
                const std::string rest = q.text.substr(at);
                const std::size_t digits = rest.find_first_of("0123456789");
                std::string number;
                for (std::size_t k = digits; k < rest.size() && (std::isdigit(static_cast<unsigned char>(rest[k])) || rest[k] == ','); ++k)
                    if (rest[k] != ',')
                        number += rest[k];
                const int qty = std::atoi(number.c_str());
                const bool buy = q.text.find("BUY") != std::string::npos || q.text.rfind("You buy", 0) == 0;
                int depth = 0, top = 0;
                const auto& levels = buy ? q.book.asks : q.book.bids;
                for (std::size_t k = 0; k < levels.size(); ++k) {
                    depth += levels[k].size;
                    if (k < 3)
                        top += levels[k].size;
                }
                check(qty > levels[0].size && qty < depth && qty < top, "a sweep crosses levels but stays in the top three: " + q.text);
            }
            if (category == qp::BookCategory::Tape)
                check(q.tape.size() >= 5 && q.tape.size() <= 6, "five or six prints on the tape");
            if (category == qp::BookCategory::MultiEvent) {
                check(q.events.size() >= 2 && q.events.size() <= 3, "two or three events");
                // Small screens show three levels a side: the events must play out on those alone.
                qp::OrderBook shown = q.book;
                shown.bids.resize(3);
                shown.asks.resize(3);
                bool ok = true;
                for (const std::string& e : q.events)
                    ok = ok && replayBookEvent(shown, e) && shown.valid();
                check(ok, "order sequence playable on the top three levels: " + q.events.back());
                if (ok) {
                    std::string expected;
                    if (q.text.find("the mid price") != std::string::npos)
                        expected = qp::formatPrice(shown.mid(), shown.spread() % 2 == 0 ? 2 : 3);
                    else if (q.text.find("size at the best bid") != std::string::npos)
                        expected = withThousands(shown.bids.front().size) + " lots";
                    else if (q.text.find("size at the best ask") != std::string::npos)
                        expected = withThousands(shown.asks.front().size) + " lots";
                    else if (q.text.find("spread") != std::string::npos)
                        expected = std::to_string(shown.spread()) + "\xC2\xA2";
                    else if (q.text.find("best bid") != std::string::npos)
                        expected = qp::formatCents(shown.bestBid());
                    else
                        expected = qp::formatCents(shown.bestAsk());
                    check(q.answer == expected, "order sequence answer from the top three levels: " + q.text);
                }
            }
        }
    }

    // Random order flow keeps the book valid.
    for (int i = 0; i < 2000; ++i) {
        qp::OrderBook b = qp::generateBookQuestion(rng, qp::BookCategory::MultiEvent).book;
        for (int step = 0; step < 3; ++step) {
            const qp::Side side = rng.chance(0.5) ? qp::Side::Buy : qp::Side::Sell;
            const auto& opp = side == qp::Side::Buy ? b.asks : b.bids;
            const auto& own = side == qp::Side::Buy ? b.bids : b.asks;
            switch (rng.uniformInt(0, 2)) {
            case 0: { // limit, sometimes marketable
                const int p = opp.front().price + (side == qp::Side::Buy ? 1 : -1) * rng.uniformInt(-3, 1);
                b = qp::applyLimit(b, side, p, 100 * rng.uniformInt(1, 20));
                break;
            }
            case 1: {
                int depth = 0;
                for (const auto& l : opp)
                    depth += l.size;
                if (depth > 100)
                    b = qp::applyMarket(b, side, 100 * rng.uniformInt(1, depth / 100 - 1));
                break;
            }
            default:
                if (own.size() > 1) {
                    const auto& l = own[static_cast<std::size_t>(rng.uniformInt(0, static_cast<int>(own.size()) - 1))];
                    b = qp::applyCancel(b, side, l.price, 100 * rng.uniformInt(1, l.size / 100));
                }
            }
            if (b.bids.empty() || b.asks.empty())
                break;
            check(b.valid(), "random order flow keeps the book valid");
        }
    }

    for (int p = 0; p < 50; ++p) {
        const auto paper = qp::generateBookPaper(rng);
        check(paper.size() == 20, "20 order book questions");
        for (std::size_t i = 0; i < paper.size(); ++i) {
            check(paper[i].tier == (i < 6 ? 1 : i < 14 ? 2 : 3), "order book paper gets harder in tiers");
            check(i == 0 || paper[i].tier >= paper[i - 1].tier, "order book tiers never go down");
        }
    }
}

void testFermi()
{
    const auto parsed = [](const char* text, double expected) {
        const auto v = qp::parseQuantity(text);
        return v.has_value() && std::abs(*v - expected) <= 1e-9 * expected;
    };
    check(parsed("2.5M", 2.5e6) && parsed("40k", 4e4) && parsed("40K", 4e4) && parsed("1,200", 1200) && parsed("3B", 3e9)
              && parsed("1.5T", 1.5e12) && parsed("0.95", 0.95) && parsed(" 7 ", 7) && parsed("2.5m", 2.5e6) && parsed("6t", 6e12),
          "parse quantities with suffixes");
    for (const char* bad : {"", "k", "-3", "0", "2.5MM", "abc", "1.2.3", "0.0", "M5", "1 000", " "})
        check(!qp::parseQuantity(bad).has_value(), std::string("reject quantity '") + bad + "'");

    check(qp::formatQuantity(1234567) == "1.23M" && qp::formatQuantity(999) == "999" && qp::formatQuantity(9.81) == "9.81"
              && qp::formatQuantity(1e12) == "1T" && qp::formatQuantity(42.195) == "42.2" && qp::formatQuantity(0.0123) == "0.0123"
              && qp::formatQuantity(999950) == "1M" && qp::formatQuantity(384400) == "384k" && qp::formatQuantity(2.5e9) == "2.5B"
              && qp::formatQuantity(1000) == "1k" && qp::formatQuantity(99.96) == "100",
          "format quantities to three significant figures");
    check(qp::formatFull(331449281) == "331,449,281" && qp::formatFull(9.80665) == "9.80665" && qp::formatFull(42.195) == "42.195"
              && qp::formatFull(5.0) == "5" && qp::formatFull(9461000000000) == "9,461,000,000,000",
          "format quantities in full");

    const auto points = [](double bid, double ask, double truth) { return qp::scoreFermiQuote(bid, ask, truth).points; };
    check(points(1, 2, 1.5) == 90 && points(1, 3, 2) == 84 && points(1, 10, 5) == 67 && points(1, 100, 50) == 33, "Fermi points for hits");
    check(points(1, 1000, 50) == 0, "a market 1,000 wide scores nothing");
    const auto exact = qp::scoreFermiQuote(5, 5, 5);
    check(exact.points == 100 && exact.hit && exact.quoted, "a zero-width hit scores 100");
    const auto above = qp::scoreFermiQuote(1, 2, 4);
    check(above.points == 0 && !above.hit && std::abs(above.missDecades - std::log10(2.0)) < 1e-12, "missing by a factor of 2 scores 0");
    check(points(1, 2, 2.2) == 76, "missing by 10% still scores 76");
    check(points(1, 2, 2.4) == 64 && points(1, 2, 3) == 31, "missing by 20% scores 64, by 50% scores 31");
    check(points(1, 2, 8) == 0, "missing by a factor of 4 scores nothing");
    check(qp::scoreFermiQuote(2, 4, 2).hit && qp::scoreFermiQuote(2, 4, 4).hit, "the bid and the ask count as inside");
    for (double w : {1.5, 2.0, 4.0, 10.0})
        check(points(10 / w, 10 * w, 10) <= points(10 / std::sqrt(w), 10 * std::sqrt(w), 10), "widening a hit never helps");

    // Properness: with log10(truth) ~ N(0, 0.3), quoting the 10th-90th percentiles (the 80% range, as alpha = 0.2)
    // beats narrower and wider ranges.
    {
        qp::Random r(42);
        const double sd = 0.3;
        double p1090 = 0, p2575 = 0, p0595 = 0;
        const int samples = 20000;
        for (int i = 0; i < samples; ++i) {
            const double truth = std::pow(10.0, r.normal(0, sd));
            const auto pen = [&](double z) { return qp::scoreFermiQuote(std::pow(10.0, -z * sd), std::pow(10.0, z * sd), truth).penalty; };
            p1090 += pen(1.2816);
            p2575 += pen(0.6745);
            p0595 += pen(1.6449);
        }
        check(p1090 < p2575 && p1090 < p0595, "the 80% range minimises the expected penalty");
    }

    qp::Random rng(99);
    for (int tier = 1; tier <= 3; ++tier)
        for (int i = 0; i < 1000; ++i) {
            const auto q = qp::generateFermiComputed(rng, tier);
            check(std::isfinite(q.truth) && q.truth > 0 && q.truth < 1e15, "computed Fermi truth in range: " + q.prompt);
            check(!q.explanation.empty() && !q.prompt.empty() && !q.category.empty() && q.computed && q.tier == tier,
                  "computed Fermi question complete: " + q.prompt);
        }
    check(qp::fermiChoose(49, 6) == 13983816, "C(49, 6)");
    check(std::abs(qp::fermiChoose(40, 20) / 137846528820.0 - 1) < 1e-9, "C(40, 20)");
    check(qp::fermiFactorial(15) == 1307674368000.0, "15!");
    check(std::abs(qp::couponCollector(6) - 14.7) < 1e-9, "coupon collector for a die");
    {
        bool sawCoin = false;
        for (int i = 0; i < 3000 && !sawCoin; ++i) {
            const auto q = qp::generateFermiComputed(rng, 3);
            if (q.prompt == "Expected tosses of a fair coin until 10 heads in a row") {
                check(q.truth == 2046, "ten heads in a row take 2,046 tosses on average");
                sawCoin = true;
            }
        }
        check(sawCoin, "the coin-run question comes up");
    }

    const auto& facts = qp::fermiFacts();
    check(facts.size() == 36, "36 Fermi facts");
    for (std::size_t i = 0; i < facts.size(); ++i) {
        check(facts[i].truth > 0 && !facts[i].unit.empty() && !facts[i].category.empty() && !facts[i].computed, "Fermi fact complete: " + facts[i].prompt);
        for (std::size_t j = i + 1; j < facts.size(); ++j)
            check(facts[i].prompt != facts[j].prompt, "Fermi fact prompts are unique");
    }
    const auto factTruth = [&](const std::string& start) {
        for (const auto& f : facts)
            if (f.prompt.rfind(start, 0) == 0)
                return f.truth;
        return -1.0;
    };
    check(factTruth("Height of Mount Everest") == 8849 && factTruth("Speed of light") == 299792 && factTruth("Keys on a standard") == 88,
          "Fermi fact spot checks");

    for (int p = 0; p < 200; ++p) {
        const auto paper = qp::generateFermiPaper(rng);
        check(paper.size() == 10, "ten Fermi questions");
        const int tiers[10] = {1, 0, 1, 0, 2, 2, 0, 3, 0, 3};
        for (std::size_t i = 0; i < paper.size(); ++i)
            check(paper[i].computed == (tiers[i] != 0) && paper[i].tier == tiers[i], "Fermi paper order");
        check(paper[1].prompt != paper[3].prompt && paper[1].prompt != paper[6].prompt && paper[1].prompt != paper[8].prompt
                  && paper[3].prompt != paper[6].prompt && paper[3].prompt != paper[8].prompt && paper[6].prompt != paper[8].prompt,
              "four different facts");
    }

    {
        qp::Random r(5);
        qp::FermiGame g;
        check(!g.quote(1, 2), "no quotes before the start");
        g.start(r);
        check(!g.quote(0, 5) && !g.quote(5, 4) && !g.quote(-1, 2) && !g.quote(std::nan(""), 2) && g.round() == 0, "invalid quotes do not count");
        g.timeout();
        check(g.round() == 1 && g.total() == 0 && g.hits() == 0 && g.quotedCount() == 0 && !g.history()[0].score.quoted, "a timeout scores 0");
        while (!g.finished())
            g.quote(g.current().truth / 1.5, g.current().truth * 1.5);
        g.timeout();
        check(g.round() == 10 && g.hits() == 9 && g.quotedCount() == 9, "ten rounds, then nothing more");
        int sum = 0;
        for (const auto& round : g.history())
            sum += round.score.points;
        check(g.total() == sum, "total is the sum of the points");
        check(std::abs(g.medianWidthFactor() - 2.25) < 1e-9, "median width");
    }
    {
        qp::Random r(6);
        qp::FermiGame g;
        g.start(r);
        while (!g.finished()) {
            const double t = g.current().truth;
            check(g.quote(t / 1.5, t * 1.5), "quote accepted");
            const int pts = g.history().back().score.points;
            check(pts == 88, "a 1.5x market either side scores 88");
        }
        check(g.hits() == 10 && g.total() == 880, "always inside");
    }
}

void testRandom()
{
    {
        qp::Random r(5489);
        std::uint64_t v = 0;
        for (int i = 0; i < 10000; ++i)
            v = r.next();
        check(v == 9981545732273789042ULL, "mt19937_64 10,000th output");
    }
    qp::Random r(1);
    check(r.uniformInt(3, 3) == 3, "single-value range");
    bool swappedOk = true;
    for (int i = 0; i < 1000; ++i) {
        const int v = r.uniformInt(9, 4);
        swappedOk = swappedOk && v >= 4 && v <= 9;
    }
    check(swappedOk, "swapped bounds are allowed");
    int buckets[6] = {0, 0, 0, 0, 0, 0};
    for (int i = 0; i < 60000; ++i) {
        const int v = r.uniformInt(0, 5);
        if (v >= 0 && v <= 5)
            ++buckets[v];
    }
    bool even = true;
    for (int b : buckets)
        even = even && b >= 9000 && b <= 11000;
    check(even, "uniformInt is roughly uniform");
    bool fullRange = true;
    for (int i = 0; i < 1000; ++i) {
        r.uniformInt(INT_MIN, INT_MAX);
        r.uniformLong(LLONG_MIN, LLONG_MAX);
        const long long n = r.uniformLong(LLONG_MIN, LLONG_MIN + 2);
        fullRange = fullRange && n >= LLONG_MIN && n <= LLONG_MIN + 2;
        const int m = r.uniformInt(INT_MAX - 1, INT_MAX);
        fullRange = fullRange && m >= INT_MAX - 1;
    }
    check(fullRange, "extreme ranges");
    bool unitOk = true;
    double sum = 0.0;
    for (int i = 0; i < 10000; ++i) {
        const double u = r.uniformReal();
        unitOk = unitOk && u >= 0.0 && u < 1.0;
        sum += u;
    }
    check(unitOk && std::abs(sum / 10000 - 0.5) < 0.02, "uniformReal in [0, 1)");
    double nsum = 0.0, nsq = 0.0;
    for (int i = 0; i < 20000; ++i) {
        const double z = r.normal(2.0, 3.0);
        nsum += z;
        nsq += z * z;
    }
    const double mean = nsum / 20000, var = nsq / 20000 - mean * mean;
    check(std::abs(mean - 2.0) < 0.1 && std::abs(std::sqrt(var) - 3.0) < 0.1, "normal mean and spread");
    check(r.normal(4.0, 0.0) == 4.0, "zero spread gives the mean");
    std::vector<int> items(50);
    for (int i = 0; i < 50; ++i)
        items[static_cast<std::size_t>(i)] = i;
    r.shuffle(items.begin(), items.end());
    std::vector<int> sorted = items;
    std::sort(sorted.begin(), sorted.end());
    bool perm = true;
    for (int i = 0; i < 50; ++i)
        perm = perm && sorted[static_cast<std::size_t>(i)] == i;
    check(perm, "shuffle is a permutation");

    qp::Random a(77), b(77);
    bool same = true;
    for (int i = 0; i < 200; ++i) {
        same = same && a.next() == b.next() && a.uniformInt(-5, 100) == b.uniformInt(-5, 100)
               && a.uniformLong(0, 1000000000000LL) == b.uniformLong(0, 1000000000000LL)
               && a.uniformReal(-2, 2) == b.uniformReal(-2, 2) && a.normal(0, 1) == b.normal(0, 1)
               && a.chance(0.3) == b.chance(0.3) && a.pick(items) == b.pick(items);
        std::vector<int> x = items, y = items;
        a.shuffle(x.begin(), x.end());
        b.shuffle(y.begin(), y.end());
        same = same && x == y;
    }
    check(same, "same seed, same draws");
}

void testCalendar()
{
    check(qp::dayNumber(1970, 1, 1) == 0, "epoch is day 0");
    check(qp::dayNumber(1969, 12, 31) == -1, "the day before is -1");
    check(qp::dayNumber(2000, 3, 1) == 11017, "2000-03-01");
    check(qp::dayNumber(2024, 2, 29) == 19782, "2024-02-29");
    check(qp::dayNumber(2026, 12, 11) == 20798, "2026-12-11");
    check(qp::dayNumber(2027, 1, 1) == 20819, "2027-01-01");
    bool roundTrip = true;
    for (int d = -1000; d <= 40000; ++d) {
        const auto parsed = qp::parseIsoDate(qp::isoDate(d));
        roundTrip = roundTrip && parsed && *parsed == d;
    }
    check(roundTrip, "isoDate and parseIsoDate round trip");
    check(qp::isoDate(20798) == "2026-12-11", "isoDate format");
    for (const char* bad : {"2026-02-30", "2023-02-29", "2026-13-01", "2026-1-01", "", "2026-12-11T10:00", "abcd-ef-gh",
                            "2026-00-10", "2026-12-00", "2026/12/11"})
        check(!qp::parseIsoDate(bad).has_value(), std::string("reject date ") + bad);
    check(qp::parseIsoDate("2024-02-29") == 19782, "leap day parses");
    check(qp::parseIsoDate("2000-02-29").has_value() && !qp::parseIsoDate("1900-02-29").has_value(), "century leap years");
    check(qp::weekday(20798) == 5, "2026-12-11 is a Friday");
    check(qp::weekday(-1) == 3, "1969-12-31 was a Wednesday");
    check(qp::weekday(0) == 4, "1970-01-01 was a Thursday");
}

void testStreak()
{
    const int t = 20798;
    auto s = qp::computeStreak({}, t);
    check(s.current == 0 && s.best == 0 && s.days == 0 && !s.doneToday, "no days, no streak");
    s = qp::computeStreak({t}, t);
    check(s.current == 1 && s.best == 1 && s.days == 1 && s.doneToday, "today only");
    s = qp::computeStreak({t - 1, t - 2}, t);
    check(s.current == 2 && !s.doneToday, "a streak lasts until the end of today");
    s = qp::computeStreak({t - 2}, t);
    check(s.current == 0 && s.best == 1, "a missed day breaks the streak");
    s = qp::computeStreak({t, t, t - 1}, t);
    check(s.current == 2 && s.days == 2, "repeats count once");
    s = qp::computeStreak({t + 3}, t);
    check(s.current == 0 && s.days == 0 && s.best == 0, "future days are ignored");
    s = qp::computeStreak({t - 10, t - 9, t - 8, t - 7, t - 6, t - 1, t}, t);
    check(s.current == 2 && s.best == 5 && s.days == 7 && s.doneToday, "best run kept");
}

void testLeitner()
{
    const int t = 20798;
    check(qp::leitnerInterval(1) == 1 && qp::leitnerInterval(2) == 3 && qp::leitnerInterval(3) == 7
              && qp::leitnerInterval(4) == 0 && qp::leitnerInterval(0) == 0,
          "intervals 1, 3, 7");
    qp::LeitnerState s = qp::leitnerNew(t);
    check(s.box == 1 && s.due == t + 1 && s.created == t && s.lastSeen == t, "a new card is due tomorrow");
    check(!qp::leitnerDue(s, t) && qp::leitnerDue(s, t + 1) && qp::leitnerDue(s, t + 5), "due from its day on");
    qp::leitnerReview(s, qp::ReviewOutcome::Correct, t + 1);
    check(s.box == 2 && s.due == t + 4 && s.reviews == 1 && s.lastSeen == t + 1, "right: box 2, back in 3 days");
    qp::leitnerReview(s, qp::ReviewOutcome::Correct, t + 4);
    check(s.box == 3 && s.due == t + 11, "right again: box 3, back in 7 days");
    qp::LeitnerState wrong = s;
    qp::leitnerReview(s, qp::ReviewOutcome::Correct, t + 11);
    check(s.box == qp::kLeitnerRetired && !qp::leitnerDue(s, t + 1000), "right from box 3: retired");
    qp::leitnerReview(wrong, qp::ReviewOutcome::Wrong, t + 11);
    check(wrong.box == 1 && wrong.due == t + 12 && wrong.lapses == 1, "wrong: back to box 1");
    qp::LeitnerState close = qp::leitnerNew(t);
    qp::leitnerReview(close, qp::ReviewOutcome::Correct, t + 1);
    qp::leitnerReview(close, qp::ReviewOutcome::Close, t + 4);
    check(close.box == 2 && close.due == t + 7 && close.lapses == 0, "close keeps the box");
    qp::leitnerRelapse(s, t + 20);
    check(s.box == 1 && s.due == t + 21 && s.lapses == 1, "a retired card missed again comes back");
    qp::LeitnerState fresh = qp::leitnerNew(t);
    qp::leitnerRelapse(fresh, t);
    check(fresh.lapses == 0 && fresh.box == 1, "relapse from box 1 is no lapse");

    std::vector<qp::LeitnerState> cards(6);
    cards[0] = {1, t, t - 5, t - 5, 0, 0};
    cards[1] = {2, t - 2, t - 9, t - 3, 0, 1};
    cards[2] = {1, t - 2, t - 4, t - 3, 0, 1};
    cards[3] = {3, t + 1, t - 20, t - 6, 0, 2};
    cards[4] = {4, 0, t - 30, t - 10, 0, 3};
    cards[5] = {1, t - 2, t - 4, t - 3, 0, 1};
    const auto queue = qp::leitnerQueue(cards, t, 10);
    check(queue == std::vector<std::size_t>({2, 5, 1, 0}), "queue: most overdue, then lower box, older, index");
    check(qp::leitnerQueue(cards, t, 2) == std::vector<std::size_t>({2, 5}), "queue limit");
    check(qp::leitnerEvict(cards, 6).empty(), "nothing to evict under the cap");
    cards.push_back({4, 0, t - 1, t - 12, 0, 3});
    const auto evict = qp::leitnerEvict(cards, 4);
    check(evict == std::vector<std::size_t>({6, 4, 3}), "evict retired (least recently seen) then oldest");
}

bool validChoice(const qp::DrillItem& d)
{
    if (d.choices.size() != 5 || d.correct < 0 || d.correct >= 5 || d.prompt.empty())
        return false;
    std::set<std::string> distinct(d.choices.begin(), d.choices.end());
    return distinct.size() == 5 && d.choices[static_cast<std::size_t>(d.correct)] == d.answer;
}

void testDrill()
{
    qp::DrillItem c;
    c.kind = qp::DrillKind::Choice;
    c.choices = {"a", "b", "c", "d", "e"};
    c.correct = 2;
    check(qp::gradeChoice(c, 2) == qp::DrillGrade::Correct && qp::gradeChoice(c, 1) == qp::DrillGrade::Wrong
              && qp::gradeChoice(c, 5) == qp::DrillGrade::Wrong && qp::gradeChoice(c, -1) == qp::DrillGrade::Wrong,
          "gradeChoice");
    check(qp::gradeTyped(c, "2") == qp::DrillGrade::Wrong, "typing is wrong for a choice question");

    qp::DrillItem n;
    n.kind = qp::DrillKind::Integer;
    n.value = -7;
    check(qp::gradeTyped(n, "\xE2\x88\x92" "7") == qp::DrillGrade::Correct && qp::gradeTyped(n, "-7") == qp::DrillGrade::Correct,
          "both minus signs");
    check(qp::gradeTyped(n, "7") == qp::DrillGrade::Wrong && qp::gradeTyped(n, "-7.5") == qp::DrillGrade::Wrong, "integers exact");
    n.value = 7;
    check(qp::gradeTyped(n, "7.0") == qp::DrillGrade::Correct, "7.0 is 7");
    check(qp::gradeTyped(n, "") == qp::DrillGrade::Wrong && qp::gradeTyped(n, "abc") == qp::DrillGrade::Wrong, "empty and garbage");

    qp::DrillItem e;
    e.kind = qp::DrillKind::Estimate;
    e.value = 40;
    e.tight = 2;
    e.loose = 5;
    e.percent = true;
    check(qp::gradeTyped(e, "41.5") == qp::DrillGrade::Correct && qp::gradeTyped(e, "38") == qp::DrillGrade::Correct, "within tight");
    check(qp::gradeTyped(e, "44") == qp::DrillGrade::Close && qp::gradeTyped(e, "35") == qp::DrillGrade::Close, "within loose");
    check(qp::gradeTyped(e, "41%") == qp::DrillGrade::Correct && qp::gradeTyped(e, "44 %") == qp::DrillGrade::Close
              && qp::gradeTyped(e, "0.4") == qp::DrillGrade::Wrong,
          "a typed % sign keeps a percentage in percent");
    check(qp::gradeTyped(e, "46") == qp::DrillGrade::Wrong && qp::gradeTyped(e, "") == qp::DrillGrade::Wrong, "beyond loose");
    check(qp::drillPoints(qp::DrillGrade::Correct) == 1.0 && qp::drillPoints(qp::DrillGrade::Close) == 0.5
              && qp::drillPoints(qp::DrillGrade::Wrong) == 0.0 && qp::drillPoints(qp::DrillGrade::Skipped) == 0.0,
          "points");
    check(qp::formatDrillNumber(-0.5) == "\xE2\x88\x92" "0.5", "negative numbers");
    check(qp::formatDrillNumber(12.345) == "12.35" && qp::formatDrillNumber(150) == "150" && qp::formatDrillNumber(0.125) == "0.125"
              && qp::formatDrillNumber(123.45) == "123.5" && qp::formatDrillNumber(-0.0001) == "0",
          "decimals by size");

    qp::Random rng(2026);
    bool ok = true;
    qp::ArithmeticGenerator gen;
    for (int i = 0; i < 300; ++i) {
        const auto d = qp::drillFromArithmetic(gen.next(rng));
        ok = ok && d.kind == qp::DrillKind::Integer && !d.prompt.empty() && d.game == "zetamac"
             && qp::gradeTyped(d, d.answer) == qp::DrillGrade::Correct;
    }
    check(ok, "arithmetic drills");
    ok = true;
    for (int i = 0; i < 300; ++i) {
        const auto d = qp::drillFromEighty(qp::generateEightyQuestion(rng, static_cast<qp::EightyCategory>(i % qp::kEightyCategoryCount)));
        ok = ok && validChoice(d) && d.game == "eighty" && !d.topic.empty();
    }
    check(ok, "80 in 8 drills");
    ok = true;
    for (int i = 0; i < 300; ++i) {
        const auto d = qp::drillFromSequence(qp::generateSequence(rng));
        ok = ok && d.kind == qp::DrillKind::Integer && d.prompt.size() > 3 && d.prompt.substr(d.prompt.size() - 1) == "?"
             && qp::gradeTyped(d, d.answer) == qp::DrillGrade::Correct && !d.explanation.empty();
    }
    check(ok, "sequence drills");
    ok = true;
    for (int i = 0; i < 300; ++i) {
        const auto q = qp::generateProbabilityQuestion(rng, i);
        const auto d = qp::drillFromProbability(q);
        std::string typed = d.answer;
        if (d.percent)
            typed.pop_back();
        ok = ok && d.kind == qp::DrillKind::Estimate && !d.prompt.empty() && d.loose >= d.tight && d.tight >= 0
             && d.percent == (d.answer.back() == '%') && qp::gradeTyped(d, typed) == qp::DrillGrade::Correct;
    }
    check(ok, "probability drills");
    ok = true;
    for (int i = 0; i < 300; ++i) {
        const auto d = qp::drillFromOptions(qp::generateOptionsQuestion(rng, static_cast<qp::OptionsCategory>(i % qp::kOptionsCategoryCount)));
        ok = ok && validChoice(d) && !d.explanation.empty();
    }
    check(ok, "options drills");
    ok = true;
    for (int i = 0; i < 300; ++i) {
        const auto d = qp::drillFromBook(qp::generateBookQuestion(rng, static_cast<qp::BookCategory>(i % qp::kBookCategoryCount)));
        ok = ok && validChoice(d) && d.hasBook && d.book.valid();
    }
    check(ok, "order book drills");
    ok = true;
    for (int i = 0; i < 300; ++i) {
        const qp::FermiQuestion q = i % 2 == 0 ? qp::fermiFacts()[static_cast<std::size_t>(i / 2) % qp::fermiFacts().size()]
                                               : qp::generateFermiComputed(rng, 1 + i % 3);
        const auto d = qp::drillFromFermi(rng, q);
        ok = ok && validChoice(d) && d.explanation.find("Truth: ") != std::string::npos;
    }
    check(ok, "Fermi drills");

    qp::Random br(9);
    qp::BookQuestion b1 = qp::generateBookQuestion(br, qp::BookCategory::SpreadMid);
    qp::BookQuestion b2 = b1;
    b2.book.bids[0].size += 100;
    const auto k1 = qp::drillKey(qp::drillFromBook(b1));
    check(k1 == qp::drillKey(qp::drillFromBook(b1)) && k1.size() == 16, "drillKey is stable");
    check(k1 != qp::drillKey(qp::drillFromBook(b2)), "same text, different book, different key");
    qp::DrillItem k;
    k.game = "eighty";
    k.prompt = "12 \xC3\x97 7";
    check(qp::drillKey(k) == qp::drillKey(k) && qp::drillKey(k) != qp::drillKey(n), "keys differ by question");
}

void testWorkout()
{
    const auto a = qp::generateWorkout(20798);
    const auto b = qp::generateWorkout(20798);
    bool same = a.size() == b.size();
    for (std::size_t i = 0; same && i < a.size(); ++i)
        same = a[i].prompt == b[i].prompt && a[i].choices == b[i].choices && a[i].answer == b[i].answer
               && a[i].correct == b[i].correct;
    check(same, "a date gives the same workout");
    const auto c = qp::generateWorkout(20799);
    bool differs = false;
    for (std::size_t i = 0; i < a.size() && i < c.size(); ++i)
        differs = differs || a[i].prompt != c[i].prompt;
    check(differs, "the next day differs");
    check(qp::workoutLength() == 30 && a.size() == 30, "30 questions");

    const std::vector<int> counts = {10, 4, 4, 3, 3, 3, 3};
    const auto& sections = qp::workoutSections();
    check(sections.size() == counts.size(), "seven sections");
    std::size_t at = 0;
    bool layout = true;
    for (std::size_t s = 0; s < sections.size(); ++s) {
        layout = layout && sections[s].count == counts[s];
        for (int i = 0; i < counts[s] && at < a.size(); ++i, ++at)
            layout = layout && a[at].section == sections[s].name && a[at].game == sections[s].game;
    }
    check(layout, "sections in order, with their counts");

    auto tierOf = [](const qp::DrillItem& d) {
        for (int c2 = 0; c2 < qp::kOptionsCategoryCount && d.game == "options"; ++c2)
            if (d.topic == qp::optionsCategoryName(static_cast<qp::OptionsCategory>(c2)))
                return qp::optionsCategoryTier(static_cast<qp::OptionsCategory>(c2));
        for (int c2 = 0; c2 < qp::kBookCategoryCount && d.game == "orderbook"; ++c2)
            if (d.topic == qp::bookCategoryName(static_cast<qp::BookCategory>(c2)))
                return qp::bookCategoryTier(static_cast<qp::BookCategory>(c2));
        return 0;
    };
    auto valid = [&](const std::vector<qp::DrillItem>& w) {
        if (w.size() != 30)
            return false;
        std::vector<int> optionTiers, bookTiers;
        for (const qp::DrillItem& d : w) {
            if (d.prompt.empty())
                return false;
            switch (d.kind) {
            case qp::DrillKind::Choice:
                if (!validChoice(d))
                    return false;
                break;
            case qp::DrillKind::Integer:
                if (d.value != std::floor(d.value) || qp::gradeTyped(d, d.answer) != qp::DrillGrade::Correct)
                    return false;
                break;
            case qp::DrillKind::Estimate:
                if (!(d.loose >= d.tight && d.tight >= 0))
                    return false;
                break;
            }
            if (d.game == "options")
                optionTiers.push_back(tierOf(d));
            if (d.game == "orderbook")
                bookTiers.push_back(tierOf(d));
            if (d.game == "fermi" && std::find(d.choices.begin(), d.choices.end(), d.answer) == d.choices.end())
                return false;
        }
        return optionTiers == std::vector<int>({1, 2, 3}) && bookTiers == std::vector<int>({1, 2, 3});
    };
    bool allValid = true;
    for (int day = 20798; day < 20798 + 120; ++day)
        allValid = allValid && valid(qp::generateWorkout(day));
    check(allValid, "120 days of valid workouts");
    bool distinctSections = true;
    for (int day = 20798; day < 20798 + 120; ++day) {
        std::set<std::string> rules, prompts;
        for (const qp::DrillItem& d : qp::generateWorkout(day)) {
            if (d.game == "sequences")
                distinctSections = distinctSections && rules.insert(d.explanation).second;
            if (d.game == "probability")
                distinctSections = distinctSections && prompts.insert(d.prompt).second;
        }
        distinctSections = distinctSections && rules.size() == 4 && prompts.size() == 3;
    }
    check(distinctSections, "a workout's four sequences have different rules and its probability questions differ");
    qp::Random rng(31);
    bool practice = true;
    for (int i = 0; i < 20; ++i)
        practice = practice && valid(qp::generateWorkout(rng));
    check(practice, "practice workouts are valid");
    std::set<std::uint64_t> seeds;
    for (int s = 0; s < 7; ++s)
        seeds.insert(qp::workoutSeed(20798, s));
    check(seeds.size() == 7, "a seed per section");
    check(qp::workoutSeed(20798, 0) != qp::workoutSeed(20799, 0), "seeds change with the date");

    // The same workout with every compiler and standard library: a fingerprint of a few days' questions,
    // taken from a GCC/libstdc++ build and checked against Clang/libc++. A change here means the questions
    // changed (or a draw depends on something unspecified, such as the order function arguments are
    // evaluated in).
    std::uint64_t hash = 14695981039346656037ULL;
    const auto mix = [&hash](const std::string& text) {
        for (unsigned char c : text) {
            hash ^= c;
            hash *= 1099511628211ULL;
        }
        hash ^= 0x1f;
        hash *= 1099511628211ULL;
    };
    for (int day : {-1, 0, 20798, 20799, 21000}) {
        for (const qp::DrillItem& d : qp::generateWorkout(day)) {
            mix(qp::drillKey(d));
            mix(d.answer);
            for (const std::string& c : d.choices)
                mix(c);
        }
    }
    qp::Random practiceRng(12345);
    for (const qp::DrillItem& d : qp::generateWorkout(practiceRng))
        mix(qp::drillKey(d) + d.answer);
    if (hash != 0x053961d296013fccULL)
        std::cout << "workout fingerprint " << std::hex << hash << std::dec << "\n";
    check(hash == 0x053961d296013fccULL, "workouts are the same on every platform");
}

// ---- Round 6: varied question templates ----

// Evaluates the arithmetic the 80-in-8 questions show: numbers (with a/b fraction literals), × ÷ + −,
// parentheses, ² ³ and √. Returns nothing when the text is not a pure expression.
class ExprEval {
public:
    explicit ExprEval(const std::string& utf8)
    {
        for (std::size_t i = 0; i < utf8.size();) {
            auto at = [&](const char* m) { return utf8.compare(i, std::string(m).size(), m) == 0; };
            if (at("\xC3\x97")) { s_ += '*'; i += 2; }
            else if (at("\xC3\xB7")) { s_ += ':'; i += 2; }
            else if (at("\xE2\x88\x92")) { s_ += '-'; i += 3; }
            else if (at("\xC2\xB2")) { s_ += 'S'; i += 2; }
            else if (at("\xC2\xB3")) { s_ += 'C'; i += 2; }
            else if (at("\xE2\x88\x9A")) { s_ += 'R'; i += 3; }
            else if (utf8[i] == ' ') { ++i; }
            else { s_ += utf8[i]; ++i; }
        }
    }
    std::optional<qp::Rational> value()
    {
        ok_ = true;
        pos_ = 0;
        const qp::Rational v = expr();
        if (!ok_ || pos_ != s_.size())
            return std::nullopt;
        return v;
    }

private:
    char peek() const { return pos_ < s_.size() ? s_[pos_] : '\0'; }
    qp::Rational expr()
    {
        qp::Rational v = term();
        while (peek() == '+' || peek() == '-') {
            const char op = s_[pos_++];
            const qp::Rational r = term();
            v = op == '+' ? v + r : v - r;
        }
        return v;
    }
    qp::Rational term()
    {
        qp::Rational v = factor();
        while (peek() == '*' || peek() == ':') {
            const char op = s_[pos_++];
            const qp::Rational r = factor();
            if (op == ':' && r == qp::Rational(0)) {
                ok_ = false;
                return v;
            }
            v = op == '*' ? v * r : v / r;
        }
        return v;
    }
    qp::Rational factor()
    {
        if (peek() == '-') {
            ++pos_;
            return -factor();
        }
        if (peek() == 'R') {
            ++pos_;
            const qp::Rational m = factor();
            long long k = 0;
            while ((k + 1) * (k + 1) <= m.num())
                ++k;
            if (!m.isInteger() || k * k != m.num())
                ok_ = false;
            return qp::Rational(k);
        }
        qp::Rational v = primary();
        while (peek() == 'S' || peek() == 'C') {
            const char p = s_[pos_++];
            v = p == 'S' ? v * v : v * v * v;
        }
        return v;
    }
    qp::Rational primary()
    {
        if (peek() == '(') {
            ++pos_;
            const qp::Rational v = expr();
            if (peek() != ')')
                ok_ = false;
            else
                ++pos_;
            return v;
        }
        std::string digits;
        while (std::isdigit(static_cast<unsigned char>(peek())) || peek() == '.')
            digits += s_[pos_++];
        auto v = qp::Rational::parse(digits);
        if (!v) {
            ok_ = false;
            return qp::Rational(0);
        }
        if (peek() == '/') {
            ++pos_;
            std::string den;
            while (std::isdigit(static_cast<unsigned char>(peek())))
                den += s_[pos_++];
            auto d = qp::Rational::parse(den);
            if (!d || *d == qp::Rational(0)) {
                ok_ = false;
                return qp::Rational(0);
            }
            return *v / *d;
        }
        return *v;
    }
    std::string s_;
    std::size_t pos_ = 0;
    bool ok_ = true;
};

std::optional<qp::Rational> evalText(const std::string& text)
{
    return ExprEval(text).value();
}

// The answer an 80-in-8 question's text implies, worked out independently.
std::optional<qp::Rational> eightyExpected(const qp::EightyQuestion& q)
{
    const std::string& t = q.text;
    auto split = [&](const std::string& sep) -> std::pair<std::string, std::string> {
        const std::size_t at = t.find(sep);
        if (at == std::string::npos)
            return {"", ""};
        return {t.substr(0, at), t.substr(at + sep.size())};
    };
    if (q.category == qp::EightyCategory::Percentages) {
        const qp::Rational hundred(100);
        switch (q.variant) {
        case 0:
        case 4: {
            auto [r, b] = split("% of ");
            auto rv = evalText(r), bv = evalText(b);
            if (rv && bv)
                return *rv * *bv / hundred;
            return std::nullopt;
        }
        case 1: {
            const bool up = t.find(" increased by ") != std::string::npos;
            auto [b, r] = split(up ? " increased by " : " decreased by ");
            if (r.empty() || r.back() != '%')
                return std::nullopt;
            auto bv = evalText(b), rv = evalText(r.substr(0, r.size() - 1));
            if (bv && rv)
                return *bv * (up ? hundred + *rv : hundred - *rv) / hundred;
            return std::nullopt;
        }
        case 2: {
            auto [p, b] = split(" is what % of ");
            if (b.empty() || b.back() != '?')
                return std::nullopt;
            auto pv = evalText(p), bv = evalText(b.substr(0, b.size() - 1));
            if (pv && bv)
                return *pv * hundred / *bv;
            return std::nullopt;
        }
        case 3: {
            auto [r, p] = split("% of what is ");
            if (p.empty() || p.back() != '?')
                return std::nullopt;
            auto rv = evalText(r), pv = evalText(p.substr(0, p.size() - 1));
            if (rv && pv)
                return *pv * hundred / *rv;
            return std::nullopt;
        }
        default: {
            const std::size_t first = t.find("% of ");
            const std::size_t second = t.find("% of ", first + 5);
            if (first == std::string::npos || second == std::string::npos)
                return std::nullopt;
            auto r1 = evalText(t.substr(0, first));
            auto r2 = evalText(t.substr(first + 5, second - first - 5));
            auto b = evalText(t.substr(second + 5));
            if (r1 && r2 && b)
                return *r1 * *r2 * *b / qp::Rational(10000);
            return std::nullopt;
        }
        }
    }
    const std::string decimalSuffix = " as a decimal";
    if (t.size() > decimalSuffix.size() && t.compare(t.size() - decimalSuffix.size(), decimalSuffix.size(), decimalSuffix) == 0)
        return evalText(t.substr(0, t.size() - decimalSuffix.size()));
    return evalText(t);
}

void testEightyVariants()
{
    qp::Random rng(806);
    check(evalText("3/4 + 0.5") == qp::Rational(5, 4) && evalText("12 \xC3\xB7 3/4") == qp::Rational(16)
              && evalText("\xE2\x88\x9A" "144") == qp::Rational(12) && evalText("(7 \xE2\x88\x92 9) \xC3\x97 3") == qp::Rational(-6)
              && evalText("2 \xE2\x88\x92 3 \xC3\x97 4") == qp::Rational(-10) && evalText("5\xC2\xB3") == qp::Rational(125),
          "the test evaluator works");
    for (int c = 0; c < qp::kEightyCategoryCount; ++c) {
        const auto category = static_cast<qp::EightyCategory>(c);
        for (int v = 0; v < qp::eightyVariantCount(category); ++v) {
            bool valid = true, recomputed = true, nonNegative = true;
            std::string example;
            for (int i = 0; i < 300; ++i) {
                const qp::EightyQuestion q = qp::generateEightyQuestion(rng, category, v);
                bool ok = q.variant == v && q.category == category && q.choices.size() == 5 && q.correct >= 0
                          && q.correct < 5 && q.choices[static_cast<std::size_t>(q.correct)] == q.answer
                          && q.answer.isTerminating() && q.answer.decimalPlaces() <= 4;
                for (std::size_t a = 0; ok && a < q.choices.size(); ++a)
                    for (std::size_t b = a + 1; b < q.choices.size(); ++b)
                        ok = ok && q.choices[a] != q.choices[b];
                const auto expected = eightyExpected(q);
                if (!ok)
                    valid = false;
                if (!expected || *expected != q.answer) {
                    recomputed = false;
                    example = q.text;
                }
                if ((category == qp::EightyCategory::Fractions || category == qp::EightyCategory::Squares)
                    && q.answer < qp::Rational(0))
                    nonNegative = false;
            }
            const std::string name = std::string(qp::eightyCategoryName(category)) + " v" + std::to_string(v);
            check(valid, "80 in 8 template is well formed: " + name);
            check(recomputed, "80 in 8 answer matches its text: " + name + " " + example);
            check(nonNegative, "fractions and squares are not negative: " + name);
        }
    }
    std::vector<std::vector<int>> seen(qp::kEightyCategoryCount);
    for (int c = 0; c < qp::kEightyCategoryCount; ++c)
        seen[static_cast<std::size_t>(c)].assign(static_cast<std::size_t>(qp::eightyVariantCount(static_cast<qp::EightyCategory>(c))), 0);
    bool spread = true, distinct = true, even = true;
    for (int paperNo = 0; paperNo < 50; ++paperNo) {
        const auto paper = qp::generateEightyPaper(rng);
        std::set<std::string> texts;
        std::vector<std::vector<int>> perPaper = seen;
        for (auto& row : perPaper)
            std::fill(row.begin(), row.end(), 0);
        std::vector<int> perCategory(qp::kEightyCategoryCount, 0);
        for (const auto& q : paper) {
            const auto c = static_cast<std::size_t>(q.category);
            ++perCategory[c];
            ++perPaper[c][static_cast<std::size_t>(q.variant)];
            ++seen[c][static_cast<std::size_t>(q.variant)];
            distinct = distinct && texts.insert(q.text).second;
        }
        for (std::size_t c = 0; c < perPaper.size(); ++c) {
            const int k = static_cast<int>(perPaper[c].size());
            const int limit = (10 + k - 1) / k;
            even = even && perCategory[c] == 10;
            for (int n : perPaper[c])
                spread = spread && n <= limit;
        }
    }
    bool everyVariant = true;
    for (const auto& row : seen)
        for (int n : row)
            everyVariant = everyVariant && n > 0;
    check(spread, "80 in 8 templates take turns within a paper");
    check(distinct, "no question repeats within an 80 in 8 paper");
    check(even, "still ten questions per category");
    check(everyVariant, "every 80 in 8 template comes up");
}

long long testDigitSum(long long v)
{
    long long sum = 0;
    for (long long x = std::llabs(v); x > 0; x /= 10)
        sum += x % 10;
    return sum;
}

void testSequenceKinds()
{
    qp::Random rng(2525);
    check(qp::sequenceKindCount() == 25, "25 sequence rules");
    for (int kind = 0; kind < qp::sequenceKindCount(); ++kind) {
        bool ok = true, rule = true;
        for (int i = 0; i < 200; ++i) {
            const qp::SequencePuzzle p = qp::generateSequence(rng, kind);
            const auto& s = p.shown;
            const std::size_t n = s.size();
            bool good = p.kind == kind && n >= 6 && std::llabs(p.answer) < 100000;
            for (std::size_t k = 0; k < n; ++k)
                good = good && std::llabs(s[k]) < 100000 && (k == 0 || s[k] != s[k - 1]);
            rule = rule && !p.rule.empty();
            if (good) {
                switch (kind) {
                case 12: good = s[0] != 0 && s[1] % s[0] == 0 && p.answer == s[n - 1] * (s[1] / s[0]); break;
                case 13: good = s[1] != 0 && s[0] % s[1] == 0 && p.answer * (s[0] / s[1]) == s[n - 1]; break;
                case 16: good = p.answer == s[n - 1] * static_cast<long long>(n + 1); break;
                case 18: good = p.answer == s[n - 1] + testDigitSum(s[n - 1]); break;
                case 21: good = p.answer == 2 * s[n - 1] + s[n - 2]; break;
                case 22: {
                    bool factors = false;
                    for (long long m = 1; m < 50 && !factors; ++m)
                        factors = m * (m + 1) * (m + 2) == p.answer;
                    good = factors;
                    break;
                }
                case 23: {
                    std::vector<long long> d(s.begin(), s.end());
                    d.push_back(p.answer);
                    for (int level = 0; level < 4; ++level)
                        for (std::size_t k = 0; k + 1 < d.size() - static_cast<std::size_t>(level); ++k)
                            d[k] = d[k + 1] - d[k];
                    for (std::size_t k = 0; k + 4 < d.size(); ++k)
                        good = good && d[k] == 0;
                    break;
                }
                case 24: good = p.answer == (s[n - 1] % 2 == 0 ? s[n - 1] / 2 : 3 * s[n - 1] + 1); break;
                default: break;
                }
            }
            ok = ok && good;
        }
        check(ok, "sequence rule gives usable puzzles with the right answer: kind " + std::to_string(kind));
        check(rule, "sequence rule is explained: kind " + std::to_string(kind));
    }
    std::set<int> seenKinds;
    bool distinct = true;
    for (int i = 0; i < 300; ++i) {
        const auto set = qp::generateSequenceSet(rng, 20);
        std::set<int> kinds;
        for (const auto& p : set) {
            distinct = distinct && kinds.insert(p.kind).second;
            seenKinds.insert(p.kind);
        }
    }
    check(distinct, "no rule twice in a set of 20");
    check(static_cast<int>(seenKinds.size()) == qp::sequenceKindCount(), "every rule comes up");
}

std::vector<long long> intsIn(const std::string& text)
{
    std::vector<long long> out;
    long long v = 0;
    bool in = false;
    for (char c : text) {
        if (c >= '0' && c <= '9') {
            v = v * 10 + (c - '0');
            in = true;
        } else if (in) {
            out.push_back(v);
            v = 0;
            in = false;
        }
    }
    if (in)
        out.push_back(v);
    return out;
}

bool has(const std::string& text, const std::string& part)
{
    return text.find(part) != std::string::npos;
}

void testProbabilityKinds()
{
    // Lenient estimates: a few concrete cases.
    {
        auto pq = [](double truth) {
            qp::ProbabilityQuestion q;
            q.answer = truth;
            q.percent = true;
            q.tight = std::max(5.0, 0.2 * truth);
            q.loose = std::max(10.0, 0.4 * truth);
            return q;
        };
        qp::Random r(1);
        // Find real estimate questions to be sure the generator uses these bands.
        bool bands = true;
        for (int i = 0; i < 400; ++i) {
            const auto q = qp::generateProbabilityQuestion(r, 20 + i % 20);
            const auto ref = pq(q.answer);
            if (q.percent)
                bands = bands && std::abs(q.tight - ref.tight) < 1e-9 && std::abs(q.loose - ref.loose) < 1e-9;
        }
        check(bands, "estimate questions use the lenient bands");
        const auto fifty = pq(50), eighty = pq(80), two = pq(2);
        check(qp::gradeEstimate(fifty, 40) == qp::EstimateGrade::Exact && qp::gradeEstimate(fifty, 60) == qp::EstimateGrade::Exact
                  && qp::gradeEstimate(fifty, 35) == qp::EstimateGrade::Close && qp::gradeEstimate(fifty, 25) == qp::EstimateGrade::Wrong,
              "truth 50%: 40 and 60 full marks, 35 half, 25 nothing");
        check(qp::gradeEstimate(eighty, 66) == qp::EstimateGrade::Exact, "truth 80%: 66 full marks");
        check(qp::gradeEstimate(two, 7) == qp::EstimateGrade::Exact && qp::gradeEstimate(two, 12) == qp::EstimateGrade::Close
                  && qp::gradeEstimate(two, 13) == qp::EstimateGrade::Wrong,
              "truth 2%: 7 full marks, 12 half, 13 nothing");
        qp::ProbabilityQuestion v;
        v.answer = 21.7;
        v.tight = std::max(0.05, 0.1 * 21.7);
        v.loose = std::max(0.15, 0.25 * 21.7);
        check(qp::gradeEstimate(v, 19.6) == qp::EstimateGrade::Exact && qp::gradeEstimate(v, 16.5) == qp::EstimateGrade::Close
                  && qp::gradeEstimate(v, 15) == qp::EstimateGrade::Wrong,
              "value 21.7: 19.6 full marks, 16.5 half, 15 nothing");
        // The Daily Workout grades with the question's own bands.
        bool drill = false;
        for (int i = 0; i < 200 && !drill; ++i) {
            const auto q = qp::generateProbabilityQuestion(r, 20 + i % 20);
            if (!q.percent || q.answer < 30)
                continue;
            const auto d = qp::drillFromProbability(q);
            drill = qp::gradeTyped(d, qp::formatDrillNumber(q.answer * 1.15)) == qp::DrillGrade::Correct
                    && qp::gradeTyped(d, qp::formatDrillNumber(q.answer * 0.7)) == qp::DrillGrade::Close;
        }
        check(drill, "workout estimates are graded leniently too");
    }

    qp::Random rng(4040);
    check(qp::probabilityKindCount() == 40, "40 probability kinds");
    for (int kind = 0; kind < qp::probabilityKindCount(); ++kind) {
        bool ok = true;
        for (int i = 0; i < 200; ++i) {
            const auto q = qp::generateProbabilityQuestion(rng, kind);
            ok = ok && q.kind == kind && q.estimate == (kind >= 20) && std::isfinite(q.answer) && !q.text.empty()
                 && !q.explanation.empty() && !q.topic.empty() && (!q.percent || (q.answer >= 0 && q.answer <= 100))
                 && q.tight > 0 && q.loose >= q.tight
                 && qp::gradeEstimate(q, q.answer) == qp::EstimateGrade::Exact
                 && qp::gradeEstimate(q, q.answer + (q.tight + q.loose) / 2) == qp::EstimateGrade::Close
                 && qp::gradeEstimate(q, q.answer + q.loose * 1.1 + 1) == qp::EstimateGrade::Wrong;
            const auto n = intsIn(q.text);
            switch (kind) {
            case 10: {
                int ways = 0;
                for (int a = 1; a <= 6; ++a)
                    for (int b = 1; b <= 6; ++b)
                        for (int c = 1; c <= 6; ++c)
                            ways += a + b + c == n.back() ? 1 : 0;
                ok = ok && std::abs(q.answer - ways / 2.16) < 1e-9;
                break;
            }
            case 12:
                if (has(q.text, "both are red"))
                    ok = ok && std::abs(q.answer - 100.0 * n[0] * (n[0] - 1) / ((n[0] + n[1]) * (n[0] + n[1] - 1))) < 1e-9;
                break;
            case 13:
                ok = ok && std::abs(q.answer - (n[0] + 1.0) * (2.0 * n[0] + 1) / 6) < 1e-9;
                break;
            case 14:
                ok = ok && std::abs(q.answer - static_cast<double>(n[0]) / (n[0] - n[1] + 1)) < 1e-9;
                break;
            case 33:
                ok = ok && std::abs(q.answer - n[0] * (n[0] - 1) / 2.0 / n[1]) < 1e-9;
                break;
            case 36: {
                const double w = std::pow(2.0, static_cast<double>(n[1]));
                ok = ok && std::abs(q.answer - 100.0 * w / (w + n[0] - 1)) < 1e-9;
                break;
            }
            default:
                break;
            }
        }
        check(ok, "probability kind is well formed and checks out: " + std::to_string(kind));
    }

    // Monte Carlo checks of some exact and estimate kinds, within 1.5 percentage points.
    auto simulate = [&](const qp::ProbabilityQuestion& q) -> double {
        const auto n = intsIn(q.text);
        qp::Random sim(77);
        const int trials = 20000;
        int hits = 0, counted = 0;
        for (int t = 0; t < trials; ++t) {
            switch (q.kind) {
            case 11: {
                const int a = sim.uniformInt(1, 6);
                const int b = sim.uniformInt(1, 6);
                if (a + b >= n[0]) {
                    ++counted;
                    hits += a == b ? 1 : 0;
                }
                break;
            }
            case 12: {
                std::vector<int> urn;
                for (long long i = 0; i < n[0]; ++i)
                    urn.push_back(1);
                for (long long i = 0; i < n[1]; ++i)
                    urn.push_back(0);
                sim.shuffle(urn.begin(), urn.end());
                ++counted;
                const bool bothRed = urn[0] == 1 && urn[1] == 1;
                const bool same = urn[0] == urn[1];
                hits += has(q.text, "both are red") ? bothRed : has(q.text, "one of each") ? !same : same;
                break;
            }
            case 15: {
                if (!has(q.text, "Given at least one"))
                    return -1;
                int heads = 0;
                for (long long i = 0; i < n[0]; ++i)
                    heads += sim.chance(0.5) ? 1 : 0;
                if (heads > 0) {
                    ++counted;
                    hits += heads == n[0] ? 1 : 0;
                }
                break;
            }
            case 16:
            case 38: {
                std::vector<int> deck(52);
                for (int i = 0; i < 52; ++i)
                    deck[static_cast<std::size_t>(i)] = i;
                sim.shuffle(deck.begin(), deck.end());
                const int k = static_cast<int>(n[0]);
                bool all = true;
                std::set<int> ranks;
                for (int i = 0; i < k; ++i) {
                    const int card = deck[static_cast<std::size_t>(i)];
                    const int rank = card % 13, suit = card / 13;
                    if (q.kind == 38)
                        all = all && ranks.insert(rank).second;
                    else if (has(q.text, "hearts"))
                        all = all && suit == 0;
                    else if (has(q.text, "red"))
                        all = all && suit < 2;
                    else
                        all = all && rank != 0;
                }
                ++counted;
                hits += all ? 1 : 0;
                break;
            }
            case 34: {
                int run = 0;
                bool got = false;
                for (long long i = 0; i < n[0]; ++i) {
                    run = sim.chance(0.5) ? run + 1 : 0;
                    got = got || run >= n[1];
                }
                ++counted;
                hits += got ? 1 : 0;
                break;
            }
            default:
                return -1;
            }
        }
        return counted > 0 ? 100.0 * hits / counted : -1;
    };
    for (int kind : {11, 12, 15, 16, 34, 38}) {
        bool ok = true, ran = false;
        for (int i = 0; i < 6; ++i) {
            const auto q = qp::generateProbabilityQuestion(rng, kind);
            const double est = simulate(q);
            if (est < 0)
                continue;
            ran = true;
            ok = ok && std::abs(est - q.answer) < 1.5;
        }
        check(ran && ok, "simulation agrees with the answer: kind " + std::to_string(kind));
    }

    std::set<int> all;
    bool distinct = true, halves = true;
    for (int i = 0; i < 500; ++i) {
        const auto set = qp::generateProbabilitySet(rng, 12);
        std::set<int> kinds;
        int estimates = 0;
        for (const auto& q : set) {
            distinct = distinct && kinds.insert(q.kind).second;
            all.insert(q.kind);
            estimates += q.estimate ? 1 : 0;
        }
        halves = halves && estimates == 6 && set.size() == 12;
    }
    check(distinct, "no probability kind twice in a set");
    check(halves, "six exact and six estimates");
    check(static_cast<int>(all.size()) == 40, "every probability kind comes up");
}

// The numbers in a text, in order: "−" (U+2212) before a digit makes it negative; "100-strike" reads 100.
std::vector<double> numsIn(const std::string& text)
{
    std::vector<double> out;
    for (std::size_t i = 0; i < text.size();) {
        bool negative = false;
        std::size_t j = i;
        if (text.compare(i, 3, "\xE2\x88\x92") == 0 && i + 3 < text.size() && std::isdigit(static_cast<unsigned char>(text[i + 3]))) {
            negative = true;
            j = i + 3;
        }
        if (std::isdigit(static_cast<unsigned char>(text[j]))) {
            std::size_t k = j;
            while (k < text.size() && (std::isdigit(static_cast<unsigned char>(text[k]))
                                       || (text[k] == '.' && k + 1 < text.size() && std::isdigit(static_cast<unsigned char>(text[k + 1])))))
                ++k;
            const double v = std::atof(text.substr(j, k - j).c_str());
            out.push_back(negative ? -v : v);
            i = k;
        } else {
            ++i;
        }
    }
    return out;
}

void testOptionsVariants()
{
    qp::Random rng(6060);
    const auto fmt = [](double v) { return qp::formatOptionsNumber(v); };
    const auto clamp = [](double v, double lo, double hi) { return std::min(hi, std::max(lo, v)); };
    for (int c = 0; c < qp::kOptionsCategoryCount; ++c) {
        const auto category = static_cast<qp::OptionsCategory>(c);
        for (int v = 0; v < qp::optionsVariantCount(category); ++v) {
            bool ok = true, recomputed = true;
            std::string example;
            for (int i = 0; i < 200; ++i) {
                const auto q = qp::generateOptionsQuestion(rng, category, v);
                bool good = q.variant == v && q.category == category && q.tier == qp::optionsCategoryTier(category)
                            && q.choices.size() == 5 && q.correct >= 0 && q.correct < 5
                            && q.choices[static_cast<std::size_t>(q.correct)] == q.answer && !q.text.empty() && !q.explanation.empty();
                for (std::size_t a = 0; a < q.choices.size(); ++a)
                    for (std::size_t b = a + 1; b < q.choices.size(); ++b)
                        good = good && q.choices[a] != q.choices[b];
                ok = ok && good;
                const auto x = numsIn(q.text);
                std::optional<double> expected;
                if (category == qp::OptionsCategory::Payoff && v == 4) // bought B, K call for c, stock S
                    expected = (x[3] - x[0]) - qp::callPayoff(x[3], x[1]) + x[2];
                if (category == qp::OptionsCategory::Payoff && v == 5) // bought B, K put for p, stock S
                    expected = (x[3] - x[0]) + qp::putPayoff(x[3], x[1]) - x[2];
                if (category == qp::OptionsCategory::Spreads && v < 16 && v % 4 == 3) {
                    // strikes and prices: legs (k1, p1, k2, p2), then the stock
                    const double low = std::min(x[0], x[2]), high = std::max(x[0], x[2]);
                    const double net = std::abs(x[1] - x[3]), w = high - low, s0 = x[4];
                    const int structure = v / 4;
                    const double inside = structure == 0 || structure == 2 ? clamp(s0 - low, 0, w) : clamp(high - s0, 0, w);
                    expected = structure < 2 ? inside - net : net - inside;
                }
                if (category == qp::OptionsCategory::Spreads && v == 18) // K−w, K, K+w, cost c, stock S
                    expected = std::max(0.0, (x[2] - x[1]) - std::abs(x[4] - x[1])) - x[3];
                if (category == qp::OptionsCategory::Straddles && v == 6) // K, call, put, stock
                    expected = x[1] + x[2] - std::abs(x[3] - x[0]);
                if (category == qp::OptionsCategory::StraddleRule && v == 2) // spot, vol
                    expected = x[0] * x[1] / 1600.0;
                if (category == qp::OptionsCategory::Delta && v == 5) // delta, gamma, move
                    expected = x[0] + x[1] * x[2];
                if (category == qp::OptionsCategory::Delta && v == 7)
                    expected = 2 * x[0] - 1;
                if (category == qp::OptionsCategory::Delta && v == 8) // count, d1, d2
                    expected = x[0] * (x[2] - x[1]);
                if (expected && fmt(*expected) != q.answer) {
                    recomputed = false;
                    example = q.text + " -> " + q.answer + " vs " + fmt(*expected);
                }
            }
            const std::string name = std::string(qp::optionsCategoryName(category)) + " v" + std::to_string(v);
            check(ok, "options template is well formed: " + name);
            check(recomputed, "options answer recomputed from its text: " + name + " " + example);
        }
    }
    bool tiers = true, distinctTemplates = true, distinctTexts = true;
    for (int p = 0; p < 50; ++p) {
        const auto paper = qp::generateOptionsPaper(rng);
        std::set<std::pair<int, int>> templates;
        std::set<std::string> texts;
        for (std::size_t i = 0; i < paper.size(); ++i) {
            tiers = tiers && paper[i].tier == (i < 6 ? 1 : i < 14 ? 2 : 3);
            distinctTemplates = distinctTemplates && templates.insert({static_cast<int>(paper[i].category), paper[i].variant}).second;
            distinctTexts = distinctTexts && texts.insert(paper[i].text).second;
        }
        tiers = tiers && paper.size() == 20;
    }
    check(tiers, "options papers keep their 6/8/6 tiers");
    check(distinctTemplates, "no options template twice in a paper");
    check(distinctTexts, "no options question twice in a paper");
}

// The number of lots in "... order for 1,200 lots" or "You buy 1,200 lots".
int lotsAfter(const std::string& text, const std::string& key)
{
    const std::size_t at = text.find(key);
    if (at == std::string::npos)
        return -1;
    std::string digits;
    for (std::size_t k = at + key.size(); k < text.size() && (std::isdigit(static_cast<unsigned char>(text[k])) || text[k] == ','); ++k)
        if (text[k] != ',')
            digits += text[k];
    return std::atoi(digits.c_str());
}

std::string oneDecimal(double v, const std::string& suffix)
{
    const long long r = std::llround(v * 10);
    return (r < 0 ? "\xE2\x88\x92" : "") + std::to_string(std::llabs(r) / 10) + "." + std::to_string(std::llabs(r) % 10) + suffix;
}

void testBookVariants()
{
    qp::Random rng(5050);
    for (int c = 0; c < qp::kBookCategoryCount; ++c) {
        const auto category = static_cast<qp::BookCategory>(c);
        for (int v = 0; v < qp::bookVariantCount(category); ++v) {
            bool ok = true, recomputed = true;
            std::string example;
            for (int i = 0; i < 200; ++i) {
                const auto q = qp::generateBookQuestion(rng, category, v);
                bool good = q.variant == v && q.category == category && q.tier == qp::bookCategoryTier(category) && q.book.valid()
                            && q.book.bids.size() == 4 && q.book.asks.size() == 4 && q.choices.size() == 5 && q.correct >= 0
                            && q.correct < 5 && q.choices[static_cast<std::size_t>(q.correct)] == q.answer && !q.explanation.empty();
                for (std::size_t a = 0; a < q.choices.size(); ++a)
                    for (std::size_t b = a + 1; b < q.choices.size(); ++b)
                        good = good && q.choices[a] != q.choices[b];
                ok = ok && good;
                std::optional<std::string> expected;
                const qp::OrderBook& b = q.book;
                const bool buy = q.text.find("BUY") != std::string::npos || q.text.rfind("You buy", 0) == 0;
                switch (category) {
                case qp::BookCategory::SpreadMid:
                    if (v == 4) {
                        const bool bids = q.text.find("bid") != std::string::npos;
                        expected = qp::formatCents((bids ? b.bids : b.asks)[1].price);
                    } else if (v == 5) {
                        const bool bids = q.text.find("bid at") != std::string::npos;
                        const auto& l = bids ? b.bids : b.asks;
                        expected = withThousands(l[0].size + l[1].size + l[2].size) + " lots";
                    } else if (v == 7) {
                        expected = oneDecimal(b.spread() / 2.0, "\xC2\xA2");
                    }
                    break;
                case qp::BookCategory::SingleEvent:
                    if (v >= 5) {
                        qp::OrderBook after = b;
                        good = q.events.size() == 1 && replayBookEvent(after, q.events[0]) && after.valid();
                        ok = ok && good;
                        if (!good)
                            break;
                        if (q.text.find("the mid price") != std::string::npos)
                            expected = qp::formatPrice(after.mid(), after.spread() % 2 == 0 ? 2 : 3);
                        else if (q.text.find("size at the best bid") != std::string::npos)
                            expected = withThousands(after.bids.front().size) + " lots";
                        else if (q.text.find("size at the best ask") != std::string::npos)
                            expected = withThousands(after.asks.front().size) + " lots";
                        else if (q.text.find("spread") != std::string::npos)
                            expected = std::to_string(after.spread()) + "\xC2\xA2";
                        else if (q.text.find("best bid") != std::string::npos)
                            expected = qp::formatCents(after.bestBid());
                        else
                            expected = qp::formatCents(after.bestAsk());
                    }
                    break;
                case qp::BookCategory::Sweep:
                    if (v == 4) {
                        const int qty = lotsAfter(q.text, "order for ");
                        const auto r = qp::sweep(b, buy ? qp::Side::Buy : qp::Side::Sell, qty);
                        const auto& l = buy ? b.asks : b.bids;
                        expected = withThousands(l[r.fills.size() - 1].size - r.fills.back().size) + " lots";
                    } else if (v == 6) {
                        const auto& l = buy ? b.asks : b.bids;
                        int total = 0;
                        for (const auto& level : l)
                            if (q.text.find(qp::formatCents(level.price) + " on any fill") != std::string::npos) {
                                for (const auto& upto : l) {
                                    total += upto.size;
                                    if (upto.price == level.price)
                                        break;
                                }
                            }
                        expected = withThousands(total) + " lots";
                    }
                    break;
                case qp::BookCategory::Microprice:
                    if (v == 3) {
                        qp::OrderBook after = b;
                        if (q.events.size() == 1 && replayBookEvent(after, q.events[0])) {
                            const double mp = qp::microprice(after);
                            expected = qp::formatPrice(mp, std::abs(mp * 10 - std::round(mp * 10)) < 1e-6 ? 3 : 4);
                        }
                    }
                    break;
                case qp::BookCategory::Tape: {
                    int buys = 0, volume = 0, up = 0;
                    std::vector<qp::TapePrint> bPrints;
                    for (std::size_t k = 0; k < q.tape.size(); ++k) {
                        volume += q.tape[k].size;
                        if (q.tape[k].buyerInitiated) {
                            buys += q.tape[k].size;
                            bPrints.push_back(q.tape[k]);
                        }
                        up += k > 0 && q.tape[k].price > q.tape[k - 1].price ? 1 : 0;
                    }
                    if (v == 3 && buys * 100 % volume == 0)
                        expected = std::to_string(buys * 100 / volume) + "%";
                    if (v == 4)
                        expected = qp::formatPrice(qp::tapeVwap(bPrints), 3);
                    if (v == 5)
                        expected = std::to_string(up);
                    break;
                }
                case qp::BookCategory::Slippage:
                    if (v == 4) {
                        const int qty = lotsAfter(q.text, q.text.rfind("You buy", 0) == 0 ? "You buy " : "You sell ");
                        const auto r = qp::sweep(b, buy ? qp::Side::Buy : qp::Side::Sell, qty);
                        expected = oneDecimal(2 * std::abs(r.vwap - b.mid()), "\xC2\xA2");
                    }
                    break;
                default:
                    break;
                }
                if (expected && *expected != q.answer) {
                    recomputed = false;
                    example = q.text + " -> " + q.answer + " vs " + *expected;
                }
            }
            const std::string name = std::string(qp::bookCategoryName(category)) + " v" + std::to_string(v);
            check(ok, "order book template is well formed: " + name);
            check(recomputed, "order book answer recomputed: " + name + " " + example);
        }
    }
    bool tiers = true, distinctTemplates = true;
    for (int p = 0; p < 50; ++p) {
        const auto paper = qp::generateBookPaper(rng);
        std::set<std::pair<int, int>> templates;
        for (std::size_t i = 0; i < paper.size(); ++i) {
            tiers = tiers && paper[i].tier == (i < 6 ? 1 : i < 14 ? 2 : 3);
            distinctTemplates = distinctTemplates && templates.insert({static_cast<int>(paper[i].category), paper[i].variant}).second;
        }
        tiers = tiers && paper.size() == 20;
    }
    check(tiers, "order book papers keep their 6/8/6 tiers");
    check(distinctTemplates, "no order book template twice in a paper");
}

// A VWAP that lands exactly between two 3-decimal labels (196.4275) shows one rounding as the answer; the other
// rounding must never be a wrong choice, or two choices would be right.
void testBookHalfwayChoices()
{
    qp::Random rng(4242);
    const auto value = [](std::string s) {
        std::string t;
        for (char c : s)
            if ((c >= '0' && c <= '9') || c == '.')
                t += c;
        return std::stod(t);
    };
    int halfway = 0;
    bool ok = true;
    for (int i = 0; i < 6000; ++i) {
        const bool tape = i % 2 == 1;
        const auto q = tape ? qp::generateBookQuestion(rng, qp::BookCategory::Tape, i % 4 == 1 ? 0 : 4)
                            : qp::generateBookQuestion(rng, qp::BookCategory::Sweep, 0);
        double exact = 0.0; // dollars
        if (!tape) {
            const std::size_t from = q.text.find("for ") + 4;
            const int qty = static_cast<int>(value(q.text.substr(from, q.text.find(" lots") - from)));
            const auto side = q.text.find("BUY") != std::string::npos ? qp::Side::Buy : qp::Side::Sell;
            exact = qp::sweep(q.book, side, qty).vwap / 100.0;
        } else if (i % 4 == 1) {
            exact = qp::tapeVwap(q.tape) / 100.0;
        } else {
            std::vector<qp::TapePrint> buys;
            for (const auto& t : q.tape)
                if (t.buyerInitiated)
                    buys.push_back(t);
            exact = qp::tapeVwap(buys) / 100.0;
        }
        const double scaled = exact * 1000.0;
        if (std::fabs(scaled - std::floor(scaled) - 0.5) < 1e-6)
            ++halfway;
        for (std::size_t k = 0; k < q.choices.size(); ++k)
            if (static_cast<int>(k) != q.correct && std::fabs(value(q.choices[k]) - exact) < 0.0005 + 1e-7)
                ok = false;
        if (std::fabs(value(q.answer) - exact) > 0.0005 + 1e-7)
            ok = false;
    }
    check(halfway > 0, "order book: some VWAPs land halfway between two labels");
    check(ok, "order book: no wrong choice is the other rounding of a halfway VWAP");
}

void testFermiKinds()
{
    qp::Random rng(3030);
    check(qp::fermiComputedKindCount(1) == 10 && qp::fermiComputedKindCount(2) == 11 && qp::fermiComputedKindCount(3) == 12,
          "10, 11 and 12 computed Fermi kinds");
    bool sawSeconds = false, sawBanana = false, sawMississippi = false, sawFullHouse = false, sawHhtt = false, saw365 = false;
    for (int tier = 1; tier <= 3; ++tier)
        for (int kind = 0; kind < qp::fermiComputedKindCount(tier); ++kind) {
            bool ok = true;
            for (int i = 0; i < 200; ++i) {
                const auto q = qp::generateFermiComputed(rng, tier, kind);
                ok = ok && q.kind == kind && q.tier == tier && q.computed && std::isfinite(q.truth) && q.truth >= 1 && q.truth < 1e14
                     && !q.prompt.empty() && !q.explanation.empty() && !q.category.empty();
                const auto n = intsIn(q.prompt);
                if (tier == 1 && kind == 5) {
                    ok = ok && q.truth == 31536000.0 * static_cast<double>(n[0]);
                    sawSeconds = true;
                }
                if (q.prompt == "Different arrangements of the letters of BANANA") {
                    ok = ok && q.truth == 60;
                    sawBanana = true;
                }
                if (q.prompt == "Different arrangements of the letters of MISSISSIPPI") {
                    ok = ok && q.truth == 34650;
                    sawMississippi = true;
                }
                if (q.prompt == "One in how many five-card hands is a full house?") {
                    ok = ok && std::abs(q.truth - 694.17) < 0.01;
                    sawFullHouse = true;
                }
                if (q.prompt == "Expected tosses of a fair coin until HHTT first appears") {
                    ok = ok && q.truth == 16;
                    sawHhtt = true;
                }
                if (tier == 3 && kind == 11 && n.size() >= 1 && n[0] == 365) {
                    ok = ok && q.truth == 23;
                    saw365 = true;
                }
            }
            check(ok, "computed Fermi kind is complete and in range: tier " + std::to_string(tier) + " kind " + std::to_string(kind));
        }
    check(sawSeconds && sawBanana && sawMississippi && sawFullHouse && sawHhtt && saw365, "Fermi exact values: seconds, BANANA, "
          "MISSISSIPPI, full house, HHTT, birthdays");
    bool distinct = true, facts = true;
    for (int p = 0; p < 200; ++p) {
        const auto paper = qp::generateFermiPaper(rng);
        distinct = distinct && paper[0].kind != paper[2].kind && paper[4].kind != paper[5].kind && paper[7].kind != paper[9].kind;
        facts = facts && !paper[1].computed && !paper[3].computed && !paper[6].computed && !paper[8].computed;
    }
    check(distinct, "two different computed kinds per tier");
    check(facts && qp::fermiFacts().size() == 36, "the 36 facts stay at 2, 4, 7 and 9");
}

void testBettingKinds()
{
    qp::Random rng(7070);
    std::set<int> kinds, wordings;
    std::vector<int> simulated(static_cast<std::size_t>(qp::betEventKindCount()), 0);
    bool simOk = true;
    std::string bad;
    for (int tier = 1; tier <= 3; ++tier)
        for (int i = 0; i < 5000; ++i) {
            const auto o = qp::generateBetOffer(rng, tier);
            kinds.insert(o.kind);
            if (o.kind == 0)
                wordings.insert(o.b);
            auto& n = simulated[static_cast<std::size_t>(o.kind)];
            if (o.kind != 0 && n < 3) {
                ++n;
                int wins = 0;
                const int trials = 20000;
                for (int t = 0; t < trials; ++t)
                    wins += qp::drawBetOutcome(o, rng) ? 1 : 0;
                if (std::abs(static_cast<double>(wins) / trials - o.p) >= 0.015) {
                    simOk = false;
                    bad = o.text;
                }
            }
        }
    check(static_cast<int>(kinds.size()) == qp::betEventKindCount(), "every kind of bet comes up (so each fits some payout)");
    check(static_cast<int>(wordings.size()) == qp::betTierOneWordings(), "every stated-chance wording comes up");
    check(simOk, "every kind of bet wins as often as its chance says: " + bad);
    bool rules = true;
    for (int g = 0; g < 300; ++g) {
        qp::BettingGame game;
        qp::Random r(static_cast<std::uint64_t>(g) + 500);
        game.start(r);
        std::set<int> seenWordings;
        std::vector<int> perKind(static_cast<std::size_t>(qp::betEventKindCount()), 0);
        for (const auto& o : game.offers()) {
            if (o.kind == 0)
                rules = rules && seenWordings.insert(o.b).second;
            else
                rules = rules && ++perKind[static_cast<std::size_t>(o.kind)] <= 2;
        }
    }
    check(rules, "per game: no stated-chance wording twice, no other event more than twice");
}

// Rebuilds a Quick Estimates problem's text from its operands, the way the generator should have written it.
std::string estimationTextFor(const qp::EstimationProblem& p)
{
    using K = qp::EstimationKind;
    const auto f = [](double v) { return qp::formatEstimationNumber(v); };
    const std::string times = " \xC3\x97 ", divide = " \xC3\xB7 ";
    const std::vector<double>& o = p.operands;
    static const char* const sup[10] = {"\xE2\x81\xB0", "\xC2\xB9", "\xC2\xB2", "\xC2\xB3", "\xE2\x81\xB4",
                                        "\xE2\x81\xB5", "\xE2\x81\xB6", "\xE2\x81\xB7", "\xE2\x81\xB8", "\xE2\x81\xB9"};
    switch (p.kind) {
    case K::Multiply:
    case K::DecimalTimes:
    case K::ThreeDigitProduct: return f(o[0]) + times + f(o[1]);
    case K::Divide:
    case K::LongDivision:
    case K::DivideByDecimal: return f(o[0]) + divide + f(o[1]);
    case K::PercentOf: return f(o[0]) + "% of " + f(o[1]);
    case K::RatioPercent: return f(o[0]) + " is what % of " + f(o[1]) + "?";
    case K::TripleProduct: return f(o[0]) + times + f(o[1]) + times + f(o[2]);
    case K::SquareRoot: return "\xE2\x88\x9A" + f(o[0]);
    case K::Mixed: return f(o[0]) + times + f(o[1]) + divide + f(o[2]);
    case K::Growth: {
        const int r = static_cast<int>(o[1]);
        std::string s = f(o[0]) + times + "1." + (r < 10 ? "0" : "") + std::to_string(r);
        for (char c : std::to_string(static_cast<int>(o[2])))
            s += sup[c - '0'];
        return s;
    }
    case K::BigProduct: return f(o[0]) + times + f(o[1]) + " (in millions)";
    }
    return "";
}

double estimationAnswerFor(const qp::EstimationProblem& p)
{
    using K = qp::EstimationKind;
    const std::vector<double>& o = p.operands;
    switch (p.kind) {
    case K::Multiply:
    case K::DecimalTimes:
    case K::ThreeDigitProduct: return o[0] * o[1];
    case K::Divide:
    case K::LongDivision:
    case K::DivideByDecimal: return o[0] / o[1];
    case K::PercentOf: return o[0] * o[1] / 100;
    case K::RatioPercent: return 100 * o[0] / o[1];
    case K::TripleProduct: return o[0] * o[1] * o[2];
    case K::SquareRoot: return std::sqrt(o[0]);
    case K::Mixed: return o[0] * o[1] / o[2];
    case K::Growth: return o[0] * std::pow(1 + o[1] / 100, o[2]);
    case K::BigProduct: return o[0] * o[1] / 1e6;
    }
    return 0;
}

void testEstimation()
{
    using qp::EstimationGrade;
    qp::Random rng(5150);
    for (int k = 0; k < qp::kEstimationKindCount; ++k) {
        const auto kind = static_cast<qp::EstimationKind>(k);
        bool finite = true, answers = true, texts = true, awkward = true, roots = true, tiers = true;
        std::string example;
        for (int i = 0; i < 500; ++i) {
            const qp::EstimationProblem p = qp::generateEstimationProblem(rng, kind);
            finite = finite && std::isfinite(p.answer) && p.answer > 0;
            const double expected = estimationAnswerFor(p);
            answers = answers && std::abs(expected - p.answer) <= 1e-9 * std::abs(expected);
            if (estimationTextFor(p) != p.text) {
                texts = false;
                example = p.text + " vs " + estimationTextFor(p);
            }
            // Whole-number operands (the Growth rate and years aside) are never multiples of ten.
            for (std::size_t j = 0; j < p.operands.size(); ++j) {
                const double v = p.operands[j];
                if (kind == qp::EstimationKind::Growth && j > 0)
                    continue;
                if (v == std::floor(v) && static_cast<long long>(v) % 10 == 0)
                    awkward = false;
            }
            if (kind == qp::EstimationKind::SquareRoot) {
                const long long n = static_cast<long long>(p.operands[0]);
                const long long r = static_cast<long long>(std::llround(std::sqrt(static_cast<double>(n))));
                roots = roots && r * r != n;
            }
            tiers = tiers && p.tier == qp::estimationKindTier(kind) && p.kind == kind && !p.tip.empty()
                    && p.percent == (kind == qp::EstimationKind::RatioPercent);
        }
        const std::string name = qp::estimationKindName(kind);
        check(finite, "estimation " + name + ": answers finite and positive");
        check(answers, "estimation " + name + ": answer from the operands");
        check(texts, "estimation " + name + ": text from the operands (" + example + ")");
        check(awkward, "estimation " + name + ": no round operands");
        check(roots, "estimation " + name + ": no perfect squares");
        check(tiers, "estimation " + name + ": tier, kind, tip and percent flag");
    }
    check(qp::estimationKindTier(qp::EstimationKind::PercentOf) == 1 && qp::estimationKindTier(qp::EstimationKind::SquareRoot) == 2
              && qp::estimationKindTier(qp::EstimationKind::Growth) == 3,
          "estimation tiers");

    check(qp::gradeEstimation(1000, 1049) == EstimationGrade::Right && qp::gradeEstimation(1000, 950) == EstimationGrade::Right,
          "within 5% is right");
    check(qp::gradeEstimation(1000, 1051) == EstimationGrade::Close && qp::gradeEstimation(1000, 1149) == EstimationGrade::Close,
          "within 15% is close");
    check(qp::gradeEstimation(1000, 1151) == EstimationGrade::Wrong && qp::gradeEstimation(1000, -1000) == EstimationGrade::Wrong,
          "beyond 15% is wrong");
    check(qp::estimationPoints(EstimationGrade::Right) == 1 && qp::estimationPoints(EstimationGrade::Close) == 0.5
              && qp::estimationPoints(EstimationGrade::Wrong) == 0,
          "estimation points");
    check(std::abs(qp::estimationError(200, 230) - 0.15) < 1e-12 && qp::estimationError(0, 1) == 1e9, "estimation error");
    check(qp::formatEstimationNumber(18283) == "18,283" && qp::formatEstimationNumber(0.4375) == "0.438"
              && qp::formatEstimationNumber(12.5) == "12.5" && qp::formatEstimationNumber(-3) == "\xE2\x88\x92" "3"
              && qp::formatEstimationNumber(1234567.4) == "1,234,567" && qp::formatEstimationNumber(999) == "999"
              && qp::formatEstimationNumber(2.5) == "2.5" && qp::formatEstimationNumber(0) == "0",
          "formatEstimationNumber");

    // A run: six tier-1 problems, eight tier-2, then tiers 2 and 3; no kind twice in a row, no text twice.
    const auto playRun = [](std::uint64_t seed) {
        qp::Random r(seed);
        qp::EstimationRun run;
        std::vector<qp::EstimationProblem> problems;
        for (int i = 0; i < 60; ++i)
            problems.push_back(run.next(r));
        return problems;
    };
    const auto problems = playRun(42);
    bool schedule = true, alternate = true, fresh = true;
    int third = 0;
    std::set<std::string> seen;
    for (std::size_t i = 0; i < problems.size(); ++i) {
        const int t = problems[i].tier;
        schedule = schedule && (i < 6 ? t == 1 : i < 14 ? t == 2 : t >= 2);
        third += i >= 14 && t == 3 ? 1 : 0;
        alternate = alternate && (i == 0 || problems[i].kind != problems[i - 1].kind);
        fresh = fresh && seen.insert(problems[i].text).second;
    }
    check(schedule && third > 10 && third < 46, "estimation run tier schedule");
    check(alternate, "estimation run never repeats a kind back to back");
    check(fresh, "estimation run never repeats a problem");
    const auto again = playRun(42);
    bool same = again.size() == problems.size();
    for (std::size_t i = 0; same && i < problems.size(); ++i)
        same = again[i].text == problems[i].text && again[i].answer == problems[i].answer;
    check(same, "estimation run is deterministic");

    // Into the mistake deck.
    qp::Random r2(77);
    const qp::EstimationProblem p = qp::generateEstimationProblem(r2, qp::EstimationKind::Multiply);
    const qp::DrillItem d = qp::drillFromEstimation(p);
    check(d.game == "estimates" && d.kind == qp::DrillKind::Estimate && d.value == p.answer
              && std::abs(d.tight - 0.05 * p.answer) < 1e-9 && std::abs(d.loose - 0.15 * p.answer) < 1e-9
              && d.prompt.find(p.text) != std::string::npos && !d.explanation.empty(),
          "drillFromEstimation");
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.6f", p.answer);
    std::snprintf(buf + 32, 32, "%.6f", 1.1 * p.answer);
    check(qp::gradeTyped(d, buf) == qp::DrillGrade::Correct && qp::gradeTyped(d, buf + 32) == qp::DrillGrade::Close,
          "estimation drill grades typed answers");
    qp::EstimationProblem ratio;
    ratio.kind = qp::EstimationKind::RatioPercent;
    ratio.text = "37 is what % of 100?";
    ratio.answer = 37;
    ratio.percent = true;
    const qp::DrillItem rd = qp::drillFromEstimation(ratio);
    check(rd.percent && qp::gradeTyped(rd, "37") == qp::DrillGrade::Correct && qp::gradeTyped(rd, "37%") == qp::DrillGrade::Correct
              && rd.answer == "37%",
          "percent estimation drill");
}

// The answer of a numeric Stats Sprint question worked out again from its data or parameters, and how far
// the rounded value may be from it. Nothing for text questions.
std::optional<std::pair<double, double>> statsExpected(const qp::StatsQuestion& q)
{
    using C = qp::StatsCategory;
    const std::vector<double>& p = q.params;
    const std::vector<double>& x = q.data;
    const auto tail = [](double k) { return k == 1 ? 16.0 : k == 2 ? 2.5 : 0.15; };
    const auto half = [](double k) { return k == 1 ? 34.0 : k == 2 ? 47.5 : 49.85; };
    const auto mean = [&]() { double s = 0; for (double v : x) s += v; return s / static_cast<double>(x.size()); };
    const auto squares = [&]() { const double m = mean(); double s = 0; for (double v : x) s += (v - m) * (v - m); return s; };
    const double fine = 0.0051, coarse = 0.051;
    const int v = q.variant;
    switch (q.category) {
    case C::Centre:
        if (v == 0) return std::make_pair(mean(), fine);
        if (v == 1) { std::vector<double> s = x; std::sort(s.begin(), s.end()); return std::make_pair((s[2] + s[3]) / 2, fine); }
        if (v == 2) return std::make_pair((8 * p[0] - p[1]) / 7, fine);
        return std::nullopt;
    case C::Spread:
        if (v == 0) return std::make_pair(squares() / 5, fine);
        if (v == 1) return std::make_pair(std::sqrt(squares() / 8), fine);
        if (v == 2) return std::make_pair(std::abs(p[1]) * p[0], fine);
        return std::make_pair(squares() / 4, fine);
    case C::Combining:
        if (v == 0) return std::make_pair(std::sqrt(p[0] * p[0] + p[1] * p[1]), fine);
        if (v == 1 || v == 4) return std::make_pair(std::sqrt(p[0] * p[0] + p[1] * p[1] + 2 * p[2] * p[0] * p[1]), coarse);
        if (v == 2) return std::make_pair(p[0] / std::sqrt(p[1]), fine);
        if (v == 3) return std::make_pair(p[0] * std::sqrt(p[1]), fine);
        return std::make_pair(std::sqrt(p[0] * p[1] * p[0] * p[1] + (1 - p[0]) * p[2] * (1 - p[0]) * p[2]), coarse);
    case C::Regression:
        if (v == 0) return std::make_pair(p[0] * p[2] / p[1], fine);
        if (v == 1) return std::make_pair(100 * p[0] * p[0], fine);
        if (v == 2) return std::make_pair(p[1] + p[2] * (p[3] - p[0]), fine);
        if (v == 3) return std::make_pair(p[1] * p[2] > 0 ? p[0] : -p[0], fine);
        if (v == 4) return std::make_pair(p[0] / p[1], fine);
        return std::make_pair(p[0] * p[1] * p[2], fine);
    case C::Normal:
        if (v == 0) return std::make_pair(tail(p[0]), fine);
        if (v == 1) return std::make_pair((p[2] - p[0]) / p[1], fine);
        if (v == 2) return std::make_pair(half(p[0]) + half(p[1]), fine);
        if (v == 3) return std::make_pair(p[0] + p[2] * p[1], fine);
        {
            const double z = (p[0] + p[2]) / std::sqrt(p[1] * p[1] + p[3] * p[3]);
            const double k = std::round(std::abs(z));
            if (std::abs(std::abs(z) - k) > 1e-9 || (k != 1 && k != 2))
                return std::make_pair(-1.0, 0.0);
            return std::make_pair(z > 0 ? 100 - tail(k) : tail(k), fine);
        }
    case C::Distributions:
        if (v == 0) return std::make_pair(p[2] > 0 ? p[0] * p[1] : p[0] * p[1] * (1 - p[1]), fine);
        if (v == 1) return std::make_pair(p[1] > 0 ? std::sqrt(p[0]) : p[0], fine);
        if (v == 2) return std::make_pair((p[1] - p[0]) * (p[1] - p[0]) / 12, fine);
        if (v == 3) return std::make_pair(60 / p[0], fine);
        return std::make_pair(p[1] > 0 ? p[0] - 1 : p[0], fine);
    case C::Sampling:
        if (v == 0) return std::make_pair(2 * p[0] / std::sqrt(p[1]), fine);
        if (v == 1) return std::make_pair((2 * p[0] / p[1]) * (2 * p[0] / p[1]), fine);
        if (v == 2) return std::make_pair(p[1] * p[1] * p[0], fine);
        if (v == 3) return std::make_pair(100 * std::sqrt(p[0] * (1 - p[0]) / p[1]), fine);
        return std::make_pair((p[1] - p[0] / 2) / (std::sqrt(p[0]) / 2), fine);
    case C::TradingStats:
        if (v == 0 || v == 2) return std::make_pair(16 * p[0], fine);
        if (v == 1) return std::make_pair(p[0] / 16, fine);
        if (v == 3) return std::make_pair(2.24 * p[0], fine);
        if (v == 4) return std::make_pair(p[0] * p[1] / 100 / std::sqrt(12.0), coarse);
        if (v == 5) return std::make_pair(tail(p[0]), fine);
        return std::nullopt;
    }
    return std::nullopt;
}

bool endsWith(const std::string& s, const std::string& tail)
{
    return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

void testStatsSprint()
{
    qp::Random rng(2718);
    for (int c = 0; c < qp::kStatsCategoryCount; ++c) {
        const auto category = static_cast<qp::StatsCategory>(c);
        for (int v = 0; v < qp::statsVariantCount(category); ++v) {
            bool ok = true, suffixes = true, recomputed = true, shown = true, kinds = true;
            std::string example;
            for (int i = 0; i < 200; ++i) {
                const auto q = qp::generateStatsQuestion(rng, category, v);
                bool good = q.variant == v && q.category == category && q.tier == qp::statsCategoryTier(category)
                            && q.choices.size() == 5 && q.correct >= 0 && q.correct < 5
                            && q.choices[static_cast<std::size_t>(q.correct)] == q.answer && !q.text.empty() && !q.explanation.empty();
                for (std::size_t a = 0; good && a < q.choices.size(); ++a)
                    for (std::size_t b = a + 1; b < q.choices.size(); ++b)
                        good = good && q.choices[a] != q.choices[b];
                if (!good && example.empty())
                    example = q.text;
                ok = ok && good;
                const auto expected = statsExpected(q);
                kinds = kinds && expected.has_value() == std::isfinite(q.value);
                if (std::isfinite(q.value)) {
                    suffixes = suffixes && q.answer == qp::formatStatsNumber(q.value) + q.suffix;
                    for (const std::string& choice : q.choices)
                        suffixes = suffixes && (q.suffix.empty() ? !endsWith(choice, "%") : endsWith(choice, q.suffix));
                }
                if (expected && std::abs(expected->first - q.value) > expected->second) {
                    recomputed = false;
                    example = q.text + " (" + q.answer + ")";
                }
                for (double d : q.data)
                    shown = shown && q.text.find(qp::formatStatsNumber(d)) != std::string::npos;
            }
            const std::string name = std::string(qp::statsCategoryName(category)) + " v" + std::to_string(v);
            check(ok, "stats " + name + ": five distinct choices, answer in place (" + example + ")");
            check(kinds, "stats " + name + ": numeric value exactly when the answer is a number");
            check(suffixes, "stats " + name + ": answer is the value, same suffix on every choice");
            check(recomputed, "stats " + name + ": answer recomputed from the data or parameters (" + example + ")");
            check(shown, "stats " + name + ": every data value is in the question");
        }
    }

    const auto paperOf = [](std::uint64_t seed) {
        qp::Random r(seed);
        return qp::generateStatsPaper(r, 20);
    };
    bool tiers = true, fresh = true;
    for (std::uint64_t seed = 1; seed <= 50; ++seed) {
        const auto paper = paperOf(seed);
        tiers = tiers && paper.size() == 20;
        std::set<std::string> texts;
        std::set<std::pair<int, int>> templates;
        for (std::size_t i = 0; i < paper.size(); ++i) {
            tiers = tiers && paper[i].tier == (i < 6 ? 1 : i < 14 ? 2 : 3);
            fresh = fresh && texts.insert(paper[i].text).second
                    && templates.insert({static_cast<int>(paper[i].category), paper[i].variant}).second;
        }
    }
    check(tiers, "stats paper: 6 / 8 / 6 by tier");
    check(fresh, "stats paper: no text or template twice");
    const auto a = paperOf(99), b = paperOf(99);
    bool same = a.size() == b.size();
    for (std::size_t i = 0; same && i < a.size(); ++i)
        same = a[i].text == b[i].text && a[i].choices == b[i].choices && a[i].correct == b[i].correct;
    check(same, "stats paper is deterministic");
    check(qp::formatStatsNumber(-2.5) == "\xE2\x88\x92" "2.5" && qp::formatStatsNumber(16) == "16" && qp::formatStatsNumber(0.149) == "0.15",
          "formatStatsNumber");

    const qp::DrillItem d = qp::drillFromStats(a[0]);
    check(d.game == "stats" && d.kind == qp::DrillKind::Choice && qp::gradeChoice(d, a[0].correct) == qp::DrillGrade::Correct
              && qp::gradeChoice(d, (a[0].correct + 1) % 5) == qp::DrillGrade::Wrong && d.choices == a[0].choices,
          "drillFromStats");
}

void testMatrix()
{
    using qp::MatrixFigure;
    using qp::MatrixRule;
    const auto values = [](const std::array<MatrixFigure, 9>& cells, int a) {
        std::array<int, 9> v{};
        for (std::size_t i = 0; i < 9; ++i)
            v[i] = qp::matrixAttribute(cells[i], a);
        return v;
    };
    qp::Random rng(31337);
    for (int tier = 1; tier <= 3; ++tier) {
        bool choicesOk = true, solved = true, varying = true, turning = true, domains = true, latin = true, explained = true;
        for (int i = 0; i < 300; ++i) {
            const qp::MatrixPuzzle p = qp::generateMatrixPuzzle(rng, tier);
            bool good = p.tier == tier && p.choices.size() == 5 && p.correct >= 0 && p.correct < 5
                        && p.choices[static_cast<std::size_t>(p.correct)] == p.cells[8];
            for (std::size_t a = 0; good && a < p.choices.size(); ++a)
                for (std::size_t b = a + 1; b < p.choices.size(); ++b)
                    good = good && p.choices[a] != p.choices[b];
            choicesOk = choicesOk && good;
            int changing = 0;
            for (int a = 0; a < qp::kMatrixAttributeCount; ++a) {
                const auto v = values(p.cells, a);
                std::array<int, 8> known{};
                std::copy(v.begin(), v.begin() + 8, known.begin());
                const std::vector<int> predicted = qp::predictAttribute(known, qp::matrixAttributeDomain(a), a);
                solved = solved && predicted.size() == 1 && predicted[0] == v[8];
                const bool constant = std::all_of(v.begin(), v.end(), [&](int x) { return x == v[0]; });
                changing += constant ? 0 : 1;
                const int lo = a == 1 ? 1 : 0;
                for (const auto& f : p.choices) {
                    const int x = qp::matrixAttribute(f, a);
                    domains = domains && x >= lo && x < lo + qp::matrixAttributeDomain(a);
                }
                for (int x : v)
                    domains = domains && x >= lo && x < lo + qp::matrixAttributeDomain(a);
                if (a == 4 && !constant) {
                    const auto shapes = values(p.cells, 0);
                    turning = turning && std::all_of(shapes.begin(), shapes.end(), [](int s) { return s == 2; });
                }
                if (p.rules[static_cast<std::size_t>(a)] == MatrixRule::Latin)
                    for (std::size_t k = 0; k < 3; ++k)
                        latin = latin && v[3 * k] != v[3 * k + 1] && v[3 * k + 1] != v[3 * k + 2] && v[3 * k] != v[3 * k + 2]
                                && v[k] != v[k + 3] && v[k + 3] != v[k + 6] && v[k] != v[k + 6];
                varying = varying && (p.rules[static_cast<std::size_t>(a)] == MatrixRule::Constant) == constant;
            }
            varying = varying && changing == tier;
            explained = explained && static_cast<int>(p.explanation.size()) == tier + 1;
        }
        const std::string t = "matrix tier " + std::to_string(tier);
        check(choicesOk, t + ": five distinct choices, the answer in place");
        check(solved, t + ": every attribute has exactly one prediction, the answer's");
        check(varying, t + ": exactly `tier` attributes change, as the rules say");
        check(turning, t + ": only triangles turn");
        check(domains, t + ": values in range");
        check(latin, t + ": Latin rows and columns hold three different values");
        check(explained, t + ": one explanation line per rule and one for the rest");
    }

    // The solver, one family at a time (counts unless noted).
    const auto predict = [](std::array<int, 8> k, int attribute) {
        return qp::predictAttribute(k, qp::matrixAttributeDomain(attribute), attribute);
    };
    check(predict({1, 2, 3, 1, 2, 3, 1, 2}, 1) == std::vector<int>{3}, "matrix solver: rows 1 2 3 three times give 3 only");
    check(predict({2, 2, 2, 2, 2, 2, 2, 2}, 1) == std::vector<int>{2}, "matrix solver: constant");
    check(predict({0, 0, 0, 3, 3, 3, 1, 1}, 0) == std::vector<int>{1}, "matrix solver: same along each row");
    check(predict({0, 4, 2, 0, 4, 2, 0, 4}, 0) == std::vector<int>{2}, "matrix solver: same down each column");
    check(predict({0, 1, 2, 1, 2, 0, 2, 0}, 2) == std::vector<int>{1}, "matrix solver: Latin, s = +1");
    check(predict({0, 1, 2, 2, 0, 1, 1, 2}, 3) == std::vector<int>{0}, "matrix solver: Latin, s = -1");
    check(predict({1, 2, 3, 2, 3, 4, 1, 2}, 1) == std::vector<int>{3}, "matrix solver: steps along rows");
    check(predict({4, 4, 4, 3, 3, 3, 2, 2}, 1) == std::vector<int>{2}, "matrix solver: steps down columns");
    check(predict({1, 1, 2, 2, 1, 3, 1, 3}, 1) == std::vector<int>{4}, "matrix solver: row sums");
    check(predict({3, 0, 1, 1, 2, 3, 2, 3}, 4) == std::vector<int>{0}, "matrix solver: turning wraps round");
    check(predict({1, 2, 1, 3, 2, 1, 4, 4}, 1).empty(), "matrix solver: no rule fits");

    const auto paperOf = [](std::uint64_t seed) {
        qp::Random r(seed);
        return qp::generateMatrixPaper(r, 15);
    };
    bool levels = true, distinct = true;
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        const auto paper = paperOf(seed);
        levels = levels && paper.size() == 15;
        std::set<std::vector<int>> grids;
        for (std::size_t i = 0; i < paper.size(); ++i) {
            levels = levels && paper[i].tier == static_cast<int>(i / 5) + 1;
            std::vector<int> key;
            for (const auto& f : paper[i].cells)
                for (int a = 0; a < qp::kMatrixAttributeCount; ++a)
                    key.push_back(qp::matrixAttribute(f, a));
            distinct = distinct && grids.insert(key).second;
        }
    }
    check(levels, "matrix paper: five puzzles at each level, in order");
    check(distinct, "matrix paper: no grid twice");
    const auto a = paperOf(7), b = paperOf(7);
    bool same = a.size() == b.size();
    for (std::size_t i = 0; same && i < a.size(); ++i)
        same = a[i].cells == b[i].cells && a[i].choices == b[i].choices && a[i].correct == b[i].correct;
    check(same, "matrix paper is deterministic");
    check(std::string(qp::matrixShapeName(3)) == "diamond", "matrix shape names");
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
    testEightyVariants();
    testSequences();
    testSequenceKinds();
    testEstimation();
    testProbability();
    testProbabilityKinds();
    testMarket();
    testEtfSim();
    testOptions();
    testOptionsVariants();
    testStatsSprint();
    testBetting();
    testBettingKinds();
    testMultitask();
    testMatrix();
    testOrderBook();
    testBookVariants();
    testBookHalfwayChoices();
    testFermi();
    testFermiKinds();
    testRandom();
    testCalendar();
    testStreak();
    testLeitner();
    testDrill();
    testWorkout();
    std::cout << checks - failures << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
