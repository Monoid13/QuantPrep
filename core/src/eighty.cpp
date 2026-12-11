#include "quantcore/eighty.hpp"

#include <array>

namespace qp {

namespace {

const std::string kTimes = "\xC3\x97";  // ×
const std::string kDivide = "\xC3\xB7"; // ÷
const std::string kMinus = "\xE2\x88\x92"; // −

std::string num(const Rational& r)
{
    return formatEightyNumber(r);
}

// A whole number in [lo, hi] that is not a multiple of 10, so the sums are not trivial.
int awkward(Random& rng, int lo, int hi)
{
    for (;;) {
        const int n = rng.uniformInt(lo, hi);
        if (n % 10 != 0)
            return n;
    }
}

EightyQuestion multiplication(Random& rng)
{
    int a = 0;
    int b = 0;
    if (rng.chance(0.6)) {
        a = awkward(rng, 13, 99);
        b = awkward(rng, 13, 99);
    } else {
        a = awkward(rng, 102, 999);
        b = rng.uniformInt(3, 9);
    }
    return {std::to_string(a) + " " + kTimes + " " + std::to_string(b), Rational(a) * Rational(b),
            EightyCategory::Multiplication};
}

EightyQuestion decimals(Random& rng)
{
    const Rational a = Rational::fromScaled(awkward(rng, 11, 99), rng.uniformInt(1, 2));
    const Rational b = Rational::fromScaled(awkward(rng, 2, 99), rng.uniformInt(1, 3));
    return {num(a) + " " + kTimes + " " + num(b), a * b, EightyCategory::Decimals};
}

EightyQuestion division(Random& rng)
{
    const int quotient = rng.chance(0.7) ? awkward(rng, 12, 99) : awkward(rng, 101, 399);
    const int divisor = rng.chance(0.5) ? rng.uniformInt(3, 9) : awkward(rng, 11, 25);
    const int shiftDividend = rng.chance(0.5) ? 0 : rng.uniformInt(1, 2);
    const int shiftDivisor = rng.chance(0.5) ? 0 : rng.uniformInt(1, 2);
    const Rational dividend = Rational::fromScaled(static_cast<long long>(quotient) * divisor, shiftDividend);
    const Rational by = Rational::fromScaled(divisor, shiftDivisor);
    return {num(dividend) + " " + kDivide + " " + num(by), dividend / by, EightyCategory::Division};
}

EightyQuestion addSubtract(Random& rng)
{
    const Rational a = Rational::fromScaled(rng.uniformInt(1001, 99999), rng.uniformInt(1, 3));
    const Rational b = Rational::fromScaled(rng.uniformInt(1001, 99999), rng.uniformInt(1, 3));
    if (rng.chance(0.55))
        return {num(a) + " " + kMinus + " " + num(b), a - b, EightyCategory::AddSubtract};
    return {num(a) + " + " + num(b), a + b, EightyCategory::AddSubtract};
}

EightyQuestion percentages(Random& rng)
{
    static const std::vector<Rational> rates = {
        Rational(15), Rational(35), Rational(45), Rational(65), Rational(85), Rational(12),
        Rational(18), Rational(24), Rational(36), Rational(125, 10), Rational(175, 10), Rational(375, 10),
        Rational(25, 10), Rational(75, 10), Rational(120), Rational(135), Rational(4), Rational(8),
    };
    const Rational rate = rng.pick(rates);
    const Rational base = rng.chance(0.75) ? Rational(awkward(rng, 24, 980))
                                           : Rational::fromScaled(awkward(rng, 120, 9800), 1);
    return {num(rate) + "% of " + num(base), rate * base / Rational(100), EightyCategory::Percentages};
}

EightyQuestion fractions(Random& rng)
{
    static const std::array<int, 6> denominators = {4, 5, 8, 16, 20, 25};
    const int den = denominators[static_cast<std::size_t>(rng.uniformInt(0, 5))];
    int top = rng.uniformInt(1, den - 1);
    while (Rational(top, den).den() != den) // keep the fraction in lowest terms
        top = rng.uniformInt(1, den - 1);
    const Rational frac(top, den);
    const std::string fracText = std::to_string(top) + "/" + std::to_string(den);
    switch (rng.uniformInt(0, 2)) {
    case 0: {
        const Rational whole(awkward(rng, 12, 240));
        return {fracText + " " + kTimes + " " + num(whole), frac * whole, EightyCategory::Fractions};
    }
    case 1: {
        const Rational dec = Rational::fromScaled(awkward(rng, 11, 99), 2);
        if (rng.chance(0.5))
            return {fracText + " + " + num(dec), frac + dec, EightyCategory::Fractions};
        return {num(dec) + " " + kMinus + " " + fracText, dec - frac, EightyCategory::Fractions};
    }
    default: {
        // A multiple of the numerator, so the answer is a whole number or terminating decimal.
        const Rational whole(static_cast<long long>(top) * rng.uniformInt(2, 12));
        return {num(whole) + " " + kDivide + " " + fracText, whole / frac, EightyCategory::Fractions};
    }
    }
}

EightyQuestion multiStep(Random& rng)
{
    switch (rng.uniformInt(0, 3)) {
    case 0: {
        const int a = awkward(rng, 13, 79), b = rng.uniformInt(3, 9), c = awkward(rng, 21, 399);
        return {std::to_string(a) + " " + kTimes + " " + std::to_string(b) + " " + kMinus + " " + std::to_string(c),
                Rational(a) * Rational(b) - Rational(c), EightyCategory::MultiStep};
    }
    case 1: {
        const int a = awkward(rng, 11, 99), b = awkward(rng, 11, 99), c = rng.uniformInt(3, 12);
        return {"(" + std::to_string(a) + " + " + std::to_string(b) + ") " + kTimes + " " + std::to_string(c),
                (Rational(a) + Rational(b)) * Rational(c), EightyCategory::MultiStep};
    }
    case 2: {
        const int a = awkward(rng, 12, 150), b = rng.uniformInt(6, 19), c = rng.uniformInt(6, 19);
        return {std::to_string(a) + " " + kMinus + " " + std::to_string(b) + " " + kTimes + " " + std::to_string(c),
                Rational(a) - Rational(b) * Rational(c), EightyCategory::MultiStep};
    }
    default: {
        const int a = awkward(rng, 101, 999), b = awkward(rng, 101, 999), c = awkward(rng, 101, 999);
        return {std::to_string(a) + " + " + std::to_string(b) + " " + kMinus + " " + std::to_string(c),
                Rational(a) + Rational(b) - Rational(c), EightyCategory::MultiStep};
    }
    }
}

EightyQuestion squares(Random& rng)
{
    if (rng.chance(0.7)) {
        const int n = awkward(rng, 13, 99);
        return {std::to_string(n) + "\xC2\xB2", Rational(n) * Rational(n), EightyCategory::Squares};
    }
    const Rational x = Rational::fromScaled(awkward(rng, 11, 99), rng.uniformInt(1, 2));
    return {num(x) + "\xC2\xB2", x * x, EightyCategory::Squares};
}

} // namespace

const char* eightyCategoryName(EightyCategory category)
{
    switch (category) {
    case EightyCategory::Multiplication: return "Multiplication";
    case EightyCategory::Decimals: return "Decimal products";
    case EightyCategory::Division: return "Division";
    case EightyCategory::AddSubtract: return "Adding & subtracting";
    case EightyCategory::Percentages: return "Percentages";
    case EightyCategory::Fractions: return "Fractions";
    case EightyCategory::MultiStep: return "Multi-step";
    case EightyCategory::Squares: return "Squares";
    }
    return "";
}

std::string formatEightyNumber(const Rational& value)
{
    if (value < Rational(0))
        return kMinus + (-value).toDecimalString();
    return value.toDecimalString();
}

EightyQuestion generateEightyQuestion(Random& rng, EightyCategory category)
{
    switch (category) {
    case EightyCategory::Multiplication: return multiplication(rng);
    case EightyCategory::Decimals: return decimals(rng);
    case EightyCategory::Division: return division(rng);
    case EightyCategory::AddSubtract: return addSubtract(rng);
    case EightyCategory::Percentages: return percentages(rng);
    case EightyCategory::Fractions: return fractions(rng);
    case EightyCategory::MultiStep: return multiStep(rng);
    case EightyCategory::Squares: return squares(rng);
    }
    return multiplication(rng);
}

std::vector<EightyQuestion> generateEightyPaper(Random& rng, int count)
{
    std::vector<EightyCategory> plan;
    for (int i = 0; i < count; ++i)
        plan.push_back(static_cast<EightyCategory>(i % kEightyCategoryCount));
    rng.shuffle(plan.begin(), plan.end());
    std::vector<EightyQuestion> paper;
    std::string previous;
    for (EightyCategory c : plan) {
        EightyQuestion q = generateEightyQuestion(rng, c);
        while (q.text == previous)
            q = generateEightyQuestion(rng, c);
        previous = q.text;
        paper.push_back(q);
    }
    return paper;
}

} // namespace qp
