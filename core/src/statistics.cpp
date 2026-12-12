#include "quantcore/statistics.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <set>
#include <utility>

namespace qp {

namespace {

const std::string kMinus = "\xE2\x88\x92"; // −
const std::string kTimes = "\xC3\x97";     // ×
const std::string kRoot = "\xE2\x88\x9A";  // √
const std::string kSigma = "\xCF\x83";     // σ
const std::string kRho = "\xCF\x81";       // ρ
const std::string kBeta = "\xCE\xB2";      // β
const std::string kAbout = "\xE2\x89\x88"; // ≈
const std::string kSquared = "\xC2\xB2";   // ²

std::string n(double v)
{
    return formatStatsNumber(v);
}

std::string list(const std::vector<double>& values)
{
    std::string text;
    for (std::size_t i = 0; i < values.size(); ++i)
        text += (i > 0 ? ", " : "") + n(values[i]);
    return text;
}

// "−3X + 7", "2Y − 4"
std::string affine(int a, const std::string& var, int b)
{
    return (a < 0 ? kMinus : std::string()) + n(std::abs(a)) + var + (b < 0 ? " " + kMinus + " " : " + ") + n(std::abs(b));
}

// How the numbers of a question are rounded, spaced and labelled.
struct NumberStyle {
    double grid = 0.01;         // choices are rounded to a multiple of this
    double gap = 0.0;           // and at least this far apart
    double step = 1.0;          // padding when the named mistakes run out
    bool allowNegative = false;
    std::string suffix;
};

void placeChoices(Random& rng, StatsQuestion& q, const std::string& answer, std::vector<std::string> wrong)
{
    q.answer = answer;
    q.choices = std::move(wrong);
    q.correct = rng.uniformInt(0, 4);
    q.choices.insert(q.choices.begin() + q.correct, answer);
}

// Five numeric choices: the answer and four of the named mistakes, padded with nearby values.
StatsQuestion numeric(Random& rng, StatsCategory category, std::string text, std::string explanation,
                      double answer, std::vector<double> mistakes, const NumberStyle& style = {})
{
    const auto snap = [&](double v) { return std::round(v / style.grid) * style.grid; };
    const auto label = [&](double v) { return formatStatsNumber(v) + style.suffix; };
    const double a = snap(answer);
    std::vector<double> taken = {a};
    std::vector<std::string> labels;
    const auto tryAdd = [&](double v) {
        if (labels.size() >= 4 || !std::isfinite(v))
            return;
        v = snap(v);
        if (!style.allowNegative && v < 0)
            return;
        for (double t : taken)
            if (std::abs(t - v) < std::max(style.gap, style.grid * 0.5))
                return;
        const std::string s = label(v);
        if (s == label(a) || std::find(labels.begin(), labels.end(), s) != labels.end())
            return;
        taken.push_back(v);
        labels.push_back(s);
    };
    rng.shuffle(mistakes.begin(), mistakes.end());
    for (double m : mistakes)
        tryAdd(m);
    for (int k = 1; labels.size() < 4 && k < 1000; ++k) {
        const double sign = rng.chance(0.5) ? 1.0 : -1.0;
        tryAdd(a + sign * k * style.step);
        tryAdd(a - sign * k * style.step);
    }
    StatsQuestion q;
    q.text = std::move(text);
    q.explanation = std::move(explanation);
    q.category = category;
    q.tier = statsCategoryTier(category);
    q.value = a;
    q.suffix = style.suffix;
    placeChoices(rng, q, label(a), labels);
    return q;
}

// Five text choices: the answer and four of the wrong ones.
StatsQuestion textChoices(Random& rng, StatsCategory category, std::string text, std::string explanation,
                          const std::string& answer, std::vector<std::string> wrong)
{
    rng.shuffle(wrong.begin(), wrong.end());
    std::vector<std::string> picked;
    for (const std::string& w : wrong)
        if (w != answer && std::find(picked.begin(), picked.end(), w) == picked.end() && picked.size() < 4)
            picked.push_back(w);
    StatsQuestion q;
    q.text = std::move(text);
    q.explanation = std::move(explanation);
    q.category = category;
    q.tier = statsCategoryTier(category);
    q.value = std::numeric_limits<double>::quiet_NaN();
    placeChoices(rng, q, answer, picked);
    return q;
}

NumberStyle percentStyle(double grid = 0.01, double step = 1.0)
{
    NumberStyle style;
    style.grid = grid;
    style.step = step;
    style.suffix = "%";
    return style;
}

// Five whole numbers around a mean: four deviations drawn, the fifth making them add to zero, so the mean is
// a whole number too. `modulus` divides the sum of squared deviations (for a whole-number variance).
std::vector<int> deviations(Random& rng, int spread, int limit, int modulus)
{
    std::vector<int> d(5, 0);
    for (;;) {
        int sum = 0;
        for (int i = 0; i < 4; ++i) {
            d[static_cast<std::size_t>(i)] = rng.uniformInt(-spread, spread);
            sum += d[static_cast<std::size_t>(i)];
        }
        d[4] = -sum;
        int squares = 0;
        for (int v : d)
            squares += v * v;
        if (std::abs(d[4]) <= limit && squares > 0 && squares % modulus == 0)
            return d;
    }
}

int sumSquares(const std::vector<int>& d)
{
    int s = 0;
    for (int v : d)
        s += v * v;
    return s;
}

std::vector<double> shifted(Random& rng, int mean, const std::vector<int>& d, int scale = 1)
{
    std::vector<double> xs;
    for (int v : d)
        xs.push_back(mean + scale * v);
    rng.shuffle(xs.begin(), xs.end());
    return xs;
}

// ---- Mean & median ----

StatsQuestion centre(Random& rng, int variant)
{
    const auto cat = StatsCategory::Centre;
    switch (variant) {
    case 0: {
        const int m = rng.uniformInt(20, 60);
        const std::vector<int> d = deviations(rng, 9, 15, 1);
        const std::vector<double> xs = shifted(rng, m, d);
        std::vector<double> sorted = xs;
        std::sort(sorted.begin(), sorted.end());
        StatsQuestion q = numeric(rng, cat, "What is the mean of " + list(xs) + "?",
                                  "Add them up: " + n(5 * m) + ". Divide by how many there are: " + n(5 * m) + " / 5 = " + n(m) + ".",
                                  m, {sorted[2], m + 1.0, m - 1.0, 5 * m / 4.0});
        q.data = xs;
        return q;
    }
    case 1: {
        std::vector<double> xs;
        for (int i = 0; i < 6; ++i)
            xs.push_back(rng.uniformInt(1, 60));
        std::vector<double> s = xs;
        std::sort(s.begin(), s.end());
        double total = 0;
        for (double v : xs)
            total += v;
        const double median = (s[2] + s[3]) / 2;
        NumberStyle style;
        style.step = 0.5;
        StatsQuestion q = numeric(rng, cat, "What is the median of " + list(xs) + "?",
                                  "Sort them: " + list(s) + ". With six values the median is halfway between the middle two: ("
                                      + n(s[2]) + " + " + n(s[3]) + ") / 2 = " + n(median) + ".",
                                  median, {s[2], s[3], total / 6, (xs[2] + xs[3]) / 2, (s[0] + s[5]) / 2}, style);
        q.data = xs;
        return q;
    }
    case 2: {
        const int m = rng.uniformInt(12, 40);
        int k = m;
        int x = 0;
        while (k == m || x < 1) {
            k = rng.uniformInt(m - 5, m + 5);
            x = 8 * m - 7 * k;
        }
        StatsQuestion q = numeric(rng, cat,
                                  "Eight numbers have a mean of " + n(m) + ". One of them, " + n(x)
                                      + ", is removed. What is the mean of the other seven?",
                                  "The eight add up to 8 " + kTimes + " " + n(m) + " = " + n(8 * m) + ". Without " + n(x)
                                      + " they add up to " + n(8 * m - x) + ", and " + n(8 * m - x) + " / 7 = " + n(k) + ".",
                                  k, {m - x / 8.0, (8.0 * m + x) / 7, static_cast<double>(m), (8.0 * m - x) / 8});
        q.params = {static_cast<double>(m), static_cast<double>(x)};
        return q;
    }
    default: {
        const int mu = rng.uniformInt(10, 50);
        const int sd = rng.uniformInt(2, 9);
        const int k = rng.uniformInt(2, 5);
        const int c = rng.uniformInt(3, 20);
        const auto pair = [](double mean, double spread) { return "Mean " + n(mean) + ", SD " + n(spread); };
        StatsQuestion q = textChoices(rng, cat,
                                      "A data set has mean " + n(mu) + " and standard deviation " + n(sd) + ". Every value is multiplied by "
                                          + n(k) + ", then " + n(c) + " is added. What are the new mean and SD?",
                                      "Multiplying by " + n(k) + " scales both: the mean becomes " + n(k * mu) + " and the SD " + n(k * sd)
                                          + ". Adding " + n(c) + " moves the mean to " + n(k * mu + c)
                                          + " but doesn't change the spread, so the SD stays " + n(k * sd) + ".",
                                      pair(k * mu + c, k * sd),
                                      {pair(k * mu + c, k * sd + c), pair(k * mu, k * sd), pair(k * (mu + c), k * sd),
                                       pair(k * mu + c, k * k * sd), pair(k * mu + c, sd), pair(mu + c, sd)});
        q.params = {static_cast<double>(mu), static_cast<double>(sd), static_cast<double>(k), static_cast<double>(c)};
        return q;
    }
    }
}

// ---- Variance & SD ----

StatsQuestion spread(Random& rng, int variant)
{
    const auto cat = StatsCategory::Spread;
    switch (variant) {
    case 0:
    case 3: {
        const bool sample = variant == 3;
        const int m = rng.uniformInt(10, 50);
        const std::vector<int> d = deviations(rng, 6, 8, sample ? 4 : 5);
        const std::vector<double> xs = shifted(rng, m, d);
        const int ss = sumSquares(d);
        double meanAbs = 0;
        for (int v : d)
            meanAbs += std::abs(v) / 5.0;
        const double var = sample ? ss / 4.0 : ss / 5.0;
        const std::string working = "The mean is " + n(m) + ". The squared deviations from it add up to " + n(ss) + ", so the "
                                    + (sample ? "sample variance is " + n(ss) + " / (5 " + kMinus + " 1) = " + n(var) + "."
                                              : "variance is " + n(ss) + " / 5 = " + n(var) + ".");
        StatsQuestion q = sample
            ? numeric(rng, cat, "Find the sample variance (divide by n " + kMinus + " 1) of " + list(xs) + ".", working, var,
                      {ss / 5.0, std::sqrt(var), static_cast<double>(ss), ss / 6.0, meanAbs})
            : numeric(rng, cat, "Find the population variance (divide by n) of " + list(xs) + ".", working, var,
                      {ss / 4.0, std::sqrt(var), meanAbs, static_cast<double>(ss)});
        q.data = xs;
        return q;
    }
    case 1: {
        static const int templates[3][8] = {
            {-3, -1, -1, -1, 0, 0, 2, 4},
            {-4, -2, 0, 0, 0, 2, 2, 2},
            {-3, -3, -1, 1, 1, 1, 1, 3},
        };
        const int t = rng.uniformInt(0, 2);
        const int k = rng.uniformInt(1, 4);
        const int c = rng.uniformInt(10, 50);
        std::vector<int> d(templates[t], templates[t] + 8);
        const std::vector<double> xs = shifted(rng, c, d, k);
        const int range = k * (*std::max_element(d.begin(), d.end()) - *std::min_element(d.begin(), d.end()));
        const double sd = 2.0 * k;
        StatsQuestion q = numeric(rng, cat, "Find the standard deviation (population, divide by n) of " + list(xs) + ".",
                                  "The mean is " + n(c) + ". The squared deviations add up to " + n(32 * k * k) + ", so the variance is "
                                      + n(32 * k * k) + " / 8 = " + n(4 * k * k) + " and the SD is " + kRoot + n(4 * k * k) + " = " + n(sd) + ".",
                                  sd, {4.0 * k * k, static_cast<double>(k), sd * std::sqrt(8.0 / 7.0), range / 4.0});
        q.data = xs;
        return q;
    }
    default: {
        const int sd = rng.uniformInt(2, 9);
        const int a = rng.uniformInt(2, 5);
        const bool negative = rng.chance(0.35);
        const int b = rng.uniformInt(1, 20);
        const int sa = negative ? -a : a;
        StatsQuestion q = numeric(rng, cat,
                                  "X has standard deviation " + n(sd) + ". What is the standard deviation of Y = " + affine(sa, "X", b) + "?",
                                  "Adding a constant doesn't change the spread, and multiplying by a number scales the SD by its size: "
                                      + n(a) + " " + kTimes + " " + n(sd) + " = " + n(a * sd) + ".",
                                  a * sd, {static_cast<double>(sa * sd + b), static_cast<double>(a * a * sd), static_cast<double>(sd),
                                           static_cast<double>(a * a * sd * sd), static_cast<double>(a * sd + b)});
        q.params = {static_cast<double>(sd), static_cast<double>(sa), static_cast<double>(b)};
        return q;
    }
    }
}

// ---- Combining variables ----

StatsQuestion combining(Random& rng, int variant)
{
    const auto cat = StatsCategory::Combining;
    static const double rhos[3] = {-0.5, 0.25, 0.5};
    static const int counts[7] = {4, 9, 16, 25, 36, 64, 100};
    switch (variant) {
    case 0: {
        static const int triples[4][3] = {{3, 4, 5}, {5, 12, 13}, {8, 15, 17}, {7, 24, 25}};
        const int t = rng.uniformInt(0, 3);
        const int k = t == 0 ? rng.uniformInt(1, 4) : 1;
        const bool swap = rng.chance(0.5);
        const int a = k * triples[t][swap ? 1 : 0];
        const int b = k * triples[t][swap ? 0 : 1];
        const int c = k * triples[t][2];
        StatsQuestion q = numeric(rng, cat,
                                  "X and Y are independent, with standard deviations " + n(a) + " and " + n(b) + ". What is the SD of X + Y?",
                                  "For independent variables the variances add: " + n(a) + kSquared + " + " + n(b) + kSquared + " = "
                                      + n(a * a) + " + " + n(b * b) + " = " + n(c * c) + ", so the SD is " + kRoot + n(c * c) + " = " + n(c) + ".",
                                  c, {static_cast<double>(a + b), static_cast<double>(std::abs(a - b)), static_cast<double>(a * a + b * b),
                                      (a + b) / 2.0});
        q.params = {static_cast<double>(a), static_cast<double>(b)};
        return q;
    }
    case 1:
    case 4: {
        const bool difference = variant == 4;
        const double rho = difference ? (rng.chance(0.5) ? 0.25 : 0.5) : rhos[rng.uniformInt(0, 2)];
        const int sx = rng.uniformInt(2, 10);
        const int sy = rng.uniformInt(2, 10);
        const double sign = difference ? -1.0 : 1.0;
        const double cross = 2 * rho * sx * sy;
        const double var = sx * sx + sy * sy + sign * cross;
        NumberStyle style;
        style.grid = 0.1;
        style.step = 0.5;
        const std::string op = difference ? " " + kMinus + " " : " + ";
        StatsQuestion q = numeric(rng, cat,
                                  "X and Y have standard deviations " + n(sx) + " and " + n(sy) + " and correlation " + n(rho)
                                      + ". What is the SD of X" + op + "Y, to one decimal place?",
                                  "Var(X" + op + "Y) = " + kSigma + "x" + kSquared + " + " + kSigma + "y" + kSquared + op + "2" + kRho + kSigma + "x"
                                      + kSigma + "y = " + n(sx * sx) + " + " + n(sy * sy) + (sign * cross < 0 ? " " + kMinus + " " : " + ")
                                      + n(std::abs(cross)) + " = " + n(var) + ", so the SD is " + kRoot + n(var) + " " + kAbout + " "
                                      + n(std::round(std::sqrt(var) * 10) / 10) + ".",
                                  std::sqrt(var),
                                  {std::sqrt(sx * sx + sy * sy - sign * cross), static_cast<double>(sx + sy),
                                   std::sqrt(static_cast<double>(sx * sx + sy * sy)), static_cast<double>(std::abs(sx - sy)), var},
                                  style);
        q.params = {static_cast<double>(sx), static_cast<double>(sy), sign * rho};
        return q;
    }
    case 2: {
        const int count = counts[rng.uniformInt(0, 6)];
        const int sigma = rng.uniformInt(2, 30);
        const double root = std::sqrt(static_cast<double>(count));
        StatsQuestion q = numeric(rng, cat,
                                  "Each of " + n(count) + " independent measurements has standard deviation " + n(sigma)
                                      + ". What is the standard deviation of their average?",
                                  "Averaging n independent values divides the SD by " + kRoot + "n: " + n(sigma) + " / " + kRoot + n(count)
                                      + " = " + n(sigma) + " / " + n(root) + " = " + n(sigma / root) + ".",
                                  sigma / root, {static_cast<double>(sigma) / count, sigma * root, static_cast<double>(sigma),
                                                 static_cast<double>(sigma * sigma) / count});
        q.params = {static_cast<double>(sigma), static_cast<double>(count)};
        return q;
    }
    case 3: {
        const int count = counts[rng.uniformInt(0, 6)];
        const int sigma = rng.uniformInt(2, 15);
        const double root = std::sqrt(static_cast<double>(count));
        StatsQuestion q = numeric(rng, cat,
                                  "A trader's daily P&L has standard deviation " + n(sigma) + ", independent from day to day. What is the SD of the total over "
                                      + n(count) + " days?",
                                  "Variances add, so the SD of a sum of n grows like " + kRoot + "n: " + n(sigma) + " " + kTimes + " " + kRoot + n(count)
                                      + " = " + n(sigma) + " " + kTimes + " " + n(root) + " = " + n(sigma * root) + ".",
                                  sigma * root, {static_cast<double>(sigma * count), static_cast<double>(sigma), sigma / root,
                                                 static_cast<double>(sigma * sigma * count)});
        q.params = {static_cast<double>(sigma), static_cast<double>(count)};
        return q;
    }
    default: {
        const int w10 = rng.uniformInt(2, 8);
        const int s1 = rng.uniformInt(10, 40);
        const int s2 = rng.uniformInt(10, 40);
        const double w = w10 / 10.0;
        const double a = w * s1, b = (1 - w) * s2;
        const double vol = std::sqrt(a * a + b * b);
        NumberStyle style = percentStyle(0.1, 1.0);
        StatsQuestion q = numeric(rng, cat,
                                  "A portfolio has " + n(10 * w10) + "% in asset A (volatility " + n(s1) + "%) and the rest in asset B (volatility "
                                      + n(s2) + "%). The two are uncorrelated. What is the portfolio's volatility, to one decimal place?",
                                  "With no correlation the weighted variances add: (" + n(w) + " " + kTimes + " " + n(s1) + ")" + kSquared + " + ("
                                      + n(1 - w) + " " + kTimes + " " + n(s2) + ")" + kSquared + " = " + n(a * a) + " + " + n(b * b) + " = "
                                      + n(a * a + b * b) + ", and " + kRoot + n(a * a + b * b) + " " + kAbout + " " + n(std::round(vol * 10) / 10)
                                      + "%. Diversifying makes it less than the weighted average.",
                                  vol, {a + b, std::sqrt(w * s1 * s1 + (1 - w) * s2 * s2), (s1 + s2) / 2.0,
                                        std::sqrt(static_cast<double>(s1 * s1 + s2 * s2))},
                                  style);
        q.params = {w, static_cast<double>(s1), static_cast<double>(s2)};
        return q;
    }
    }
}

// ---- Correlation & regression ----

StatsQuestion regression(Random& rng, int variant)
{
    const auto cat = StatsCategory::Regression;
    switch (variant) {
    case 0: {
        static const int sxs[4] = {1, 2, 5, 10};
        const double rho = rng.uniformInt(2, 9) / 10.0;
        const int sx = sxs[rng.uniformInt(0, 3)];
        const int sy = rng.uniformInt(2, 20);
        const double beta = rho * sy / sx;
        StatsQuestion q = numeric(rng, cat,
                                  "You regress y on x. Their correlation is " + n(rho) + ", the SD of x is " + n(sx) + " and the SD of y is "
                                      + n(sy) + ". What is the slope?",
                                  "The slope is " + kBeta + " = " + kRho + " " + kTimes + " " + kSigma + "y / " + kSigma + "x = " + n(rho) + " "
                                      + kTimes + " " + n(sy) + " / " + n(sx) + " = " + n(beta) + ".",
                                  beta, {rho * sx / sy, rho, static_cast<double>(sy) / sx, rho * sy});
        q.params = {rho, static_cast<double>(sx), static_cast<double>(sy)};
        return q;
    }
    case 1: {
        const int r10 = rng.uniformInt(1, 9);
        const bool negative = rng.chance(0.4);
        const double r = (negative ? -r10 : r10) / 10.0;
        const double rsq = 100 * r * r;
        StatsQuestion q = numeric(rng, cat,
                                  "Two variables have correlation " + n(r) + ". What share of the variance of y does a regression on x explain (R"
                                      + kSquared + ")?",
                                  "For a regression on one variable R" + kSquared + " = " + kRho + kSquared + " = (" + n(r) + ")" + kSquared
                                      + " = " + n(r * r) + ", or " + n(rsq) + "%.",
                                  rsq, {10.0 * r10, 100 - rsq, 100 - 10.0 * r10, 5.0 * r10}, percentStyle(0.01, 5.0));
        q.params = {r};
        return q;
    }
    case 2: {
        const int xbar = rng.uniformInt(10, 50);
        const int ybar = rng.uniformInt(20, 80);
        const int b2 = rng.uniformInt(1, 6);
        int dx = 0;
        while (dx == 0)
            dx = rng.uniformInt(-10, 10);
        const double beta = b2 / 2.0;
        const int x = xbar + dx;
        NumberStyle style;
        style.allowNegative = true;
        StatsQuestion q = numeric(rng, cat,
                                  "A regression of y on x has slope " + n(beta) + " and passes through the means: x averages " + n(xbar)
                                      + " and y averages " + n(ybar) + ". What does it predict for y when x = " + n(x) + "?",
                                  "The line goes through the means, so y = " + n(ybar) + " + " + n(beta) + " "
                                      + kTimes + " (" + n(x) + " " + kMinus + " " + n(xbar) + ") = " + n(ybar) + (dx < 0 ? " " + kMinus + " " : " + ")
                                      + n(std::abs(beta * dx)) + " = " + n(ybar + beta * dx) + ".",
                                  ybar + beta * dx, {ybar + beta * x, ybar - beta * dx, beta * x, ybar + dx / beta, static_cast<double>(ybar)},
                                  style);
        q.params = {static_cast<double>(xbar), static_cast<double>(ybar), beta, static_cast<double>(x)};
        return q;
    }
    case 3: {
        const int r10 = rng.uniformInt(1, 9);
        const bool rNegative = rng.chance(0.3);
        const int a0 = rng.uniformInt(2, 5);
        const bool aNegative = rng.chance(0.4);
        const int c0 = rng.uniformInt(2, 5);
        const bool cNegative = rng.chance(0.4);
        const int b = rng.uniformInt(1, 9);
        const int d = rng.uniformInt(1, 9);
        const double r = (rNegative ? -r10 : r10) / 10.0;
        const int a = aNegative ? -a0 : a0;
        const int c = cNegative ? -c0 : c0;
        const double answer = (a * c > 0 ? 1.0 : -1.0) * r;
        NumberStyle style;
        style.allowNegative = true;
        style.step = 0.1;
        StatsQuestion q = numeric(rng, cat,
                                  "corr(X, Y) = " + n(r) + ". What is corr(" + affine(a, "X", b) + ", " + affine(c, "Y", d) + ")?",
                                  "Adding constants doesn't change a correlation, and scaling only matters through its sign. "
                                      + std::string(a * c > 0 ? "Both factors have the same sign, so it stays " + n(answer) + "."
                                                              : "The factors have opposite signs, so it flips to " + n(answer) + "."),
                                  answer, {-answer, r * a * c, r * a, r * c, r * a * c / 10.0}, style);
        q.params = {r, static_cast<double>(a), static_cast<double>(c)};
        return q;
    }
    case 4: {
        static const int vars[4] = {1, 2, 4, 5};
        const int k = rng.uniformInt(1, 9);
        const int j = vars[rng.uniformInt(0, 3)];
        const double beta = static_cast<double>(k) / j;
        const std::string cov = "0.000" + std::to_string(k), var = "0.000" + std::to_string(j);
        NumberStyle style;
        style.step = 0.25;
        StatsQuestion q = numeric(rng, cat,
                                  "Daily returns: Cov(stock, market) = " + cov + " and Var(market) = " + var + ". What is the stock's beta?",
                                  "Beta is the regression slope of the stock on the market: Cov / Var = " + cov + " / " + var + " = " + n(beta) + ".",
                                  beta, {static_cast<double>(j) / k, std::sqrt(beta), beta / 2, 2 * beta, 1.0}, style);
        q.params = {k / 10000.0, j / 10000.0};
        return q;
    }
    default: {
        const int r10 = rng.uniformInt(1, 9);
        const bool negative = rng.chance(0.3);
        const int sx = rng.uniformInt(2, 10);
        const int sy = rng.uniformInt(2, 10);
        const double r = (negative ? -r10 : r10) / 10.0;
        const double cov = r * sx * sy;
        NumberStyle style;
        style.allowNegative = true;
        StatsQuestion q = numeric(rng, cat,
                                  "X and Y have standard deviations " + n(sx) + " and " + n(sy) + " and correlation " + n(r)
                                      + ". What is their covariance?",
                                  "Cov(X, Y) = " + kRho + kSigma + "x" + kSigma + "y = " + n(r) + " " + kTimes + " " + n(sx) + " " + kTimes + " "
                                      + n(sy) + " = " + n(cov) + ".",
                                  cov, {r, r * sx, static_cast<double>(sx * sy), r * (sx + sy), -cov}, style);
        q.params = {r, static_cast<double>(sx), static_cast<double>(sy)};
        return q;
    }
    }
}

// ---- Normal distribution ----

// The share of a normal more than k SDs above its mean, by the 68-95-99.7 rule, in percent.
double ruleTail(int k)
{
    return k == 1 ? 16 : k == 2 ? 2.5 : 0.15;
}

// The share between the mean and k SDs above it, in percent.
double ruleHalf(int k)
{
    return k == 1 ? 34 : k == 2 ? 47.5 : 49.85;
}

StatsQuestion normal(Random& rng, int variant)
{
    const auto cat = StatsCategory::Normal;
    const std::string rule = "By 68-95-99.7, about 68% of a normal lies within 1 SD of the mean, 95% within 2 and 99.7% within 3.";
    switch (variant) {
    case 0: {
        const int k = rng.uniformInt(1, 3);
        const bool upper = rng.chance(0.5);
        const int mu = rng.uniformInt(20, 100);
        const int sd = rng.uniformInt(2, 15);
        const int threshold = upper ? mu + k * sd : mu - k * sd;
        const double inside = k == 1 ? 68 : k == 2 ? 95 : 99.7;
        StatsQuestion q = numeric(rng, cat,
                                  "X is normal with mean " + n(mu) + " and SD " + n(sd) + ". Using 68-95-99.7, about what is P(X "
                                      + (upper ? ">" : "<") + " " + n(threshold) + ")?",
                                  n(threshold) + " is " + n(k) + " SD" + (k > 1 ? "s " : " ") + (upper ? "above" : "below") + " the mean. " + rule
                                      + " So (100 " + kMinus + " " + n(inside) + ") / 2 = " + n(ruleTail(k)) + "% lies beyond it on each side.",
                                  ruleTail(k), {ruleTail(k == 1 ? 2 : 1), ruleTail(k == 3 ? 2 : 3), 100 - inside, inside, 2 * ruleTail(k) + 0.0, 50.0 - ruleTail(k)},
                                  percentStyle(0.01, 5.0));
        q.params = {static_cast<double>(k)};
        return q;
    }
    case 1: {
        const int mu = rng.uniformInt(20, 100);
        const int sd = rng.uniformInt(2, 10);
        int z2 = 0;
        while (z2 == 0)
            z2 = rng.uniformInt(-6, 6);
        const double z = z2 / 2.0;
        const double x = mu + z * sd;
        NumberStyle style;
        style.allowNegative = true;
        style.step = 0.5;
        StatsQuestion q = numeric(rng, cat,
                                  "Scores have mean " + n(mu) + " and SD " + n(sd) + ". What is the z-score of " + n(x) + "?",
                                  "z = (x " + kMinus + " mean) / SD = (" + n(x) + " " + kMinus + " " + n(mu) + ") / " + n(sd)
                                      + " = " + n(z) + ".",
                                  z, {-z, x - mu, (x - mu) / (sd * sd), x / sd}, style);
        q.params = {static_cast<double>(mu), static_cast<double>(sd), x};
        return q;
    }
    case 2: {
        const int a = rng.uniformInt(1, 3);
        int b = rng.uniformInt(1, 3);
        while (b == a)
            b = rng.uniformInt(1, 3);
        const int mu = rng.uniformInt(20, 100);
        const int sd = rng.uniformInt(2, 15);
        const double p = ruleHalf(a) + ruleHalf(b);
        StatsQuestion q = numeric(rng, cat,
                                  "X is normal with mean " + n(mu) + " and SD " + n(sd) + ". Using 68-95-99.7, about what is P(" + n(mu - a * sd)
                                      + " < X < " + n(mu + b * sd) + ")?",
                                  "That is from " + n(a) + " SD below the mean to " + n(b) + " above. " + rule + " Half of each band is on each side: "
                                      + n(ruleHalf(a)) + "% + " + n(ruleHalf(b)) + "% = " + n(p) + "%.",
                                  p, {68.0, 95.0, 2 * ruleHalf(a), 2 * ruleHalf(b), 100 - p, 99.7}, percentStyle(0.01, 2.5));
        q.params = {static_cast<double>(a), static_cast<double>(b)};
        return q;
    }
    case 3: {
        static const int shifts[4] = {1, 2, -1, -2};
        static const char* const names[4] = {"84th", "97.5th", "16th", "2.5th"};
        const int which = rng.uniformInt(0, 3);
        const int mu = rng.uniformInt(40, 100);
        const int sd = rng.uniformInt(2, 15);
        const int k = shifts[which];
        StatsQuestion q = numeric(rng, cat,
                                  "Exam scores are normal with mean " + n(mu) + " and SD " + n(sd) + ". Roughly what score marks the "
                                      + names[which] + " percentile? (Use 2 for 1.96.)",
                                  std::string("The ") + names[which] + " percentile has " + n(ruleTail(std::abs(k))) + "% of scores "
                                      + (k > 0 ? "above" : "below") + " it, which by 68-95-99.7 is " + n(std::abs(k)) + " SD"
                                      + (std::abs(k) > 1 ? "s " : " ") + (k > 0 ? "above" : "below") + " the mean: " + n(mu) + (k > 0 ? " + " : " " + kMinus + " ")
                                      + n(std::abs(k * sd)) + " = " + n(mu + k * sd) + ".",
                                  mu + k * sd, {static_cast<double>(mu - k * sd), static_cast<double>(mu + 3 * sd), static_cast<double>(mu - 3 * sd),
                                                static_cast<double>(mu + (k > 0 ? 1 : -1) * (3 - std::abs(k)) * sd), static_cast<double>(mu)});
        q.params = {static_cast<double>(mu), static_cast<double>(sd), static_cast<double>(k)};
        return q;
    }
    default: {
        static const int triples[4][3] = {{3, 4, 5}, {5, 12, 13}, {8, 15, 17}, {7, 24, 25}};
        const int t = rng.uniformInt(0, 3);
        const int scale = t == 0 ? rng.uniformInt(1, 3) : 1;
        const int z = rng.uniformInt(1, 2);
        const bool above = rng.chance(0.5);
        const int mx = rng.uniformInt(-10, 10);
        const int a = scale * triples[t][0], b = scale * triples[t][1], c = scale * triples[t][2];
        const int total = above ? z * c : -z * c;
        const int my = total - mx;
        const double p = above ? 100 - ruleTail(z) : ruleTail(z);
        StatsQuestion q = numeric(rng, cat,
                                  "X is normal with mean " + n(mx) + " and SD " + n(a) + "; Y is normal with mean " + n(my) + " and SD " + n(b)
                                      + "; they are independent. About what is P(X + Y > 0)?",
                                  "X + Y is normal with mean " + n(total) + " and SD " + kRoot + "(" + n(a) + kSquared + " + " + n(b) + kSquared
                                      + ") = " + n(c) + ". So 0 is " + n(z) + " SD" + (z > 1 ? "s " : " ") + (above ? "below" : "above")
                                      + " the mean, and by 68-95-99.7 the chance of landing above it is about " + n(p) + "%.",
                                  p, {16.0, 2.5, 84.0, 97.5, 50.0, 5.0, 32.0, 68.0}, percentStyle(0.01, 5.0));
        q.params = {static_cast<double>(mx), static_cast<double>(a), static_cast<double>(my), static_cast<double>(b)};
        return q;
    }
    }
}

// ---- Distributions ----

StatsQuestion distributions(Random& rng, int variant)
{
    const auto cat = StatsCategory::Distributions;
    switch (variant) {
    case 0: {
        const int trials = 10 * rng.uniformInt(2, 20);
        const int p10 = rng.uniformInt(1, 9);
        const bool askMean = rng.chance(0.5);
        const double p = p10 / 10.0;
        const double mean = trials * p, var = trials * p * (1 - p);
        StatsQuestion q = numeric(rng, cat,
                                  "X is binomial: " + n(trials) + " trials, each a success with probability " + n(p) + ". What is the "
                                      + (askMean ? "mean" : "variance") + " of X?",
                                  askMean ? "The mean of a binomial is np = " + n(trials) + " " + kTimes + " " + n(p) + " = " + n(mean) + "."
                                          : "The variance of a binomial is np(1 " + kMinus + " p) = " + n(trials) + " " + kTimes + " " + n(p) + " "
                                                + kTimes + " " + n(1 - p) + " = " + n(var) + ".",
                                  askMean ? mean : var, {mean, var, std::sqrt(var), trials * p * p, trials * (1 - p), p * (1 - p)});
        q.params = {static_cast<double>(trials), p, askMean ? 1.0 : 0.0};
        return q;
    }
    case 1: {
        static const int lambdas[6] = {4, 9, 16, 25, 36, 49};
        const int lambda = lambdas[rng.uniformInt(0, 5)];
        const bool askSd = rng.chance(0.5);
        const double root = std::sqrt(static_cast<double>(lambda));
        StatsQuestion q = numeric(rng, cat,
                                  "The number of trades in a minute is Poisson with mean " + n(lambda) + ". What is its "
                                      + (askSd ? "standard deviation" : "variance") + "?",
                                  "A Poisson's variance equals its mean, " + n(lambda)
                                      + (askSd ? ", so its SD is " + kRoot + n(lambda) + " = " + n(root) + "." : "."),
                                  askSd ? root : lambda, {static_cast<double>(lambda), root, static_cast<double>(lambda * lambda), lambda / 2.0});
        q.params = {static_cast<double>(lambda), askSd ? 1.0 : 0.0};
        return q;
    }
    case 2: {
        static const int widths[3] = {6, 12, 18};
        const int w = widths[rng.uniformInt(0, 2)];
        const int a = rng.uniformInt(-5, 20);
        const int b = a + w;
        const double var = w * w / 12.0;
        NumberStyle style;
        style.allowNegative = true;
        StatsQuestion q = numeric(rng, cat,
                                  "X is uniform between " + n(a) + " and " + n(b) + ". What is its variance?",
                                  "A uniform on [a, b] has variance (b " + kMinus + " a)" + kSquared + " / 12 = " + n(w) + kSquared + " / 12 = "
                                      + n(w * w) + " / 12 = " + n(var) + ".",
                                  var, {w / 12.0, w * w / 4.0, w / std::sqrt(12.0), (a + b) / 2.0}, style);
        q.params = {static_cast<double>(a), static_cast<double>(b)};
        return q;
    }
    case 3: {
        static const int rates[7] = {2, 3, 4, 5, 6, 10, 12};
        static const int waits[4] = {5, 10, 15, 20};
        const int rate = rates[rng.uniformInt(0, 6)];
        const bool already = rng.chance(0.5);
        const int waited = already ? waits[rng.uniformInt(0, 3)] : 0;
        const double mean = 60.0 / rate;
        StatsQuestion q = numeric(rng, cat,
                                  "Buses arrive as a Poisson process, " + n(rate) + " an hour on average. "
                                      + (already ? "You have already waited " + n(waited) + " minutes. How many more minutes do you expect to wait?"
                                                 : std::string("You have just got to the stop. How many minutes do you expect to wait?")),
                                  "The gaps are exponential with mean 1 / rate = 60 / " + n(rate) + " = " + n(mean)
                                      + " minutes. " + (already ? "The exponential is memoryless: the time already waited changes nothing."
                                                                : "That is the expected wait from any moment."),
                                  mean, {mean - waited, mean + waited, 30.0 / rate, static_cast<double>(rate), 120.0 / rate});
        q.params = {static_cast<double>(rate), static_cast<double>(waited)};
        return q;
    }
    default: {
        static const int sides[6] = {4, 6, 8, 10, 12, 20};
        const int k = sides[rng.uniformInt(0, 5)];
        const bool failures = rng.chance(0.4);
        StatsQuestion q = numeric(rng, cat,
                                  "You roll a fair " + n(k) + "-sided die until it shows a 1. What is the expected number of "
                                      + (failures ? "rolls before the first 1 (not counting it)?" : "rolls, counting the last one?"),
                                  "The number of rolls is geometric with p = 1/" + n(k) + ", so it averages 1/p = " + n(k) + " rolls"
                                      + (failures ? "; take off the successful one: " + n(k - 1) + "." : "."),
                                  failures ? k - 1 : k, {static_cast<double>(k - 1), static_cast<double>(k), static_cast<double>(k + 1), k / 2.0,
                                                         static_cast<double>(k * k)});
        q.params = {static_cast<double>(k), failures ? 1.0 : 0.0};
        return q;
    }
    }
}

// ---- Sampling & confidence intervals ----

StatsQuestion sampling(Random& rng, int variant)
{
    const auto cat = StatsCategory::Sampling;
    switch (variant) {
    case 0: {
        static const int sizes[6] = {16, 25, 36, 64, 100, 400};
        const int sigma = rng.uniformInt(2, 30);
        const int size = sizes[rng.uniformInt(0, 5)];
        const double root = std::sqrt(static_cast<double>(size));
        StatsQuestion q = numeric(rng, cat,
                                  "A sample of " + n(size) + " has standard deviation " + n(sigma)
                                      + ". What is the half-width of a 95% confidence interval for the mean? (Use 2 for 1.96.)",
                                  "The standard error is " + n(sigma) + " / " + kRoot + n(size) + " = " + n(sigma / root) + ", and 95% is about 2 standard errors: "
                                      + n(2 * sigma / root) + ".",
                                  2 * sigma / root, {sigma / root, 2.0 * sigma / size, 2.0 * sigma, 4 * sigma / root});
        q.params = {static_cast<double>(sigma), static_cast<double>(size)};
        return q;
    }
    case 1: {
        const int m = rng.uniformInt(2, 10);
        const int h = rng.uniformInt(1, 5);
        const double sigma = m * h / 2.0;
        StatsQuestion q = numeric(rng, cat,
                                  "Measurements have standard deviation " + n(sigma) + ". How many do you need for a 95% confidence interval of "
                                      + "\xC2\xB1" + n(h) + " around the mean? (Use 2 for 1.96.)",
                                  "You need 2 " + kTimes + " " + n(sigma) + " / " + kRoot + "n = " + n(h) + ", so " + kRoot + "n = " + n(2 * sigma)
                                      + " / " + n(h) + " = " + n(m) + " and n = " + n(m * m) + ".",
                                  m * m, {static_cast<double>(m), 2.0 * m * m, m * m / 4.0, 4.0 * m * m, m * m / 2.0});
        q.params = {sigma, static_cast<double>(h)};
        return q;
    }
    case 2: {
        const int n0 = 10 * rng.uniformInt(5, 40);
        const int f = rng.uniformInt(2, 3);
        NumberStyle style;
        style.grid = 1;
        style.step = n0;
        StatsQuestion q = numeric(rng, cat,
                                  "A poll of " + n(n0) + " people gives a 95% confidence interval. How many people would make the interval "
                                      + (f == 2 ? "half" : "a third") + " as wide?",
                                  "The width shrinks like 1/" + kRoot + "n, so to divide it by " + n(f) + " you need " + n(f) + kSquared + " = "
                                      + n(f * f) + " times as many: " + n(f * f * n0) + ".",
                                  f * f * n0, {static_cast<double>(f * n0), std::round(std::sqrt(static_cast<double>(f)) * n0),
                                               static_cast<double>(n0) / f, 2.0 * f * n0},
                                  style);
        q.params = {static_cast<double>(n0), static_cast<double>(f)};
        return q;
    }
    case 3: {
        static const int polls[10][2] = {{50, 100}, {50, 400}, {50, 25}, {20, 100}, {80, 100},
                                         {10, 100}, {90, 100}, {20, 400}, {10, 900}, {40, 600}};
        const int i = rng.uniformInt(0, 9);
        const int pc = polls[i][0], size = polls[i][1];
        const double p = pc / 100.0;
        const double se = 100 * std::sqrt(p * (1 - p) / size);
        StatsQuestion q = numeric(rng, cat,
                                  "In a poll of " + n(size) + " people, " + n(pc) + "% say yes. What is the standard error of that percentage?",
                                  "SE = " + kRoot + "(p(1 " + kMinus + " p) / n) = " + kRoot + "(" + n(p) + " " + kTimes + " " + n(1 - p) + " / "
                                      + n(size) + ") = " + n(se / 100) + ", or " + n(se) + "%.",
                                  se, {2 * se, se / 2, 100 * std::sqrt(p / size), 100 * p * (1 - p) / std::sqrt(static_cast<double>(size))},
                                  percentStyle(0.01, 0.5));
        q.params = {p, static_cast<double>(size)};
        return q;
    }
    default: {
        static const int flips[4] = {100, 400, 900, 2500};
        const int size = flips[rng.uniformInt(0, 3)];
        const int sd = static_cast<int>(std::lround(std::sqrt(static_cast<double>(size)))) / 2;
        int z2 = rng.uniformInt(2, 6);
        while ((z2 * sd) % 2 != 0)
            z2 = rng.uniformInt(2, 6);
        const int heads = size / 2 + z2 * sd / 2;
        const double z = z2 / 2.0;
        NumberStyle style;
        style.step = 0.5;
        StatsQuestion q = numeric(rng, cat,
                                  "You flip a coin " + n(size) + " times and get " + n(heads)
                                      + " heads. How many standard deviations is that above what a fair coin would average?",
                                  "A fair coin averages " + n(size / 2) + " heads with SD " + kRoot + "(n/4) = " + kRoot + n(size / 4) + " = " + n(sd)
                                      + ". " + n(heads) + " is " + n(heads - size / 2) + " above, so z = " + n(heads - size / 2) + " / " + n(sd)
                                      + " = " + n(z) + ".",
                                  z, {(heads - size / 2.0) / std::sqrt(static_cast<double>(size)), 2 * z, z / 2, z * z, (heads - size / 2.0) / (size / 4.0)},
                                  style);
        q.params = {static_cast<double>(size), static_cast<double>(heads)};
        return q;
    }
    }
}

// ---- Volatility & Sharpe ----

StatsQuestion tradingStats(Random& rng, int variant)
{
    const auto cat = StatsCategory::TradingStats;
    switch (variant) {
    case 0: {
        const double d = rng.uniformInt(5, 30) / 10.0;
        StatsQuestion q = numeric(rng, cat,
                                  "A stock's daily volatility is " + n(d) + "%. Roughly what is its annual volatility? (Use " + kRoot + "252 "
                                      + kAbout + " 16.)",
                                  "Volatility grows with the square root of time: " + n(d) + "% " + kTimes + " " + kRoot + "252 " + kAbout + " "
                                      + n(d) + " " + kTimes + " 16 = " + n(16 * d) + "%.",
                                  16 * d, {252 * d, 12 * d, d * std::sqrt(12.0), 7.2 * d}, percentStyle(0.1, 2.0));
        q.params = {d};
        return q;
    }
    case 1: {
        const int a = 8 * rng.uniformInt(1, 10);
        StatsQuestion q = numeric(rng, cat,
                                  "A stock's annual volatility is " + n(a) + "%. Roughly what is its daily volatility? (Use " + kRoot + "252 "
                                      + kAbout + " 16.)",
                                  "Divide by the square root of the number of trading days: " + n(a) + "% / 16 = " + n(a / 16.0) + "%.",
                                  a / 16.0, {a / 252.0, a / 12.0, a / std::sqrt(12.0), a / 4.0, a / 8.0}, percentStyle(0.01, 0.5));
        q.params = {static_cast<double>(a)};
        return q;
    }
    case 2: {
        const double s = rng.uniformInt(1, 20) / 100.0;
        NumberStyle style;
        style.step = 0.1;
        StatsQuestion q = numeric(rng, cat,
                                  "A strategy's daily Sharpe ratio is " + n(s) + ". Roughly what is its annual Sharpe ratio? (252 trading days; "
                                      + kRoot + "252 " + kAbout + " 16.)",
                                  "The mean grows with time and the SD with its square root, so the Sharpe ratio scales by " + kRoot + "252 "
                                      + kAbout + " 16: " + n(s) + " " + kTimes + " 16 = " + n(16 * s) + ".",
                                  16 * s, {252 * s, s, 12 * s, 4 * s}, style);
        q.params = {s};
        return q;
    }
    case 3: {
        const double d = rng.uniformInt(5, 30) / 10.0;
        StatsQuestion q = numeric(rng, cat,
                                  "Daily volatility is " + n(d) + "%. Roughly what is the weekly volatility? (Five trading days; " + kRoot + "5 "
                                      + kAbout + " 2.24.)",
                                  "Scale by the square root of the number of days: " + n(d) + "% " + kTimes + " " + kRoot + "5 " + kAbout + " "
                                      + n(d) + " " + kTimes + " 2.24 = " + n(std::round(224 * d) / 100) + "%.",
                                  2.24 * d, {5 * d, std::sqrt(7.0) * d, d, 7 * d}, percentStyle(0.01, 0.5));
        q.params = {d};
        return q;
    }
    case 4: {
        static const int prices[7] = {40, 50, 80, 100, 120, 150, 200};
        static const int vols[6] = {12, 18, 24, 30, 36, 48};
        const int price = prices[rng.uniformInt(0, 6)];
        const int vol = vols[rng.uniformInt(0, 5)];
        const double annual = price * vol / 100.0;
        const double month = annual / std::sqrt(12.0);
        NumberStyle style;
        style.grid = 0.1;
        style.step = 0.5;
        StatsQuestion q = numeric(rng, cat,
                                  "A stock at $" + n(price) + " has annual volatility " + n(vol)
                                      + "%. About how many dollars is a one-standard-deviation move over a month, to one decimal place? (A month is 1/12 of a year; "
                                      + kRoot + "12 " + kAbout + " 3.46.)",
                                  "A year's 1-SD move is " + n(vol) + "% of $" + n(price) + " = $" + n(annual) + ". Over a month divide by " + kRoot
                                      + "12: " + n(annual) + " / 3.46 " + kAbout + " $" + n(std::round(month * 10) / 10) + ".",
                                  month, {annual / 12, annual, annual / std::sqrt(52.0), annual / 16}, style);
        q.params = {static_cast<double>(price), static_cast<double>(vol)};
        return q;
    }
    case 5: {
        const int k = rng.uniformInt(1, 3);
        StatsQuestion q = numeric(rng, cat,
                                  "A strategy's yearly returns are normal with an annual Sharpe ratio of " + n(k)
                                      + " (mean return / SD). About how often does it have a losing year?",
                                  "A loss means a return more than " + n(k) + " SD" + (k > 1 ? "s" : "") + " below the mean. By 68-95-99.7 that is about "
                                      + n(ruleTail(k)) + "% of years.",
                                  ruleTail(k), {16.0, 2.5, 0.15, 32.0, 5.0, 50.0, 84.0}, percentStyle(0.01, 5.0));
        q.params = {static_cast<double>(k)};
        return q;
    }
    default: {
        const int which = rng.uniformInt(0, 2);
        if (which == 0)
            return textChoices(rng, cat, "X and Y have zero correlation. Which is true?",
                               "Correlation only measures straight-line dependence. If X is symmetric about 0 and Y = X" + kSquared
                                   + ", Y depends on X completely, yet their correlation is zero.",
                               "They can still be dependent",
                               {"They must be independent", "One of them must be constant", "Their covariance is positive",
                                "Var(X + Y) > Var(X) + Var(Y)", "Y can't be a function of X"});
        if (which == 1)
            return textChoices(rng, cat, "X and Y are independent. Which is true?",
                               "Independence means E[XY] = E[X]E[Y], so the covariance, and with it the correlation, is zero. The converse fails.",
                               "Their correlation is zero",
                               {"Their correlation could be anything", "Var(X " + kMinus + " Y) = Var(X) " + kMinus + " Var(Y)",
                                "E[XY] = E[X] + E[Y]", "Their covariance is 1", "Var(X + Y) = Var(X) + Var(Y) + 2"});
        return textChoices(rng, cat, "X is standard normal and Y = X" + kSquared + ". What is corr(X, Y)?",
                           "Cov(X, X" + kSquared + ") = E[X" + "\xC2\xB3" + "] " + kMinus + " E[X]E[X" + kSquared
                               + "] = 0 because X is symmetric. So the correlation is 0, although Y is a function of X.",
                           "0", {"1", kMinus + "1", "0.5", "It is undefined", kRoot + "2 / 2"});
    }
    }
}

} // namespace

const char* statsCategoryName(StatsCategory category)
{
    switch (category) {
    case StatsCategory::Centre: return "Mean & median";
    case StatsCategory::Spread: return "Variance & SD";
    case StatsCategory::Combining: return "Combining variables";
    case StatsCategory::Regression: return "Correlation & regression";
    case StatsCategory::Normal: return "Normal distribution";
    case StatsCategory::Distributions: return "Distributions";
    case StatsCategory::Sampling: return "Sampling & CIs";
    case StatsCategory::TradingStats: return "Volatility & Sharpe";
    }
    return "";
}

int statsCategoryTier(StatsCategory category)
{
    switch (category) {
    case StatsCategory::Centre:
    case StatsCategory::Spread:
        return 1;
    case StatsCategory::Combining:
    case StatsCategory::Regression:
    case StatsCategory::Normal:
    case StatsCategory::Distributions:
        return 2;
    default:
        return 3;
    }
}

std::string formatStatsNumber(double value)
{
    const long long cents = std::llround(value * 100);
    if (cents == 0)
        return "0";
    const long long whole = std::llabs(cents) / 100;
    const long long frac = std::llabs(cents) % 100;
    std::string text = (cents < 0 ? kMinus : std::string()) + std::to_string(whole);
    if (frac != 0) {
        text += '.';
        text += static_cast<char>('0' + frac / 10);
        if (frac % 10 != 0)
            text += static_cast<char>('0' + frac % 10);
    }
    return text;
}

int statsVariantCount(StatsCategory category)
{
    switch (category) {
    case StatsCategory::Centre: return 4;
    case StatsCategory::Spread: return 4;
    case StatsCategory::Combining: return 6;
    case StatsCategory::Regression: return 6;
    case StatsCategory::Normal: return 5;
    case StatsCategory::Distributions: return 5;
    case StatsCategory::Sampling: return 5;
    case StatsCategory::TradingStats: return 7;
    }
    return 1;
}

StatsQuestion generateStatsQuestion(Random& rng, StatsCategory category)
{
    const int variant = rng.uniformInt(0, statsVariantCount(category) - 1);
    return generateStatsQuestion(rng, category, variant);
}

StatsQuestion generateStatsQuestion(Random& rng, StatsCategory category, int variant)
{
    StatsQuestion q;
    switch (category) {
    case StatsCategory::Centre: q = centre(rng, variant); break;
    case StatsCategory::Spread: q = spread(rng, variant); break;
    case StatsCategory::Combining: q = combining(rng, variant); break;
    case StatsCategory::Regression: q = regression(rng, variant); break;
    case StatsCategory::Normal: q = normal(rng, variant); break;
    case StatsCategory::Distributions: q = distributions(rng, variant); break;
    case StatsCategory::Sampling: q = sampling(rng, variant); break;
    case StatsCategory::TradingStats: q = tradingStats(rng, variant); break;
    }
    q.variant = variant;
    return q;
}

std::vector<StatsQuestion> generateStatsPaper(Random& rng, int count)
{
    count = std::max(0, count);
    const int first = static_cast<int>(std::lround(count * 0.3));
    const int second = static_cast<int>(std::lround(count * 0.4));
    const int sizes[3] = {first, second, count - first - second};
    const std::vector<std::vector<StatsCategory>> tiers = {
        {StatsCategory::Centre, StatsCategory::Spread},
        {StatsCategory::Combining, StatsCategory::Regression, StatsCategory::Normal, StatsCategory::Distributions},
        {StatsCategory::Sampling, StatsCategory::TradingStats},
    };
    std::vector<StatsQuestion> paper;
    std::set<std::pair<int, int>> templates;
    std::set<std::string> texts;
    for (std::size_t t = 0; t < tiers.size(); ++t) {
        std::vector<StatsCategory> cats = tiers[t];
        rng.shuffle(cats.begin(), cats.end()); // which categories get the odd extra question
        std::vector<StatsCategory> plan;
        for (int i = 0; i < sizes[t]; ++i)
            plan.push_back(cats[static_cast<std::size_t>(i) % cats.size()]);
        rng.shuffle(plan.begin(), plan.end());
        for (StatsCategory c : plan) {
            // A template not used yet in this paper, and a text not seen.
            StatsQuestion q = generateStatsQuestion(rng, c);
            for (int tries = 0; tries < 20
                                && (templates.count({static_cast<int>(c), q.variant}) > 0 || texts.count(q.text) > 0);
                 ++tries)
                q = generateStatsQuestion(rng, c);
            templates.insert({static_cast<int>(c), q.variant});
            texts.insert(q.text);
            paper.push_back(std::move(q));
        }
    }
    return paper;
}

} // namespace qp
