#include "quantcore/estimation.hpp"

#include <cmath>
#include <cstdlib>

namespace qp {

namespace {

const std::string kMinus = "\xE2\x88\x92"; // −
const std::string kTimes = "\xC3\x97";     // ×
const std::string kDivide = "\xC3\xB7";    // ÷
const std::string kRoot = "\xE2\x88\x9A";  // √

// Superscript digits ⁰ to ⁹.
const char* const kSuperscripts[10] = {
    "\xE2\x81\xB0", "\xC2\xB9", "\xC2\xB2", "\xC2\xB3", "\xE2\x81\xB4",
    "\xE2\x81\xB5", "\xE2\x81\xB6", "\xE2\x81\xB7", "\xE2\x81\xB8", "\xE2\x81\xB9",
};

std::string superscript(int value)
{
    std::string digits = std::to_string(value);
    std::string text;
    for (char c : digits)
        text += kSuperscripts[c - '0'];
    return text;
}

std::string num(double v)
{
    return formatEstimationNumber(v);
}

// A whole number in [lo, hi] that is not a multiple of ten.
int awkward(Random& rng, int lo, int hi)
{
    int n = rng.uniformInt(lo, hi);
    while (n % 10 == 0)
        n = rng.uniformInt(lo, hi);
    return n;
}

long long isqrtFloor(long long n)
{
    long long r = static_cast<long long>(std::sqrt(static_cast<double>(n)));
    while (r * r > n)
        --r;
    while ((r + 1) * (r + 1) <= n)
        ++r;
    return r;
}

const char* tipFor(EstimationKind kind)
{
    switch (kind) {
    case EstimationKind::Multiply:
        return "Round one factor to a round number, then correct: 47 \xC3\x97 389 \xE2\x89\x88 50 \xC3\x97 389 \xE2\x88\x92 3 \xC3\x97 389.";
    case EstimationKind::Divide:
        return "Round the divisor, then nudge: dividing by 48 instead of 50 makes the answer about 4% bigger.";
    case EstimationKind::PercentOf:
        return "Build the percentage from easy pieces: 17% = 10% + 5% + 2%.";
    case EstimationKind::DecimalTimes:
        return "Drop the decimal point, multiply, then put it back: 4.7 \xC3\x97 38 is 47 \xC3\x97 38 / 10.";
    case EstimationKind::ThreeDigitProduct:
        return "Round both to two significant figures; if you round one up and the other down the errors cancel.";
    case EstimationKind::LongDivision:
        return "Count the digits first to get the size right, then divide the leading digits.";
    case EstimationKind::RatioPercent:
        return "Find 10% of the whole, then see how many tens fit: 2,300 of 6,100 is a bit under 4 \xC3\x97 610.";
    case EstimationKind::TripleProduct:
        return "Pair the factors that make round numbers first, then multiply in the last one.";
    case EstimationKind::SquareRoot:
        return "Bracket between squares: 76\xC2\xB2 = 5,776, so \xE2\x88\x9A" "5,830 is a little over 76.";
    case EstimationKind::DivideByDecimal:
        return "Dividing by 0.37 is multiplying by about 2.7: 1 / 0.37 = 100 / 37.";
    case EstimationKind::Mixed:
        return "Cancel before you multiply: divide one factor by the divisor first, then multiply.";
    case EstimationKind::Growth:
        return "Rule of 72: at r% money doubles in about 72/r years.";
    case EstimationKind::BigProduct:
        return "Work in thousands: 4,700 \xC3\x97 3,200 is 4.7 \xC3\x97 3.2 million.";
    }
    return "";
}

std::vector<EstimationKind> kindsOfTier(int tier)
{
    std::vector<EstimationKind> kinds;
    for (int k = 0; k < kEstimationKindCount; ++k)
        if (estimationKindTier(static_cast<EstimationKind>(k)) == tier)
            kinds.push_back(static_cast<EstimationKind>(k));
    return kinds;
}

} // namespace

const char* estimationKindName(EstimationKind kind)
{
    switch (kind) {
    case EstimationKind::Multiply: return "Multiply";
    case EstimationKind::Divide: return "Divide";
    case EstimationKind::PercentOf: return "Percent of";
    case EstimationKind::DecimalTimes: return "Decimals";
    case EstimationKind::ThreeDigitProduct: return "3-digit product";
    case EstimationKind::LongDivision: return "Long division";
    case EstimationKind::RatioPercent: return "Ratio as %";
    case EstimationKind::TripleProduct: return "Triple product";
    case EstimationKind::SquareRoot: return "Square root";
    case EstimationKind::DivideByDecimal: return "Divide by decimal";
    case EstimationKind::Mixed: return "Mixed";
    case EstimationKind::Growth: return "Growth";
    case EstimationKind::BigProduct: return "Big product";
    }
    return "";
}

int estimationKindTier(EstimationKind kind)
{
    const int k = static_cast<int>(kind);
    return k < 4 ? 1 : k < 9 ? 2 : 3;
}

EstimationProblem generateEstimationProblem(Random& rng, EstimationKind kind)
{
    EstimationProblem p;
    p.kind = kind;
    p.tier = estimationKindTier(kind);
    p.tip = tipFor(kind);
    std::vector<double>& ops = p.operands;
    switch (kind) {
    case EstimationKind::Multiply: {
        const int a = awkward(rng, 12, 98);
        const int b = awkward(rng, 102, 998);
        ops = {static_cast<double>(a), static_cast<double>(b)};
        p.text = num(a) + " " + kTimes + " " + num(b);
        p.answer = static_cast<double>(a) * b;
        break;
    }
    case EstimationKind::Divide: {
        const int n = awkward(rng, 1002, 9998);
        const int d = awkward(rng, 13, 97);
        ops = {static_cast<double>(n), static_cast<double>(d)};
        p.text = num(n) + " " + kDivide + " " + num(d);
        p.answer = static_cast<double>(n) / d;
        break;
    }
    case EstimationKind::PercentOf: {
        int pc = rng.uniformInt(3, 97);
        while (pc % 5 == 0)
            pc = rng.uniformInt(3, 97);
        const int n = awkward(rng, 1002, 9998);
        ops = {static_cast<double>(pc), static_cast<double>(n)};
        p.text = num(pc) + "% of " + num(n);
        p.answer = static_cast<double>(pc) * n / 100.0;
        break;
    }
    case EstimationKind::DecimalTimes: {
        const int x = awkward(rng, 11, 99);
        const int y = awkward(rng, 12, 98);
        ops = {x / 10.0, static_cast<double>(y)};
        p.text = num(x / 10.0) + " " + kTimes + " " + num(y);
        p.answer = x / 10.0 * y;
        break;
    }
    case EstimationKind::ThreeDigitProduct: {
        const int a = awkward(rng, 102, 998);
        const int b = awkward(rng, 102, 998);
        ops = {static_cast<double>(a), static_cast<double>(b)};
        p.text = num(a) + " " + kTimes + " " + num(b);
        p.answer = static_cast<double>(a) * b;
        break;
    }
    case EstimationKind::LongDivision: {
        long long n = rng.uniformLong(10003, 99997);
        while (n % 10 == 0)
            n = rng.uniformLong(10003, 99997);
        const int d = awkward(rng, 102, 998);
        ops = {static_cast<double>(n), static_cast<double>(d)};
        p.text = num(static_cast<double>(n)) + " " + kDivide + " " + num(d);
        p.answer = static_cast<double>(n) / d;
        break;
    }
    case EstimationKind::RatioPercent: {
        const int w = awkward(rng, 1002, 9998);
        const int part = awkward(rng, w / 20, 9 * w / 10);
        ops = {static_cast<double>(part), static_cast<double>(w)};
        p.text = num(part) + " is what % of " + num(w) + "?";
        p.answer = 100.0 * part / w;
        p.percent = true;
        break;
    }
    case EstimationKind::TripleProduct: {
        const int a = awkward(rng, 12, 98);
        const int b = awkward(rng, 12, 98);
        const int c = awkward(rng, 12, 98);
        ops = {static_cast<double>(a), static_cast<double>(b), static_cast<double>(c)};
        p.text = num(a) + " " + kTimes + " " + num(b) + " " + kTimes + " " + num(c);
        p.answer = static_cast<double>(a) * b * c;
        break;
    }
    case EstimationKind::SquareRoot: {
        long long n = rng.uniformLong(1002, 99998);
        while (isqrtFloor(n) * isqrtFloor(n) == n || n % 10 == 0)
            n = rng.uniformLong(1002, 99998);
        ops = {static_cast<double>(n)};
        p.text = kRoot + num(static_cast<double>(n));
        p.answer = std::sqrt(static_cast<double>(n));
        break;
    }
    case EstimationKind::DivideByDecimal: {
        const int n = awkward(rng, 1002, 9998);
        const int d = awkward(rng, 11, 99);
        ops = {static_cast<double>(n), d / 100.0};
        p.text = num(n) + " " + kDivide + " " + num(d / 100.0);
        p.answer = n / (d / 100.0);
        break;
    }
    case EstimationKind::Mixed: {
        const int a = awkward(rng, 12, 98);
        const int b = awkward(rng, 102, 998);
        const int c = awkward(rng, 12, 98);
        ops = {static_cast<double>(a), static_cast<double>(b), static_cast<double>(c)};
        p.text = num(a) + " " + kTimes + " " + num(b) + " " + kDivide + " " + num(c);
        p.answer = static_cast<double>(a) * b / c;
        break;
    }
    case EstimationKind::Growth: {
        const int principal = awkward(rng, 1002, 9998);
        const int rate = rng.uniformInt(2, 12);
        const int years = rng.uniformInt(5, 20);
        ops = {static_cast<double>(principal), static_cast<double>(rate), static_cast<double>(years)};
        p.text = num(principal) + " " + kTimes + " 1." + (rate < 10 ? "0" : "") + std::to_string(rate) + superscript(years);
        p.answer = principal * std::pow(1.0 + rate / 100.0, years);
        break;
    }
    case EstimationKind::BigProduct: {
        const int a = awkward(rng, 1002, 9998);
        const int b = awkward(rng, 1002, 9998);
        ops = {static_cast<double>(a), static_cast<double>(b)};
        p.text = num(a) + " " + kTimes + " " + num(b) + " (in millions)";
        p.answer = static_cast<double>(a) * b / 1e6;
        break;
    }
    }
    return p;
}

EstimationProblem generateEstimationProblem(Random& rng, int tier)
{
    const std::vector<EstimationKind> kinds = kindsOfTier(std::max(1, std::min(3, tier)));
    return generateEstimationProblem(rng, rng.pick(kinds));
}

EstimationProblem EstimationRun::next(Random& rng)
{
    int tier = index_ < 6 ? 1 : index_ < 14 ? 2 : 3;
    if (tier == 3 && !rng.chance(0.6))
        tier = 2;
    std::vector<EstimationKind> kinds;
    for (EstimationKind k : kindsOfTier(tier))
        if (static_cast<int>(k) != previousKind_)
            kinds.push_back(k);
    const EstimationKind kind = rng.pick(kinds);
    EstimationProblem p = generateEstimationProblem(rng, kind);
    for (int tries = 0; tries < 20 && texts_.count(p.text) > 0; ++tries)
        p = generateEstimationProblem(rng, kind);
    texts_.insert(p.text);
    previousKind_ = static_cast<int>(kind);
    ++index_;
    return p;
}

double estimationError(double answer, double attempt)
{
    if (answer == 0.0)
        return 1e9;
    return (attempt - answer) / std::abs(answer);
}

EstimationGrade gradeEstimation(double answer, double attempt)
{
    const double e = std::abs(estimationError(answer, attempt));
    if (e <= kEstimationTight + 1e-9)
        return EstimationGrade::Right;
    if (e <= kEstimationLoose + 1e-9)
        return EstimationGrade::Close;
    return EstimationGrade::Wrong;
}

double estimationPoints(EstimationGrade grade)
{
    return grade == EstimationGrade::Right ? 1.0 : grade == EstimationGrade::Close ? 0.5 : 0.0;
}

std::string formatEstimationNumber(double value)
{
    const double a = std::abs(value);
    std::string text;
    if (a >= 999.5) {
        const std::string digits = std::to_string(std::llround(a));
        for (std::size_t i = 0; i < digits.size(); ++i) {
            if (i > 0 && (digits.size() - i) % 3 == 0)
                text += ',';
            text += digits[i];
        }
    } else {
        const int decimals = a >= 10 ? 1 : a >= 1 ? 2 : 3;
        long long scale = 1;
        for (int i = 0; i < decimals; ++i)
            scale *= 10;
        const long long scaled = std::llround(a * static_cast<double>(scale));
        text = std::to_string(scaled / scale);
        std::string frac = std::to_string(scaled % scale);
        while (static_cast<int>(frac.size()) < decimals)
            frac = "0" + frac;
        while (!frac.empty() && frac.back() == '0')
            frac.pop_back();
        if (!frac.empty())
            text += "." + frac;
    }
    return value < 0 && text != "0" ? kMinus + text : text;
}

} // namespace qp
