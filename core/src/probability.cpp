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

// Estimates: a sensible estimate gets full marks. Within 20% of the answer (at least 5 percentage points)
// is full marks, within 40% (at least 10 points) half.
ProbabilityQuestion estimatePercent(std::string text, double p, std::string explanation, std::string topic)
{
    const double answer = p * 100.0;
    ProbabilityQuestion q = percentQuestion(std::move(text), p, std::move(explanation), "Estimate \xC2\xB7 " + topic,
                                            std::max(5.0, 0.20 * answer), std::max(10.0, 0.40 * answer));
    q.estimate = true;
    return q;
}

// Within 10% (at least 0.05) full marks, within 25% (at least 0.15) half.
ProbabilityQuestion estimateValue(std::string text, double v, std::string explanation, std::string topic)
{
    ProbabilityQuestion q = valueQuestion(std::move(text), v, std::move(explanation), "Estimate \xC2\xB7 " + topic, 0.10, 0.25);
    q.tight = std::max(0.05, std::abs(v) * 0.10);
    q.loose = std::max(0.15, std::abs(v) * 0.25);
    q.estimate = true;
    return q;
}

std::string n2s(long long v)
{
    return std::to_string(v);
}

constexpr int kExactKinds = 20;
constexpr int kEstimateKinds = 20;

// Ways three dice total `k`.
int threeDiceWays(int k)
{
    int ways = 0;
    for (int a = 1; a <= 6; ++a)
        for (int b = 1; b <= 6; ++b)
            for (int c = 1; c <= 6; ++c)
                ways += a + b + c == k ? 1 : 0;
    return ways;
}

std::string frac(long long num, long long den)
{
    return n2s(num) + "/" + n2s(den);
}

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
    case 9: { // first to roll the top face
        const int sides = rng.pick(std::vector<int>{2, 4, 6, 8, 10});
        const double p = static_cast<double>(sides) / (2 * sides - 1);
        return exactPercent("You and a friend take turns rolling a fair " + n2s(sides) + "-sided die; the first to roll a "
                            + n2s(sides) + " wins. You go first. Chance you win?",
                            p, "p = s / (1 " + kMinus + " (1 " + kMinus + " s)\xC2\xB2) with s = 1/" + n2s(sides) + ", which is "
                               + n2s(sides) + "/" + n2s(2 * sides - 1) + " = " + pct(p), "Games");
    }
    case 10: { // three dice total
        const int k = rng.uniformInt(4, 17);
        const int ways = threeDiceWays(k);
        return exactPercent("Roll three fair dice. Chance the total is exactly " + n2s(k) + "?", ways / 216.0,
                            n2s(ways) + " of the 216 outcomes give " + n2s(k) + ": " + frac(ways, 216) + " = " + pct(ways / 216.0), "Dice");
    }
    case 11: { // a double, given a high total
        const int k = rng.uniformInt(6, 11);
        int total = 0, doubles = 0;
        for (int a = 1; a <= 6; ++a)
            for (int b = 1; b <= 6; ++b)
                if (a + b >= k) {
                    ++total;
                    doubles += a == b ? 1 : 0;
                }
        return exactPercent("Roll two fair dice. Given the total is at least " + n2s(k) + ", chance it is a double?",
                            static_cast<double>(doubles) / total,
                            n2s(total) + " outcomes total " + n2s(k) + " or more, and " + n2s(doubles) + " of them are doubles: "
                                + frac(doubles, total) + " = " + pct(static_cast<double>(doubles) / total), "Dice");
    }
    case 12: { // two balls from an urn
        const int r = rng.uniformInt(2, 8);
        const int b = rng.uniformInt(2, 8);
        const int which = rng.uniformInt(0, 2);
        const int n = r + b;
        const int pairs = n * (n - 1);
        const std::string urn = "An urn holds " + n2s(r) + " red and " + n2s(b) + " blue balls. Draw two without replacement. ";
        if (which == 0)
            return exactPercent(urn + "Chance both are red?", static_cast<double>(r * (r - 1)) / pairs,
                                n2s(r) + "/" + n2s(n) + " \xC3\x97 " + n2s(r - 1) + "/" + n2s(n - 1) + " = " + pct(static_cast<double>(r * (r - 1)) / pairs), "Urns");
        if (which == 1)
            return exactPercent(urn + "Chance of one of each colour?", 2.0 * r * b / pairs,
                                "Red then blue or blue then red: 2 \xC3\x97 " + n2s(r) + " \xC3\x97 " + n2s(b) + " / (" + n2s(n) + " \xC3\x97 "
                                    + n2s(n - 1) + ") = " + pct(2.0 * r * b / pairs), "Urns");
        const double same = static_cast<double>(r * (r - 1) + b * (b - 1)) / pairs;
        return exactPercent(urn + "Chance they are the same colour?", same,
                            "Both red or both blue: (" + n2s(r * (r - 1)) + " + " + n2s(b * (b - 1)) + ") / " + n2s(pairs) + " = " + pct(same), "Urns");
    }
    case 13: { // paid the square of a die
        const int s = rng.pick(std::vector<int>{4, 6, 8, 10, 12, 20});
        const double v = (s + 1.0) * (2.0 * s + 1.0) / 6.0;
        return exactValue("You win $f\xC2\xB2, where f is the face of a fair " + n2s(s) + "-sided die. Fair value of the game?", v,
                          "E[f\xC2\xB2] = (1\xC2\xB2 + ... + s\xC2\xB2)/s = (s + 1)(2s + 1)/6 = " + fmt(v, 3), "Expectation");
    }
    case 14: { // rolls until a high face
        const int s = rng.pick(std::vector<int>{6, 8, 10, 12, 20});
        const int k = rng.uniformInt(2, s);
        const double e = static_cast<double>(s) / (s - k + 1);
        return exactValue("Roll a fair " + n2s(s) + "-sided die until you get " + n2s(k) + " or more. Expected number of rolls?", e,
                          "Each roll succeeds with chance " + frac(s - k + 1, s) + ", so on average " + frac(s, s - k + 1) + " = " + fmt(e, 3) + " rolls",
                          "Expectation");
    }
    case 15: { // coins
        if (rng.chance(0.5)) {
            const int n = rng.uniformInt(4, 8);
            const int k = rng.uniformInt(1, n - 1);
            const double p = choose(n, k) / static_cast<double>(1LL << n);
            return exactPercent("Flip " + n2s(n) + " fair coins. Chance of exactly " + n2s(k) + (k == 1 ? " head?" : " heads?"), p,
                                "C(" + n2s(n) + "," + n2s(k) + ") / 2^" + n2s(n) + " = " + fmt(choose(n, k), 0) + "/" + n2s(1LL << n) + " = " + pct(p), "Coins");
        }
        const int n = rng.uniformInt(3, 6);
        const double p = 1.0 / static_cast<double>((1LL << n) - 1);
        return exactPercent("Flip " + n2s(n) + " fair coins. Given at least one is heads, chance all are heads?", p,
                            "Of the " + n2s(1LL << n) + " outcomes, " + n2s((1LL << n) - 1) + " have a head and one is all heads: " + pct(p), "Coins");
    }
    case 16: { // all the cards alike
        const int which = rng.uniformInt(0, 2);
        if (which == 0) {
            const int k = rng.uniformInt(2, 3);
            const double p = choose(13, k) / choose(52, k);
            return exactPercent("Deal " + n2s(k) + " cards from a shuffled deck. Chance " + (k == 2 ? "both" : "all") + " are hearts?", p,
                                "C(13," + n2s(k) + ") / C(52," + n2s(k) + ") = " + pct(p), "Cards");
        }
        if (which == 1) {
            const int k = rng.uniformInt(2, 4);
            const double p = choose(26, k) / choose(52, k);
            return exactPercent("Deal " + n2s(k) + " cards from a shuffled deck. Chance " + (k == 2 ? "both" : "all") + " are red?", p,
                                "C(26," + n2s(k) + ") / C(52," + n2s(k) + ") = " + pct(p), "Cards");
        }
        const int k = rng.uniformInt(2, 5);
        const double p = choose(48, k) / choose(52, k);
        return exactPercent("Deal " + n2s(k) + " cards from a shuffled deck. Chance none is an ace?", p,
                            "C(48," + n2s(k) + ") / C(52," + n2s(k) + ") = " + pct(p), "Cards");
    }
    case 17: { // linearity of expectation
        const int which = rng.uniformInt(0, 5);
        switch (which) {
        case 0: {
            const int k = rng.uniformInt(5, 26);
            return exactValue("Deal " + n2s(k) + " cards from a shuffled deck. Expected number of aces?", 4.0 * k / 52,
                              "Each card is an ace with chance 4/52, and expectations add: " + n2s(k) + " \xC3\x97 4/52 = " + fmt(4.0 * k / 52, 3), "Expectation");
        }
        case 1: {
            const int n = rng.pick(std::vector<int>{9, 12, 15, 30});
            return exactValue("Roll a fair die " + n2s(n) + " times. Expected number of sixes?", n / 6.0,
                              n2s(n) + " \xC3\x97 1/6 = " + fmt(n / 6.0, 3), "Expectation");
        }
        case 2: {
            const int r = rng.uniformInt(3, 10);
            const int b = rng.uniformInt(3, 10);
            const int k = rng.uniformInt(2, r + b - 1);
            const double e = static_cast<double>(k) * r / (r + b);
            return exactValue("An urn holds " + n2s(r) + " red and " + n2s(b) + " blue balls. Draw " + n2s(k)
                                  + " without replacement. Expected number of red balls?", e,
                              "Each draw is red with chance " + frac(r, r + b) + ", replacement or not: " + n2s(k) + " \xC3\x97 " + frac(r, r + b) + " = " + fmt(e, 3),
                              "Expectation");
        }
        case 3:
            return exactValue("Turn over the cards of a shuffled deck one at a time. Expected position of the first ace?", 53.0 / 5,
                              "The 4 aces split the 48 other cards into 5 equal gaps on average: 1 + 48/5 = 53/5 = 10.6", "Expectation");
        case 4:
            return exactValue("Turn over the cards of a shuffled deck one at a time. Expected position of the first heart?", 53.0 / 14,
                              "The 13 hearts split the 39 other cards into 14 gaps: 1 + 39/14 = 53/14 = " + fmt(53.0 / 14, 3), "Expectation");
        default:
            return exactValue("Turn over the cards of a shuffled deck one at a time. Expected position of the first king?", 53.0 / 5,
                              "The 4 kings split the 48 other cards into 5 gaps: 1 + 48/5 = 10.6", "Expectation");
        }
    }
    case 18: { // biased coin
        const int tenths = rng.uniformInt(2, 8);
        const double p = tenths / 10.0, q = 1.0 - p;
        if (rng.chance(0.5))
            return exactValue("A coin lands heads with probability " + fmt(p, 1) + ". Expected number of flips until the first head?", 1.0 / p,
                              "A geometric wait: 1/p = " + fmt(1.0 / p, 3), "Coins");
        const double e = 1.0 + p / q + q / p;
        return exactValue("A coin lands heads with probability " + fmt(p, 1) + ". Expected number of flips until you have seen both faces?", e,
                          "After the first flip, wait for the other face: 1 + p \xC3\xB7 q + q \xC3\xB7 p = " + fmt(e, 3), "Coins");
    }
    default: { // two dice: expected max, min, gap, product, sum of squares
        const int which = rng.uniformInt(0, 4);
        int total = 0;
        for (int a = 1; a <= 6; ++a)
            for (int b = 1; b <= 6; ++b)
                total += which == 0 ? std::max(a, b) : which == 1 ? std::min(a, b) : which == 2 ? std::abs(a - b)
                         : which == 3 ? a * b : a * a + b * b;
        static const std::vector<std::string> what = {"the higher face", "the lower face", "the higher face minus the lower face",
                                                      "the product of the faces", "the sum of the squares of the faces"};
        const double e = total / 36.0;
        return exactValue("Roll two fair dice. Expected value of " + what[static_cast<std::size_t>(which)] + "?", e,
                          "Add it up over the 36 outcomes: " + n2s(total) + "/36 = " + fmt(e, 3), "Dice");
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
                               "Birthdays");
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
                                         + ". A small edge matters a lot over many bets.", "Games");
    }
    case 8: { // exactly half heads
        const int n = rng.pick(std::vector<int>{10, 20, 50, 100});
        const double p = std::exp(std::log(choose(n, n / 2)) - n * std::log(2.0));
        return estimatePercent("Flip a fair coin " + n2s(n) + " times. Estimate the chance of exactly " + n2s(n / 2) + " heads.", p,
                               "About \xE2\x88\x9A(2/(\xCF\x80n)) = 0.8/\xE2\x88\x9An: " + pct(std::sqrt(2.0 / (3.14159265358979 * n)))
                                   + ". Exact: " + pct(p), "Coins");
    }
    case 9: { // expected maximum
        const int sides = rng.pick(std::vector<int>{6, 10, 20});
        const int n = rng.uniformInt(2, 5);
        double e = 0.0;
        for (int k = 1; k <= sides; ++k)
            e += 1.0 - std::pow((k - 1.0) / sides, n);
        return estimateValue("Roll " + n2s(n) + " fair " + n2s(sides) + "-sided dice. Estimate the expected value of the highest.", e,
                             "Roughly n/(n + 1) of the way up the range: E = \xCE\xA3 P(max \xE2\x89\xA5 k) = " + fmt(e, 2), "Expectation");
    }
    case 10: { // 1-in-N chances, many tries
        const int n = rng.pick(std::vector<int>{50, 100, 365, 1000});
        const int halves = rng.pick(std::vector<int>{1, 2, 4, 6}); // tries = halves/2 × N
        const int tries = halves * n / 2;
        const double p = 1.0 - std::pow(1.0 - 1.0 / n, tries);
        return estimatePercent("Something has a 1 in " + n2s(n) + " chance each try. Estimate the chance it happens at least once in "
                                   + n2s(tries) + " tries.", p,
                               "1 " + kMinus + " (1 " + kMinus + " 1/" + n2s(n) + ")^" + n2s(tries) + " \xE2\x89\x88 1 " + kMinus + " e^" + kMinus
                                   + fmt(static_cast<double>(tries) / n, 2) + " = " + pct(p), "Approximations");
    }
    case 11: { // sums and returns: the normal approximation
        if (rng.chance(0.5)) {
            const int n = rng.pick(std::vector<int>{20, 36, 50, 100});
            const int zHalves = rng.uniformInt(1, 4); // z = 0.5 .. 2
            const double mean = 3.5 * n, sd = std::sqrt(35.0 * n / 12.0);
            const int m = static_cast<int>(std::lround(mean + zHalves * 0.5 * sd));
            // Exact distribution of the total by dynamic programming.
            std::vector<double> dist(static_cast<std::size_t>(6 * n + 1), 0.0);
            dist[0] = 1.0;
            for (int d = 0; d < n; ++d) {
                std::vector<double> next(dist.size(), 0.0);
                for (std::size_t t = 0; t < dist.size(); ++t)
                    if (dist[t] > 0)
                        for (std::size_t f = 1; f <= 6 && t + f < dist.size(); ++f)
                            next[t + f] += dist[t] / 6.0;
                dist.swap(next);
            }
            double p = 0.0;
            for (std::size_t t = static_cast<std::size_t>(m); t < dist.size(); ++t)
                p += dist[t];
            return estimatePercent("Roll " + n2s(n) + " fair dice. Estimate the chance the total is at least " + n2s(m) + ".", p,
                                   "Mean " + fmt(mean, 1) + ", sd \xE2\x88\x9A(" + n2s(n) + " \xC3\x97 35/12) = " + fmt(sd, 2) + ", so " + n2s(m)
                                       + " is about " + fmt(zHalves * 0.5, 1) + " sd up: about " + pct(normalUpperTail(zHalves * 0.5)) + ". Exact: " + pct(p),
                                   "Normal");
        }
        const int sigmaHalves = rng.uniformInt(2, 4); // 1%, 1.5%, 2%
        const int zHalves = rng.uniformInt(2, 5);     // 1 .. 2.5 sd
        const double sigma = sigmaHalves * 0.5, z = zHalves * 0.5;
        const double p = normalUpperTail(z);
        return estimatePercent("A stock's daily returns are roughly normal with mean 0 and standard deviation " + fmt(sigma, 1)
                                   + "%. Estimate the chance of a day worse than " + kMinus + fmt(sigma * z, 2) + "%.", p,
                               "That is " + fmt(z, 1) + " sd down: " + pct(p) + ". Remember 1 sd \xE2\x86\x92 16%, 2 sd \xE2\x86\x92 2.3%.", "Normal");
    }
    case 12: { // expected gap between heads and tails
        const int n = rng.pick(std::vector<int>{16, 36, 64, 100});
        double e = 0.0;
        for (int k = 0; k <= n; ++k)
            e += std::exp(std::log(choose(n, k)) - n * std::log(2.0)) * std::abs(2 * k - n);
        return estimateValue("Flip a fair coin " + n2s(n) + " times. Estimate the expected size of the gap between heads and tails.", e,
                             "About \xE2\x88\x9A(2n/\xCF\x80) = " + fmt(std::sqrt(2.0 * n / 3.14159265358979), 2) + ". Exact: " + fmt(e, 2), "Coins");
    }
    case 13: { // shared birthdays: expected pairs
        const int n = rng.pick(std::vector<int>{20, 30, 50, 100});
        const int m = rng.pick(std::vector<int>{365, 1000});
        const double e = n * (n - 1) / 2.0 / m;
        return estimateValue(n2s(n) + " people each pick one of " + n2s(m) + " days at random. Estimate the expected number of pairs "
                             "who picked the same day.", e,
                             "C(" + n2s(n) + ",2) = " + n2s(n * (n - 1) / 2) + " pairs, each matching with chance 1/" + n2s(m) + ": " + fmt(e, 2), "Birthdays");
    }
    case 14: { // a run of heads
        const int k = rng.pick(std::vector<int>{3, 4, 5});
        const int n = rng.pick(std::vector<int>{10, 20, 50});
        // Chance of no run of k: track the current run length.
        std::vector<double> run(static_cast<std::size_t>(k), 0.0);
        run[0] = 1.0;
        for (int i = 0; i < n; ++i) {
            std::vector<double> next(run.size(), 0.0);
            for (std::size_t r = 0; r < run.size(); ++r) {
                next[0] += run[r] / 2;                 // tails
                if (r + 1 < run.size())
                    next[r + 1] += run[r] / 2;         // heads, still short of a run
            }
            run.swap(next);
        }
        double none = 0.0;
        for (double v : run)
            none += v;
        return estimatePercent("Flip a fair coin " + n2s(n) + " times. Estimate the chance of a run of at least " + n2s(k) + " heads in a row.",
                               1.0 - none, "Track the current run length step by step: " + pct(1.0 - none)
                                               + ". Rough guide: about n/2^(k+1) runs start in n flips.", "Coins");
    }
    case 15: { // draws until the first repeat
        const int n = rng.pick(std::vector<int>{52, 100, 365, 1000});
        double e = 0.0, distinct = 1.0;
        for (int k = 0; k <= n && distinct > 1e-15; ++k) {
            e += distinct;
            distinct *= static_cast<double>(n - k) / n;
        }
        return estimateValue("Draw with replacement from " + n2s(n) + " equally likely items. Estimate the expected number of draws "
                             "until one repeats.", e,
                             "About \xE2\x88\x9A(\xCF\x80n/2) + 2/3 = " + fmt(std::sqrt(3.14159265358979 * n / 2) + 2.0 / 3, 1) + ". Exact: " + fmt(e, 2),
                             "Birthdays");
    }
    case 16: { // the double-headed coin
        const int n = rng.pick(std::vector<int>{10, 100, 1000});
        const int k = rng.uniformInt(3, 10);
        const double w = static_cast<double>(1LL << k);
        const double p = w / (w + n - 1);
        return estimatePercent("One of " + n2s(n) + " coins is double-headed; the rest are fair. You pick one at random and flip it "
                                   + n2s(k) + " times: all heads. Estimate the chance it is the double-headed coin.", p,
                               "Odds 1 : " + n2s(n - 1) + " before, times 2^" + n2s(k) + " = " + n2s(1LL << k) + " for the evidence: "
                                   + n2s(1LL << k) + " / (" + n2s(1LL << k) + " + " + n2s(n - 1) + ") = " + pct(p), "Bayes");
    }
    case 17: { // several rerolls
        const int s = rng.pick(std::vector<int>{6, 10, 20});
        const int r = rng.uniformInt(2, 3);
        const double v = rerollValue(s, r);
        return estimateValue("You are paid the face of a fair " + n2s(s) + "-sided die and may reroll up to " + n2s(r)
                             + " times, keeping the last roll. Estimate the fair value of the game.", v,
                             "Work back from the last roll: keep a roll only when it beats the value of rolling on. Value = " + fmt(v, 2), "Games");
    }
    case 18: { // all different ranks
        const int k = rng.uniformInt(2, 6);
        double ways = choose(13, k);
        for (int i = 0; i < k; ++i)
            ways *= 4;
        const double p = ways / choose(52, k);
        return estimatePercent("Deal " + n2s(k) + " cards from a shuffled deck. Estimate the chance they are all different ranks.", p,
                               "C(13," + n2s(k) + ") \xC3\x97 4^" + n2s(k) + " / C(52," + n2s(k) + ") = " + pct(p), "Cards");
    }
    default: { // hats: nobody gets their own
        const int n = rng.pick(std::vector<int>{4, 5, 6, 10, 52});
        double p = 0.0, term = 1.0;
        for (int i = 0; i <= n; ++i) {
            if (i > 0)
                term /= -static_cast<double>(i);
            p += term;
        }
        return estimatePercent(n2s(n) + " people throw their hats in a pile and each takes one at random. Estimate the chance nobody gets "
                               "their own hat.", p,
                               "1 " + kMinus + " 1 + 1/2! " + kMinus + " 1/3! + ... \xE2\x86\x92 1/e \xE2\x89\x88 36.8%. For " + n2s(n) + " people: " + pct(p),
                               "Matching");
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
    ProbabilityQuestion q = kind < kExactKinds ? exactQuestion(rng, kind) : estimateQuestion(rng, kind - kExactKinds);
    q.kind = kind;
    return q;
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
