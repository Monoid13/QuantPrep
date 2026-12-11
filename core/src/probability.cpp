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

double binomialPmf(int n, int k, double p)
{
    return choose(n, k) * std::pow(p, k) * std::pow(1.0 - p, n - k);
}

// Distribution of the sum of n d-sided dice.
std::vector<double> diceSum(int n, int sides)
{
    std::vector<double> dist = {1.0};
    for (int i = 0; i < n; ++i) {
        std::vector<double> next(dist.size() + static_cast<std::size_t>(sides), 0.0);
        for (std::size_t s = 0; s < dist.size(); ++s)
            for (int f = 1; f <= sides; ++f)
                next[s + static_cast<std::size_t>(f)] += dist[s] / sides;
        dist = next;
    }
    return dist;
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

int probabilityKindCount()
{
    return 15;
}

ProbabilityQuestion generateProbabilityQuestion(Random& rng, int kind)
{
    switch (kind % probabilityKindCount()) {
    case 0: {
        const int sides = rng.pick(std::vector<int>{6, 8, 10, 12, 20});
        const int n = rng.uniformInt(3, 3 * sides / 2);
        const double p = 1.0 - std::pow((sides - 1.0) / sides, n);
        return percentQuestion("You roll a fair " + std::to_string(sides) + "-sided die " + std::to_string(n)
                                   + " times. Chance of at least one " + std::to_string(sides) + "?",
                               p, "1 \xE2\x88\x92 (" + std::to_string(sides - 1) + "/" + std::to_string(sides) + ")^" + std::to_string(n) + " = " + pct(p),
                               "Dice");
    }
    case 1: {
        const int sides = rng.uniformInt(4, 10);
        double h = 0.0;
        for (int i = 1; i <= sides; ++i)
            h += 1.0 / i;
        return valueQuestion("Expected number of rolls of a fair " + std::to_string(sides)
                                 + "-sided die until every face has appeared?",
                             sides * h, "Coupon collector: n(1 + 1/2 + ... + 1/n) = " + fmt(sides * h), "Expectation");
    }
    case 2: {
        const int n = rng.uniformInt(10, 50);
        double none = 1.0;
        for (int i = 0; i < n; ++i)
            none *= (365.0 - i) / 365.0;
        return percentQuestion("In a room of " + std::to_string(n) + " people, chance at least two share a birthday "
                               "(365 equally likely days)?",
                               1.0 - none, "1 \xE2\x88\x92 365\xC3\x97" "364\xC3\x97...\xC3\x97(" + std::to_string(366 - n) + ")/365^"
                                   + std::to_string(n) + " = " + pct(1.0 - none) + ". Rough rule: 1 \xE2\x88\x92 e^(\xE2\x88\x92n\xC2\xB2/730).",
                               "Combinatorics", 2.0, 5.0);
    }
    case 3: {
        const int sides = rng.pick(std::vector<int>{6, 8, 10, 12, 20});
        const int n = rng.uniformInt(2, 4);
        const bool wantMax = rng.chance(0.5);
        double e = 0.0;
        for (int k = 1; k <= sides; ++k) {
            // E = sum over k of P(max >= k) or P(min >= k)
            e += wantMax ? 1.0 - std::pow((k - 1.0) / sides, n) : std::pow((sides - k + 1.0) / sides, n);
        }
        return valueQuestion("Roll " + std::to_string(n) + " fair " + std::to_string(sides) + "-sided dice. Expected value of the "
                                 + (wantMax ? "highest" : "lowest") + " die?",
                             e, "E = \xCE\xA3 P(" + std::string(wantMax ? "max" : "min") + " \xE2\x89\xA5 k) = " + fmt(e, 3),
                             "Expectation");
    }
    case 4: {
        const int n = rng.uniformInt(8, 16);
        const int k = std::clamp(n / 2 + rng.uniformInt(-3, 2), 0, n);
        const double p = binomialPmf(n, k, 0.5);
        return percentQuestion("Flip a fair coin " + std::to_string(n) + " times. Chance of exactly " + std::to_string(k) + " heads?",
                               p, "C(" + std::to_string(n) + "," + std::to_string(k) + ") / 2^" + std::to_string(n) + " = " + pct(p),
                               "Combinatorics");
    }
    case 5: {
        const double prev = rng.pick(std::vector<double>{0.002, 0.005, 0.01, 0.02, 0.05});
        const double sens = rng.uniformInt(90, 99) / 100.0;
        const double fp = rng.uniformInt(1, 10) / 100.0;
        const double post = prev * sens / (prev * sens + (1 - prev) * fp);
        return percentQuestion("A condition affects " + fmt(prev * 100, 1) + "% of people. A test catches " + fmt(sens * 100, 0)
                                   + "% of cases but also flags " + fmt(fp * 100, 0)
                                   + "% of healthy people. You test positive: chance you have it?",
                               post, "Bayes: " + fmt(prev * sens, 5) + " / (" + fmt(prev * sens, 5) + " + " + fmt((1 - prev) * fp, 5)
                                         + ") = " + pct(post),
                               "Bayes", 1.5, 4.0);
    }
    case 6: {
        const int sides = rng.pick(std::vector<int>{6, 8, 10, 12, 20});
        const int rerolls = rng.uniformInt(1, 3);
        const double v = rerollValue(sides, rerolls);
        return valueQuestion("You are paid the face of a fair " + std::to_string(sides) + "-sided die. You may reroll up to "
                                 + std::to_string(rerolls) + (rerolls == 1 ? " time" : " times")
                                 + ", keeping the last roll. Fair value of the game?",
                             v, "Work back: reroll whenever the face is below the value of continuing. Value = " + fmt(v, 3),
                             "Games", 0.01, 0.04);
    }
    case 7: {
        const int h = rng.uniformInt(2, 7);
        const double p = 1.0 - choose(48, h) / choose(52, h);
        return percentQuestion("Deal " + std::to_string(h) + " cards from a shuffled 52-card deck. Chance of at least one ace?",
                               p, "1 \xE2\x88\x92 C(48," + std::to_string(h) + ")/C(52," + std::to_string(h) + ") = " + pct(p), "Cards");
    }
    case 8: {
        static const std::vector<std::string> patterns = {"HH", "HT", "HHH", "HTH", "HHT", "THH", "HTT", "HHHH", "HTHT", "HHTT"};
        const std::string pat = rng.pick(patterns);
        const double e = expectedTossesForPattern(pat);
        return valueQuestion("Expected number of fair coin tosses until " + pat + " first appears?", e,
                             "Add 2^k for every k where the first k letters equal the last k: " + fmt(e, 0), "Expectation", 0.001, 0.08);
    }
    case 9: {
        const double p = rng.uniformInt(45, 55) / 100.0;
        const int target = rng.uniformInt(6, 20);
        const int start = rng.uniformInt(1, target - 1);
        double prob = 0.0;
        if (std::abs(p - 0.5) < 1e-9) {
            prob = static_cast<double>(start) / target;
        } else {
            const double r = (1 - p) / p;
            prob = (1 - std::pow(r, start)) / (1 - std::pow(r, target));
        }
        return percentQuestion("You have $" + std::to_string(start) + " and bet $1 at a time, winning each bet with probability "
                                   + fmt(p * 100, 0) + "%. Chance you reach $" + std::to_string(target) + " before going broke?",
                               prob,
                               std::abs(p - 0.5) < 1e-9 ? "Fair game: start / target = " + pct(prob)
                                                        : "Gambler's ruin: (1 \xE2\x88\x92 r^i)/(1 \xE2\x88\x92 r^N), r = q/p: " + pct(prob),
                               "Games", 2.0, 5.0);
    }
    case 10: {
        const int n = rng.uniformInt(2, 4);
        const auto dist = diceSum(n, 6);
        const int lo = n, hi = 6 * n;
        const int k = rng.uniformInt(lo + (hi - lo) / 2, hi - 1);
        double p = 0.0;
        for (int s = k; s <= hi; ++s)
            p += dist[static_cast<std::size_t>(s)];
        return percentQuestion("Roll " + std::to_string(n) + " fair dice. Chance the total is at least " + std::to_string(k) + "?", p,
                               "Count the outcomes (or use symmetry about " + fmt(3.5 * n, 1) + "): " + pct(p), "Dice");
    }
    case 11: {
        const double p = rng.uniformInt(52, 70) / 100.0;
        const double b = rng.pick(std::vector<double>{1.0, 1.5, 2.0, 3.0});
        const double f = std::max(0.0, p - (1 - p) / b);
        return percentQuestion("A bet wins with probability " + fmt(p * 100, 0) + "% and pays " + fmt(b, 1)
                                   + " to 1. What fraction of your bankroll does the Kelly criterion stake?",
                               f, "f = p \xE2\x88\x92 q/b = " + fmt(p, 2) + " \xE2\x88\x92 " + fmt(1 - p, 2) + "/" + fmt(b, 1) + " = " + pct(f),
                               "Games", 1.0, 3.0);
    }
    case 12: {
        const int sides = rng.pick(std::vector<int>{6, 10, 20, 100});
        const int n = rng.uniformInt(sides / 2, sides * 2);
        const double e = sides * (1.0 - std::pow((sides - 1.0) / sides, n));
        return valueQuestion("Roll a fair " + std::to_string(sides) + "-sided die " + std::to_string(n)
                                 + " times. Expected number of different faces seen?",
                             e, "Linearity: n(1 \xE2\x88\x92 ((n\xE2\x88\x92" "1)/n)^rolls) = " + fmt(e, 2), "Expectation");
    }
    case 13: {
        const int n = rng.pick(std::vector<int>{100, 100, 400});
        const int sd = n == 100 ? 5 : 10;
        const int k = n / 2 + rng.uniformInt(sd / 2, 2 * sd);
        double p = 0.0;
        for (int i = k; i <= n; ++i)
            p += std::exp(std::log(choose(n, i)) - n * std::log(2.0));
        // The estimate the explanation walks through, with the continuity correction.
        const double z = (k - 0.5 - n / 2.0) / sd;
        const double normal = normalUpperTail(z);
        return percentQuestion("Flip a fair coin " + std::to_string(n) + " times. Estimate the chance of at least "
                                   + std::to_string(k) + " heads.",
                               p, "Normal approximation: mean " + std::to_string(n / 2) + ", sd " + std::to_string(sd)
                                      + ", z = (" + std::to_string(k) + " \xE2\x88\x92 0.5 \xE2\x88\x92 " + std::to_string(n / 2) + ")/"
                                      + std::to_string(sd) + " = " + fmt(z, 2) + ", so about " + pct(normal)
                                      + ". The exact answer, scored here, is " + pct(p) + ".",
                               "Estimation", 1.5, 4.0);
    }
    default: {
        // Two players alternate rolling one die; first to roll a target face wins.
        const int sides = rng.pick(std::vector<int>{4, 6, 8, 10, 12});
        const double s = 1.0 / sides;
        const double p = s / (1 - (1 - s) * (1 - s));
        return percentQuestion("You and a friend take turns rolling a fair " + std::to_string(sides)
                                   + "-sided die; the first to roll a " + std::to_string(sides) + " wins. You go first. Chance you win?",
                               p, "p = s / (1 \xE2\x88\x92 (1 \xE2\x88\x92 s)\xC2\xB2) with s = 1/" + std::to_string(sides) + ": " + pct(p),
                               "Games");
    }
    }
}

std::vector<ProbabilityQuestion> generateProbabilitySet(Random& rng, int count)
{
    std::vector<int> kinds;
    while (static_cast<int>(kinds.size()) < count) {
        std::vector<int> round;
        for (int k = 0; k < probabilityKindCount(); ++k)
            round.push_back(k);
        rng.shuffle(round.begin(), round.end());
        for (int k : round)
            if (static_cast<int>(kinds.size()) < count)
                kinds.push_back(k);
    }
    std::vector<ProbabilityQuestion> set;
    for (int k : kinds)
        set.push_back(generateProbabilityQuestion(rng, k));
    return set;
}

} // namespace qp
