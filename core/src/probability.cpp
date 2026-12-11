#include "quantcore/probability.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace qp {

namespace {

std::string fmt(double v, int decimals = 2)
{
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.*f", decimals, v);
    std::string s = buf;
    if (s.find('.') != std::string::npos) {
        while (!s.empty() && s.back() == '0')
            s.pop_back();
        if (!s.empty() && s.back() == '.')
            s.pop_back();
    }
    return s;
}

std::string pct(double p)
{
    return fmt(p * 100.0, 1) + "%";
}

ProbabilityQuestion percentQuestion(std::string text, double p, std::string explanation, std::string topic,
                                    double tight = 1.0, double loose = 3.0)
{
    ProbabilityQuestion q;
    q.text = std::move(text);
    q.answer = p * 100.0;
    q.percent = true;
    q.tight = tight;
    q.loose = loose;
    q.explanation = std::move(explanation);
    q.topic = std::move(topic);
    return q;
}

ProbabilityQuestion valueQuestion(std::string text, double v, std::string explanation, std::string topic,
                                  double tightRel = 0.02, double looseRel = 0.07)
{
    ProbabilityQuestion q;
    q.text = std::move(text);
    q.answer = v;
    q.tight = std::max(0.01, std::abs(v) * tightRel);
    q.loose = std::max(0.05, std::abs(v) * looseRel);
    q.explanation = std::move(explanation);
    q.topic = std::move(topic);
    return q;
}

} // namespace

double normalUpperTail(double z)
{
    return 0.5 * std::erfc(z / std::sqrt(2.0));
}

double choose(int n, int k)
{
    if (k < 0 || k > n)
        return 0.0;
    double r = 1.0;
    for (int i = 1; i <= k; ++i)
        r = r * (n - k + i) / i;
    return r;
}

double expectedTossesForPattern(const std::string& pattern)
{
    // Conway: sum of 2^k over every k where the length-k prefix equals the length-k suffix.
    double total = 0.0;
    const std::size_t n = pattern.size();
    for (std::size_t k = 1; k <= n; ++k)
        if (pattern.compare(0, k, pattern, n - k, k) == 0)
            total += std::pow(2.0, static_cast<double>(k));
    return total;
}

double rerollValue(int sides, int rerolls)
{
    double value = (sides + 1) / 2.0; // no rerolls left: take what you get
    for (int r = 0; r < rerolls; ++r) {
        double next = 0.0;
        for (int f = 1; f <= sides; ++f)
            next += std::max<double>(f, value);
        value = next / sides;
    }
    return value;
}

EstimateGrade gradeEstimate(const ProbabilityQuestion& q, double attempt)
{
    const double err = std::abs(attempt - q.answer);
    if (err <= q.tight + 1e-9)
        return EstimateGrade::Exact;
    if (err <= q.loose + 1e-9)
        return EstimateGrade::Close;
    return EstimateGrade::Wrong;
}

// ---- Exact questions: clean answers, typed to one decimal place ----

namespace {

const std::string kMinus = "\xE2\x88\x92";

// Exact answers: full marks when correct to the stated precision, half when nearly right.
ProbabilityQuestion exactPercent(std::string text, double p, std::string explanation, std::string topic)
{
    ProbabilityQuestion q = percentQuestion(std::move(text), p, std::move(explanation), "Exact \xC2\xB7 " + topic, 0.1, 1.0);
    q.estimate = false;
    return q;
}

ProbabilityQuestion exactValue(std::string text, double v, std::string explanation, std::string topic)
{
    ProbabilityQuestion q = valueQuestion(std::move(text), v, std::move(explanation), "Exact \xC2\xB7 " + topic);
    q.tight = std::max(0.01, std::abs(v) * 0.002); // to about 2 decimal places
    q.loose = std::max(0.05, std::abs(v) * 0.03);
    q.estimate = false;
    return q;
}

// Estimates: roughly right is enough; full marks within a few percentage points.
ProbabilityQuestion estimatePercent(std::string text, double p, std::string explanation, std::string topic,
                                    double tight = 2.5, double loose = 6.0)
{
    ProbabilityQuestion q = percentQuestion(std::move(text), p, std::move(explanation), "Estimate \xC2\xB7 " + topic, tight, loose);
    q.estimate = true;
    return q;
}

ProbabilityQuestion estimateValue(std::string text, double v, std::string explanation, std::string topic)
{
    ProbabilityQuestion q = valueQuestion(std::move(text), v, std::move(explanation), "Estimate \xC2\xB7 " + topic, 0.05, 0.12);
    q.estimate = true;
    return q;
}

std::string n2s(long long v)
{
    return std::to_string(v);
}

constexpr int kExactKinds = 10;
constexpr int kEstimateKinds = 10;

ProbabilityQuestion exactQuestion(Random& rng, int kind)
{
    switch (kind) {
    case 0: { // two dice total
        const int k = rng.uniformInt(3, 11);
        const int ways = 6 - std::abs(k - 7);
        return exactPercent("Roll two fair dice. Chance the total is exactly " + n2s(k) + "?", ways / 36.0,
                            n2s(ways) + " of the 36 outcomes give " + n2s(k) + ": " + n2s(ways) + "/36 = " + pct(ways / 36.0), "Dice");
    }
    case 1: { // waiting time for a coin pattern
        static const std::vector<std::string> patterns = {"HH", "HT", "HHH", "HTH", "HHT", "THH", "HTT"};
        const std::string pat = rng.pick(patterns);
        const double e = expectedTossesForPattern(pat);
        return exactValue("Expected number of fair coin tosses until " + pat + " first appears?", e,
                          "Add 2^k for every k where the first k letters equal the last k: " + fmt(e, 0), "Coins");
    }
    case 2: { // one reroll
        const int sides = rng.pick(std::vector<int>{4, 6, 8, 10, 12, 20});
        const double v = rerollValue(sides, 1);
        return exactValue("You are paid the face of a fair " + n2s(sides) + "-sided die, and may reroll once (keeping the "
                          "second roll). Fair value of the game?",
                          v, "Reroll when the first roll is below " + fmt((sides + 1) / 2.0, 1) + ", the value of a fresh roll. "
                             "Value = " + fmt(v, 3), "Games");
    }
    case 3: { // Kelly
        const int pc = rng.pick(std::vector<int>{55, 60, 65, 70, 75});
        const int b = rng.uniformInt(1, 3);
        const double p = pc / 100.0;
        const double f = p - (1 - p) / b;
        return exactPercent("A bet wins with probability " + n2s(pc) + "% and pays " + n2s(b) + " to 1. What percentage of "
                            "your bankroll does the Kelly criterion stake?",
                            f, "f = p " + kMinus + " q/b = " + fmt(p, 2) + " " + kMinus + " " + fmt(1 - p, 2) + "/" + n2s(b) + " = " + pct(f), "Betting");
    }
    case 4: { // fair gambler's ruin
        const int target = rng.pick(std::vector<int>{8, 10, 16, 20, 25, 40});
        const int start = rng.uniformInt(1, target - 1);
        return exactPercent("You have $" + n2s(start) + " and make fair $1 coin-flip bets. Chance you reach $" + n2s(target)
                            + " before going broke?",
                            static_cast<double>(start) / target,
                            "A fair game is a martingale, so P(win) = start / target = " + n2s(start) + "/" + n2s(target), "Games");
    }
    case 5: { // Bayes with counts
        const int sick = rng.pick(std::vector<int>{10, 20, 40, 50, 100});
        const int caught = sick * rng.pick(std::vector<int>{8, 9}) / 10;
        const int falsePos = rng.pick(std::vector<int>{18, 27, 36, 45, 60, 90});
        const double p = static_cast<double>(caught) / (caught + falsePos);
        return exactPercent("Out of 1,000 people, " + n2s(sick) + " have a condition. A test flags " + n2s(caught)
                            + " of them, and also flags " + n2s(falsePos) + " healthy people. You are flagged: chance you have it?",
                            p, "Only the flagged people matter: " + n2s(caught) + " / (" + n2s(caught) + " + " + n2s(falsePos) + ") = " + pct(p),
                            "Bayes");
    }
    case 6: { // two cards
        switch (rng.uniformInt(0, 2)) {
        case 0:
            return exactPercent("Draw two cards from a shuffled deck. Chance they are the same suit?", 12.0 / 51,
                                "Whatever the first card, 12 of the 51 left match its suit: 12/51 = " + pct(12.0 / 51), "Cards");
        case 1:
            return exactPercent("Draw two cards from a shuffled deck. Chance they are a pair (same rank)?", 3.0 / 51,
                                "3 of the 51 cards left match the first card's rank: 3/51 = " + pct(3.0 / 51), "Cards");
        default:
            return exactPercent("Draw two cards from a shuffled deck. Chance both are hearts?", 13.0 / 52 * 12.0 / 51,
                                "13/52 \xC3\x97 12/51 = " + pct(13.0 / 52 * 12.0 / 51), "Cards");
        }
    }
    case 7: { // repeats in a row
        const int sides = rng.pick(std::vector<int>{4, 6, 8, 10});
        if (rng.chance(0.5))
            return exactValue("Roll a fair " + n2s(sides) + "-sided die until two rolls in a row show the same face. "
                              "Expected number of rolls?",
                              sides + 1.0, "One roll to start, then each roll matches the last with chance 1/" + n2s(sides)
                                           + ": 1 + " + n2s(sides) + " = " + n2s(sides + 1), "Expectation");
        return exactValue("Roll a fair " + n2s(sides) + "-sided die until you roll two " + n2s(sides) + "s in a row. Expected number of rolls?",
                          sides * (sides + 1.0), "E = n + n\xC2\xB2 for a 1/n event twice running: " + n2s(sides * (sides + 1)), "Expectation");
    }
    case 8: { // variance of a dice sum
        const int n = rng.pick(std::vector<int>{2, 3, 4, 6, 12});
        const double var = n * 35.0 / 12;
        return exactValue("Roll " + n2s(n) + " fair dice. Variance of the total?", var,
                          "One die has variance 35/12; independent variances add: " + n2s(n) + " \xC3\x97 35/12 = " + fmt(var, 3), "Expectation");
    }
    default: { // first to roll the top face
        const int sides = rng.pick(std::vector<int>{2, 4, 6, 8, 10});
        const double p = static_cast<double>(sides) / (2 * sides - 1);
        return exactPercent("You and a friend take turns rolling a fair " + n2s(sides) + "-sided die; the first to roll a "
                            + n2s(sides) + " wins. You go first. Chance you win?",
                            p, "p = s / (1 " + kMinus + " (1 " + kMinus + " s)\xC2\xB2) with s = 1/" + n2s(sides) + ", which is "
                               + n2s(sides) + "/" + n2s(2 * sides - 1) + " = " + pct(p), "Games");
    }
    }
}

ProbabilityQuestion estimateQuestion(Random& rng, int kind)
{
    switch (kind) {
    case 0: { // at least one six
        const int n = rng.pick(std::vector<int>{3, 4, 6, 8, 10, 12, 18, 24});
        const double p = 1.0 - std::pow(5.0 / 6.0, n);
        return estimatePercent("Roll a fair die " + n2s(n) + " times. Estimate the chance of at least one six.", p,
                               "1 " + kMinus + " (5/6)^" + n2s(n) + " = " + pct(p) + ". Handy: (5/6)^4 \xE2\x89\x88 0.48, (5/6)^6 \xE2\x89\x88 1/3.", "Dice");
    }
    case 1: { // birthday
        const int n = rng.pick(std::vector<int>{10, 15, 20, 23, 30, 40, 50});
        double none = 1.0;
        for (int i = 0; i < n; ++i)
            none *= (365.0 - i) / 365.0;
        return estimatePercent("In a room of " + n2s(n) + " people, estimate the chance at least two share a birthday.", 1.0 - none,
                               "1 " + kMinus + " e^(" + kMinus + "n\xC2\xB2/730) is close: exact " + pct(1.0 - none) + ". At 23 people it passes 50%.",
                               "Birthdays", 3.0, 7.0);
    }
    case 2: { // 100 coin flips, normal approximation
        const int k = rng.pick(std::vector<int>{55, 58, 60, 62, 65});
        double p = 0.0;
        for (int i = k; i <= 100; ++i)
            p += std::exp(std::log(choose(100, i)) - 100 * std::log(2.0));
        const double z = (k - 0.5 - 50.0) / 5.0;
        return estimatePercent("Flip a fair coin 100 times. Estimate the chance of at least " + n2s(k) + " heads.", p,
                               "Mean 50, sd 5. z = (" + n2s(k) + " " + kMinus + " 0.5 " + kMinus + " 50)/5 = " + fmt(z, 1) + ", so about "
                                   + pct(normalUpperTail(z)) + ". Exact: " + pct(p) + ". Remember 1 sd \xE2\x86\x92 16%, 2 sd \xE2\x86\x92 2.3%.",
                               "Coins");
    }
    case 3: { // coupon collector
        const int sides = rng.pick(std::vector<int>{4, 6, 8, 10, 12});
        double h = 0.0;
        for (int i = 1; i <= sides; ++i)
            h += 1.0 / i;
        return estimateValue("Estimate the expected number of rolls of a fair " + n2s(sides) + "-sided die until every face has appeared.",
                             sides * h, "Coupon collector: n(1 + 1/2 + ... + 1/n) \xE2\x89\x88 n(ln n + 0.58) = " + fmt(sides * h, 1), "Expectation");
    }
    case 4: { // distinct faces seen
        const int sides = rng.pick(std::vector<int>{6, 10, 20});
        const int n = sides * rng.pick(std::vector<int>{1, 2});
        const double e = sides * (1.0 - std::pow((sides - 1.0) / sides, n));
        return estimateValue("Roll a fair " + n2s(sides) + "-sided die " + n2s(n) + " times. Estimate the expected number of different faces seen.",
                             e, "Each face is missed with chance (1 " + kMinus + " 1/n)^rolls \xE2\x89\x88 e^(" + kMinus + "rolls/n): "
                                    + n2s(sides) + " \xC3\x97 (1 " + kMinus + " that) = " + fmt(e, 1), "Expectation");
    }
    case 5: { // Bayes with rates
        const double prev = rng.pick(std::vector<double>{0.01, 0.02, 0.05, 0.10});
        const double sens = rng.pick(std::vector<double>{0.90, 0.95, 0.99});
        const double fp = rng.pick(std::vector<double>{0.05, 0.10});
        const double post = prev * sens / (prev * sens + (1 - prev) * fp);
        return estimatePercent("A condition affects " + fmt(prev * 100, 0) + "% of people. A test catches " + fmt(sens * 100, 0)
                                   + "% of cases and flags " + fmt(fp * 100, 0) + "% of healthy people. You test positive: "
                                   "estimate the chance you have it.",
                               post, "Think of 1,000 people: " + fmt(1000 * prev * sens, 1) + " true positives against "
                                         + fmt(1000 * (1 - prev) * fp, 1) + " false ones, so " + pct(post), "Bayes");
    }
    case 6: { // at least one ace
        const int h = rng.pick(std::vector<int>{2, 4, 5, 7, 10, 13});
        const double p = 1.0 - choose(48, h) / choose(52, h);
        return estimatePercent("Deal " + n2s(h) + " cards from a shuffled deck. Estimate the chance of at least one ace.", p,
                               "1 " + kMinus + " C(48," + n2s(h) + ")/C(52," + n2s(h) + ") = " + pct(p) + ". Roughly 1 " + kMinus
                                   + " (12/13)^" + n2s(h) + ".", "Cards");
    }
    case 7: { // biased gambler's ruin
        const int pc = rng.pick(std::vector<int>{45, 47, 48, 52, 53, 55});
        const int target = rng.pick(std::vector<int>{10, 20});
        const int start = target / 2;
        const double p = pc / 100.0, r = (1 - p) / p;
        const double prob = (1 - std::pow(r, start)) / (1 - std::pow(r, target));
        return estimatePercent("You have $" + n2s(start) + " and bet $1 at a time, winning each bet with probability " + n2s(pc)
                                   + "%. Estimate the chance you reach $" + n2s(target) + " before going broke.",
                               prob, "From halfway, P = 1/(1 + r^" + n2s(start) + ") with r = q/p = " + fmt(r, 3) + ": " + pct(prob)
                                         + ". A small edge matters a lot over many bets.", "Games", 3.0, 7.0);
    }
    case 8: { // exactly half heads
        const int n = rng.pick(std::vector<int>{10, 20, 50, 100});
        const double p = std::exp(std::log(choose(n, n / 2)) - n * std::log(2.0));
        return estimatePercent("Flip a fair coin " + n2s(n) + " times. Estimate the chance of exactly " + n2s(n / 2) + " heads.", p,
                               "About \xE2\x88\x9A(2/(\xCF\x80n)) = 0.8/\xE2\x88\x9An: " + pct(std::sqrt(2.0 / (3.14159265358979 * n)))
                                   + ". Exact: " + pct(p), "Coins", 1.5, 4.0);
    }
    default: { // expected maximum
        const int sides = rng.pick(std::vector<int>{6, 10, 20});
        const int n = rng.uniformInt(2, 5);
        double e = 0.0;
        for (int k = 1; k <= sides; ++k)
            e += 1.0 - std::pow((k - 1.0) / sides, n);
        return estimateValue("Roll " + n2s(n) + " fair " + n2s(sides) + "-sided dice. Estimate the expected value of the highest.", e,
                             "Roughly n/(n + 1) of the way up the range: E = \xCE\xA3 P(max \xE2\x89\xA5 k) = " + fmt(e, 2), "Expectation");
    }
    }
}

} // namespace

int probabilityKindCount()
{
    return kExactKinds + kEstimateKinds;
}

ProbabilityQuestion generateProbabilityQuestion(Random& rng, int kind)
{
    kind %= probabilityKindCount();
    return kind < kExactKinds ? exactQuestion(rng, kind) : estimateQuestion(rng, kind - kExactKinds);
}

std::vector<ProbabilityQuestion> generateProbabilitySet(Random& rng, int count)
{
    // Half exact, half estimates, each from a different kind, in shuffled order.
    std::vector<int> exact(kExactKinds), estimates(kEstimateKinds);
    for (int i = 0; i < kExactKinds; ++i)
        exact[static_cast<std::size_t>(i)] = i;
    for (int i = 0; i < kEstimateKinds; ++i)
        estimates[static_cast<std::size_t>(i)] = kExactKinds + i;
    rng.shuffle(exact.begin(), exact.end());
    rng.shuffle(estimates.begin(), estimates.end());
    std::vector<int> kinds;
    for (int i = 0; static_cast<int>(kinds.size()) < count; ++i) {
        const auto& from = (i % 2 == 0) ? exact : estimates;
        kinds.push_back(from[static_cast<std::size_t>((i / 2) % static_cast<int>(from.size()))]);
    }
    rng.shuffle(kinds.begin(), kinds.end());
    std::vector<ProbabilityQuestion> set;
    for (int k : kinds)
        set.push_back(generateProbabilityQuestion(rng, k));
    return set;
}

} // namespace qp
