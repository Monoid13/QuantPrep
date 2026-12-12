#include "quantcore/eighty.hpp"

#include <algorithm>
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
        a = awkward(rng, 12, 49);
        b = rng.uniformInt(3, 9);
    } else {
        a = awkward(rng, 11, 25);
        b = awkward(rng, 11, 25);
    }
    return {std::to_string(a) + " " + kTimes + " " + std::to_string(b), Rational(a) * Rational(b),
            EightyCategory::Multiplication, {}, 0};
}

EightyQuestion decimals(Random& rng)
{
    const Rational a = Rational::fromScaled(awkward(rng, 11, 99), 1);
    const Rational b = rng.chance(0.5) ? Rational(rng.uniformInt(2, 9)) : Rational::fromScaled(rng.uniformInt(2, 9), 1);
    return {num(a) + " " + kTimes + " " + num(b), a * b, EightyCategory::Decimals, {}, 0};
}

EightyQuestion division(Random& rng)
{
    const int quotient = awkward(rng, 12, 99);
    if (rng.chance(0.3)) {
        // Dividing by 0.5, 0.25, 0.2 or 0.4: multiply instead.
        static const std::vector<Rational> by = {Rational(1, 2), Rational(1, 4), Rational(1, 5), Rational(2, 5)};
        const Rational d = rng.pick(by);
        const Rational dividend = Rational(quotient) * d;
        if (dividend.isTerminating())
            return {num(dividend) + " " + kDivide + " " + num(d), Rational(quotient), EightyCategory::Division, {}, 0};
    }
    const int divisor = rng.uniformInt(2, 12);
    const int shift = rng.chance(0.6) ? 0 : 1;
    const Rational dividend = Rational::fromScaled(static_cast<long long>(quotient) * divisor, shift);
    return {num(dividend) + " " + kDivide + " " + std::to_string(divisor), dividend / Rational(divisor), EightyCategory::Division, {}, 0};
}

EightyQuestion addSubtract(Random& rng)
{
    const int places = rng.uniformInt(1, 2);
    const Rational a = Rational::fromScaled(rng.uniformInt(places == 1 ? 101 : 1001, places == 1 ? 9999 : 9999), places);
    // One draw per statement: the order of evaluation of function arguments is unspecified, and the
    // same seed has to give the same question with every compiler.
    const int bPlaces = rng.uniformInt(1, places);
    const Rational b = Rational::fromScaled(rng.uniformInt(places == 1 ? 101 : 1001, places == 1 ? 9999 : 9999), bPlaces);
    if (rng.chance(0.5))
        return {num(a) + " " + kMinus + " " + num(b), a - b, EightyCategory::AddSubtract, {}, 0};
    return {num(a) + " + " + num(b), a + b, EightyCategory::AddSubtract, {}, 0};
}

EightyQuestion percentages(Random& rng)
{
    static const std::vector<Rational> rates = {
        Rational(5), Rational(10), Rational(15), Rational(20), Rational(25), Rational(30), Rational(40),
        Rational(60), Rational(75), Rational(125, 10), Rational(150), Rational(35), Rational(45),
    };
    const Rational rate = rng.pick(rates);
    const Rational base(4 * rng.uniformInt(5, 200));
    return {num(rate) + "% of " + num(base), rate * base / Rational(100), EightyCategory::Percentages, {}, 0};
}

EightyQuestion fractions(Random& rng)
{
    static const std::array<int, 5> denominators = {2, 4, 5, 8, 10};
    const int den = denominators[static_cast<std::size_t>(rng.uniformInt(0, 4))];
    int top = rng.uniformInt(1, den - 1);
    while (Rational(top, den).den() != den) // keep the fraction in lowest terms
        top = rng.uniformInt(1, den - 1);
    const Rational frac(top, den);
    const std::string fracText = std::to_string(top) + "/" + std::to_string(den);
    if (rng.chance(0.6)) {
        const Rational whole(den * rng.uniformInt(3, 30));
        return {fracText + " " + kTimes + " " + num(whole), frac * whole, EightyCategory::Fractions, {}, 0};
    }
    const Rational dec = Rational::fromScaled(rng.uniformInt(1, 9), 1);
    return {fracText + " + " + num(dec), frac + dec, EightyCategory::Fractions, {}, 0};
}

EightyQuestion multiStep(Random& rng)
{
    switch (rng.uniformInt(0, 2)) {
    case 0: {
        const int a = awkward(rng, 11, 30), b = rng.uniformInt(2, 9), c = awkward(rng, 11, 99);
        return {std::to_string(a) + " " + kTimes + " " + std::to_string(b) + " " + kMinus + " " + std::to_string(c),
                Rational(a) * Rational(b) - Rational(c), EightyCategory::MultiStep, {}, 0};
    }
    case 1: {
        const int a = awkward(rng, 11, 49), b = awkward(rng, 11, 49), c = rng.uniformInt(2, 6);
        return {"(" + std::to_string(a) + " + " + std::to_string(b) + ") " + kTimes + " " + std::to_string(c),
                (Rational(a) + Rational(b)) * Rational(c), EightyCategory::MultiStep, {}, 0};
    }
    default: {
        const int a = awkward(rng, 20, 99), b = rng.uniformInt(3, 9), c = rng.uniformInt(3, 12);
        return {std::to_string(a) + " " + kMinus + " " + std::to_string(b) + " " + kTimes + " " + std::to_string(c),
                Rational(a) - Rational(b) * Rational(c), EightyCategory::MultiStep, {}, 0};
    }
    }
}

EightyQuestion squares(Random& rng)
{
    switch (rng.uniformInt(0, 2)) {
    case 0: {
        const int n = awkward(rng, 11, 30);
        return {std::to_string(n) + "\xC2\xB2", Rational(n) * Rational(n), EightyCategory::Squares, {}, 0};
    }
    case 1: { // 1.5², 2.5², ... 9.5²
        const Rational x = Rational::fromScaled(10 * rng.uniformInt(1, 9) + 5, 1);
        return {num(x) + "\xC2\xB2", x * x, EightyCategory::Squares, {}, 0};
    }
    default: {
        const int places = rng.chance(0.5) ? 1 : 2;
        const Rational x = Rational::fromScaled(rng.uniformInt(2, 12), places);
        return {num(x) + "\xC2\xB2", x * x, EightyCategory::Squares, {}, 0};
    }
    }
}

// Four wrong answers that look plausible: off by a little in the last place, a slipped decimal point,
// swapped last digits, or the wrong sign.
void addChoices(Random& rng, EightyQuestion& q)
{
    const Rational a = q.answer;
    const int places = std::max(0, a.decimalPlaces());
    const Rational unit = Rational::fromScaled(1, places);
    std::vector<Rational> pool = {a + unit, a - unit, a + unit * Rational(2), a - unit * Rational(2),
                                  a + unit * Rational(10), a - unit * Rational(10), a + unit * Rational(5)};
    if (places == 0 && (a > Rational(100) || a < Rational(-100))) {
        pool.push_back(a + Rational(100));
        pool.push_back(a - Rational(100));
    }
    pool.push_back(a * Rational(10));
    pool.push_back(a / Rational(10));
    // Swap the last two digits: 4,182 -> 4,128.
    const std::string text = formatEightyNumber(a);
    std::string digits;
    for (char c : text)
        if (c >= '0' && c <= '9')
            digits += c;
    if (digits.size() >= 2 && digits[digits.size() - 1] != digits[digits.size() - 2]) {
        std::string swapped = text;
        const std::size_t last = swapped.find_last_of("0123456789");
        const std::size_t before = swapped.find_last_of("0123456789", last - 1);
        std::swap(swapped[last], swapped[before]);
        std::string plain = swapped;
        const std::size_t minus = plain.find(kMinus);
        if (minus != std::string::npos)
            plain.replace(minus, kMinus.size(), "-");
        if (auto v = Rational::parse(plain))
            pool.push_back(*v);
    }
    if (q.category == EightyCategory::MultiStep || q.category == EightyCategory::AddSubtract)
        pool.push_back(-a);

    rng.shuffle(pool.begin(), pool.end());
    std::vector<Rational> wrong;
    for (const Rational& r : pool) {
        if (r == a || std::find(wrong.begin(), wrong.end(), r) != wrong.end())
            continue;
        if (a >= Rational(0) && r < Rational(0) && q.category != EightyCategory::MultiStep && q.category != EightyCategory::AddSubtract)
            continue; // no negative choices where the answer can't be negative
        wrong.push_back(r);
        if (wrong.size() == 4)
            break;
    }
    for (int k = 3; wrong.size() < 4; ++k) // fallback, rarely needed
        if (std::find(wrong.begin(), wrong.end(), a + unit * Rational(k)) == wrong.end())
            wrong.push_back(a + unit * Rational(k));

    q.choices = wrong;
    q.correct = rng.uniformInt(0, 4);
    q.choices.insert(q.choices.begin() + q.correct, a);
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
    EightyQuestion q;
    switch (category) {
    case EightyCategory::Multiplication: q = multiplication(rng); break;
    case EightyCategory::Decimals: q = decimals(rng); break;
    case EightyCategory::Division: q = division(rng); break;
    case EightyCategory::AddSubtract: q = addSubtract(rng); break;
    case EightyCategory::Percentages: q = percentages(rng); break;
    case EightyCategory::Fractions: q = fractions(rng); break;
    case EightyCategory::MultiStep: q = multiStep(rng); break;
    case EightyCategory::Squares: q = squares(rng); break;
    }
    addChoices(rng, q);
    return q;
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
