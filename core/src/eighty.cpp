#include "quantcore/eighty.hpp"

#include <algorithm>
#include <array>
#include <set>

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

EightyQuestion make(const std::string& text, const Rational& answer, EightyCategory category, int variant)
{
    EightyQuestion q;
    q.text = text;
    q.answer = answer;
    q.category = category;
    q.variant = variant;
    return q;
}

std::string str(int n)
{
    return n < 0 ? kMinus + std::to_string(-n) : std::to_string(n);
}

// One whole-number factor of a product, e.g. "23 × 7".
std::string times(const std::string& a, const std::string& b)
{
    return a + " " + kTimes + " " + b;
}

EightyQuestion multiplication(Random& rng, int variant)
{
    const EightyCategory c = EightyCategory::Multiplication;
    switch (variant) {
    case 0: {
        const int a = awkward(rng, 12, 49);
        const int b = rng.uniformInt(3, 9);
        return make(times(str(a), str(b)), Rational(a) * Rational(b), c, variant);
    }
    case 1: {
        const int a = awkward(rng, 11, 25);
        const int b = awkward(rng, 11, 25);
        return make(times(str(a), str(b)), Rational(a) * Rational(b), c, variant);
    }
    case 2: { // three digits by one
        const int a = awkward(rng, 101, 999);
        const int b = rng.uniformInt(3, 9);
        return make(times(str(a), str(b)), Rational(a) * Rational(b), c, variant);
    }
    case 3: { // near 100: 97 × 46 = 4,600 − 3 × 46
        int a = rng.uniformInt(95, 104);
        if (a >= 100)
            ++a; // 95..105 without 100
        const int b = awkward(rng, 12, 99);
        return make(times(str(a), str(b)), Rational(a) * Rational(b), c, variant);
    }
    case 4: { // three factors
        const int a = rng.uniformInt(2, 9);
        const int b = rng.uniformInt(2, 9);
        const int d = awkward(rng, 11, 30);
        return make(times(times(str(a), str(b)), str(d)), Rational(a) * Rational(b) * Rational(d), c, variant);
    }
    case 5: { // by 25, 50 or 125: a quarter of a hundred, half a hundred, an eighth of a thousand
        static const std::vector<int> by = {25, 50, 125};
        const int k = rng.pick(by);
        const int a = awkward(rng, 12, 96);
        return make(times(str(a), str(k)), Rational(a) * Rational(k), c, variant);
    }
    default: { // two digits by a teen
        const int a = awkward(rng, 26, 99);
        const int b = awkward(rng, 11, 19);
        return make(times(str(a), str(b)), Rational(a) * Rational(b), c, variant);
    }
    }
}

EightyQuestion decimals(Random& rng, int variant)
{
    const EightyCategory c = EightyCategory::Decimals;
    switch (variant) {
    case 0: {
        const Rational a = Rational::fromScaled(awkward(rng, 11, 99), 1);
        const Rational b = rng.chance(0.5) ? Rational(rng.uniformInt(2, 9)) : Rational::fromScaled(rng.uniformInt(2, 9), 1);
        return make(times(num(a), num(b)), a * b, c, variant);
    }
    case 1: {
        const Rational a = Rational::fromScaled(awkward(rng, 101, 999), 2);
        const Rational b(rng.uniformInt(3, 9));
        return make(times(num(a), num(b)), a * b, c, variant);
    }
    case 2: {
        const Rational a = Rational::fromScaled(awkward(rng, 11, 99), 1);
        const Rational b = Rational::fromScaled(awkward(rng, 11, 49), 1);
        return make(times(num(a), num(b)), a * b, c, variant);
    }
    case 3: {
        const Rational a(awkward(rng, 12, 99));
        const Rational b = Rational::fromScaled(rng.uniformInt(1, 9), 2);
        return make(times(num(a), num(b)), a * b, c, variant);
    }
    case 4: {
        const Rational a = Rational::fromScaled(awkward(rng, 101, 999), 1);
        const Rational b = Rational::fromScaled(rng.uniformInt(2, 9), 1);
        return make(times(num(a), num(b)), a * b, c, variant);
    }
    default: { // a quarter or three quarters of x.y
        const Rational a = rng.chance(0.5) ? Rational(1, 4) : Rational(3, 4);
        const Rational b = Rational::fromScaled(awkward(rng, 11, 99), 1);
        return make(times(num(a), num(b)), a * b, c, variant);
    }
    }
}

EightyQuestion division(Random& rng, int variant)
{
    const EightyCategory c = EightyCategory::Division;
    const auto divide = [&](const Rational& n, const Rational& d) {
        return make(num(n) + " " + kDivide + " " + num(d), n / d, c, variant);
    };
    switch (variant) {
    case 0: {
        const int quotient = awkward(rng, 12, 99);
        const int divisor = rng.uniformInt(2, 12);
        const int shift = rng.chance(0.6) ? 0 : 1;
        return divide(Rational::fromScaled(static_cast<long long>(quotient) * divisor, shift), Rational(divisor));
    }
    case 1: { // dividing by 0.5, 0.25, 0.2 or 0.4: multiply instead
        static const std::vector<Rational> by = {Rational(1, 2), Rational(1, 4), Rational(1, 5), Rational(2, 5)};
        const int quotient = awkward(rng, 12, 99);
        const Rational d = rng.pick(by);
        return divide(Rational(quotient) * d, d);
    }
    case 2: { // by a number in the teens or low twenties
        const int quotient = awkward(rng, 12, 99);
        const int d = rng.uniformInt(13, 25);
        return divide(Rational(quotient) * Rational(d), Rational(d));
    }
    case 3: { // by a one-place decimal
        const int quotient = awkward(rng, 12, 99);
        const Rational d = Rational::fromScaled(rng.uniformInt(2, 9), 1);
        return divide(Rational(quotient) * d, d);
    }
    case 4: { // a whole number by 4, 8, 16, 20, 25, 40, 50 or 125: the answer is a decimal
        static const std::vector<int> by = {4, 8, 16, 20, 25, 40, 50, 125};
        for (;;) {
            const int d = rng.pick(by);
            const int n = awkward(rng, 11, 999);
            const Rational answer = Rational(n) / Rational(d);
            if (!answer.isInteger() && answer.decimalPlaces() <= 4)
                return divide(Rational(n), Rational(d));
        }
    }
    default: { // by 1.5, 2.5, 0.75 or 0.125
        static const std::vector<Rational> by = {Rational(3, 2), Rational(5, 2), Rational(3, 4), Rational(1, 8)};
        const int quotient = awkward(rng, 12, 99);
        const Rational d = rng.pick(by);
        return divide(Rational(quotient) * d, d);
    }
    }
}

EightyQuestion addSubtract(Random& rng, int variant)
{
    const EightyCategory c = EightyCategory::AddSubtract;
    switch (variant) {
    case 0: {
        const int places = rng.uniformInt(1, 2);
        const Rational a = Rational::fromScaled(rng.uniformInt(places == 1 ? 101 : 1001, 9999), places);
        const int bPlaces = rng.uniformInt(1, places);
        const Rational b = Rational::fromScaled(rng.uniformInt(places == 1 ? 101 : 1001, 9999), bPlaces);
        if (rng.chance(0.5))
            return make(num(a) + " " + kMinus + " " + num(b), a - b, c, variant);
        return make(num(a) + " + " + num(b), a + b, c, variant);
    }
    case 1: { // a + b − c, whole numbers
        const int a = rng.uniformInt(101, 999);
        const int b = rng.uniformInt(101, 999);
        const int d = rng.uniformInt(101, 999);
        return make(str(a) + " + " + str(b) + " " + kMinus + " " + str(d), Rational(a) + Rational(b) - Rational(d), c, variant);
    }
    case 2: { // the complement to 10, 100 or 1,000
        static const std::vector<int> bases = {10, 100, 1000};
        const int base = rng.pick(bases);
        const Rational x = Rational::fromScaled(rng.uniformLong(101, 100LL * base - 1), 2);
        return make(str(base) + " " + kMinus + " " + num(x), Rational(base) - x, c, variant);
    }
    case 3: { // a − b − c, one decimal place
        const Rational a = Rational::fromScaled(rng.uniformInt(101, 999), 1);
        const Rational b = Rational::fromScaled(rng.uniformInt(101, 999), 1);
        const Rational d = Rational::fromScaled(rng.uniformInt(101, 999), 1);
        return make(num(a) + " " + kMinus + " " + num(b) + " " + kMinus + " " + num(d), a - b - d, c, variant);
    }
    default: { // four two-digit numbers, sometimes one taken away
        int terms[4] = {};
        for (int& t : terms)
            t = awkward(rng, 11, 99);
        int minusAt = 0; // 0: all added
        if (rng.chance(0.3))
            minusAt = rng.uniformInt(1, 3);
        std::string text = str(terms[0]);
        Rational answer(terms[0]);
        for (int i = 1; i < 4; ++i) {
            const bool minus = i == minusAt;
            text += minus ? " " + kMinus + " " : " + ";
            text += str(terms[i]);
            answer = minus ? answer - Rational(terms[i]) : answer + Rational(terms[i]);
        }
        return make(text, answer, c, variant);
    }
    }
}

EightyQuestion percentages(Random& rng, int variant)
{
    const EightyCategory c = EightyCategory::Percentages;
    static const std::vector<Rational> rates = {
        Rational(5), Rational(10), Rational(15), Rational(20), Rational(25), Rational(30), Rational(40),
        Rational(60), Rational(75), Rational(125, 10), Rational(150), Rational(35), Rational(45),
    };
    switch (variant) {
    case 0: {
        const Rational rate = rng.pick(rates);
        const Rational base(4 * rng.uniformInt(5, 200));
        return make(num(rate) + "% of " + num(base), rate * base / Rational(100), c, variant);
    }
    case 1: { // increased or decreased by a percentage
        const Rational rate = rng.pick(rates);
        const Rational base(4 * rng.uniformInt(5, 200));
        const bool up = rng.chance(0.5) || rate >= Rational(100);
        if (up)
            return make(num(base) + " increased by " + num(rate) + "%", base * (Rational(100) + rate) / Rational(100), c, variant);
        return make(num(base) + " decreased by " + num(rate) + "%", base * (Rational(100) - rate) / Rational(100), c, variant);
    }
    case 2: { // what percentage one number is of another
        const Rational rate = rng.pick(rates);
        const Rational base(4 * rng.uniformInt(5, 200));
        const Rational part = rate * base / Rational(100);
        return make(num(part) + " is what % of " + num(base) + "?", rate, c, variant);
    }
    case 3: { // the whole from a part
        const Rational rate = rng.pick(rates);
        const Rational base(4 * rng.uniformInt(5, 200));
        const Rational part = rate * base / Rational(100);
        return make(num(rate) + "% of what is " + num(part) + "?", base, c, variant);
    }
    case 4: { // a simple rate of a decimal
        static const std::vector<int> simple = {5, 10, 20, 25, 50};
        const int rate = rng.pick(simple);
        const Rational x = Rational::fromScaled(awkward(rng, 101, 999), 1);
        return make(str(rate) + "% of " + num(x), Rational(rate) * x / Rational(100), c, variant);
    }
    default: { // a percentage of a percentage
        static const std::vector<int> simple = {5, 10, 20, 25, 40, 50};
        const int r1 = rng.pick(simple);
        const int r2 = rng.pick(simple);
        const int base = 20 * rng.uniformInt(5, 50);
        return make(str(r1) + "% of " + str(r2) + "% of " + str(base),
                    Rational(r1) * Rational(r2) * Rational(base) / Rational(10000), c, variant);
    }
    }
}

// A fraction in lowest terms with a denominator of 2, 4, 5, 8, 10 or 20.
Rational drawFraction(Random& rng)
{
    static const std::array<int, 6> denominators = {2, 4, 5, 8, 10, 20};
    const int den = denominators[static_cast<std::size_t>(rng.uniformInt(0, 5))];
    int top = rng.uniformInt(1, den - 1);
    while (Rational(top, den).den() != den) // keep the fraction in lowest terms
        top = rng.uniformInt(1, den - 1);
    return Rational(top, den);
}

std::string fractionText(const Rational& f)
{
    return std::to_string(f.num()) + "/" + std::to_string(f.den());
}

EightyQuestion fractions(Random& rng, int variant)
{
    const EightyCategory c = EightyCategory::Fractions;
    switch (variant) {
    case 0: {
        const Rational frac = drawFraction(rng);
        const Rational whole(frac.den() * rng.uniformInt(3, 30));
        return make(times(fractionText(frac), num(whole)), frac * whole, c, variant);
    }
    case 1: {
        const Rational frac = drawFraction(rng);
        const Rational dec = Rational::fromScaled(rng.uniformInt(1, 9), 1);
        return make(fractionText(frac) + " + " + num(dec), frac + dec, c, variant);
    }
    case 2: {
        const Rational a = drawFraction(rng);
        const Rational b = drawFraction(rng);
        return make(fractionText(a) + " + " + fractionText(b), a + b, c, variant);
    }
    case 3: {
        for (;;) {
            const Rational a = drawFraction(rng);
            const Rational b = drawFraction(rng);
            if (a > b)
                return make(fractionText(a) + " " + kMinus + " " + fractionText(b), a - b, c, variant);
        }
    }
    case 4: {
        for (;;) {
            const Rational a = drawFraction(rng);
            const Rational b = drawFraction(rng);
            if ((a * b).decimalPlaces() <= 4)
                return make(times(fractionText(a), fractionText(b)), a * b, c, variant);
        }
    }
    case 5: { // a fraction as a decimal
        static const std::vector<int> dens = {8, 16, 20, 25, 40, 125};
        const int d = rng.pick(dens);
        int n = rng.uniformInt(1, 3 * d - 1);
        while (Rational(n, d).den() != d)
            n = rng.uniformInt(1, 3 * d - 1);
        return make(std::to_string(n) + "/" + std::to_string(d) + " as a decimal", Rational(n, d), c, variant);
    }
    default: { // a whole number divided by a fraction
        const Rational frac = drawFraction(rng);
        const long long whole = frac.num() * rng.uniformInt(3, 30);
        return make(num(Rational(whole)) + " " + kDivide + " " + fractionText(frac), Rational(whole) / frac, c, variant);
    }
    }
}

EightyQuestion multiStep(Random& rng, int variant)
{
    const EightyCategory c = EightyCategory::MultiStep;
    switch (variant) {
    case 0: {
        const int a = awkward(rng, 11, 30);
        const int b = rng.uniformInt(2, 9);
        const int d = awkward(rng, 11, 99);
        return make(times(str(a), str(b)) + " " + kMinus + " " + str(d), Rational(a) * Rational(b) - Rational(d), c, variant);
    }
    case 1: {
        const int a = awkward(rng, 11, 49);
        const int b = awkward(rng, 11, 49);
        const int d = rng.uniformInt(2, 6);
        return make(times("(" + str(a) + " + " + str(b) + ")", str(d)), (Rational(a) + Rational(b)) * Rational(d), c, variant);
    }
    case 2: {
        const int a = awkward(rng, 20, 99);
        const int b = rng.uniformInt(3, 9);
        const int d = rng.uniformInt(3, 12);
        return make(str(a) + " " + kMinus + " " + times(str(b), str(d)), Rational(a) - Rational(b) * Rational(d), c, variant);
    }
    case 3:
    case 6: { // a × b + c × d, or a × b − c × d
        const int a = awkward(rng, 11, 49);
        const int b = rng.uniformInt(2, 9);
        const int d = awkward(rng, 11, 49);
        const int e = rng.uniformInt(2, 9);
        const bool plus = variant == 3;
        const Rational answer = plus ? Rational(a) * Rational(b) + Rational(d) * Rational(e)
                                     : Rational(a) * Rational(b) - Rational(d) * Rational(e);
        return make(times(str(a), str(b)) + (plus ? " + " : " " + kMinus + " ") + times(str(d), str(e)), answer, c, variant);
    }
    case 4: { // (a − b) × c
        const int a = awkward(rng, 11, 99);
        const int b = awkward(rng, 11, 99);
        const int d = rng.uniformInt(2, 9);
        return make(times("(" + str(a) + " " + kMinus + " " + str(b) + ")", str(d)), (Rational(a) - Rational(b)) * Rational(d), c, variant);
    }
    default: { // n ÷ b + c
        const int b = rng.uniformInt(2, 12);
        const int q = awkward(rng, 11, 40);
        const int d = awkward(rng, 11, 99);
        const int n = b * q;
        return make(str(n) + " " + kDivide + " " + str(b) + " + " + str(d), Rational(q) + Rational(d), c, variant);
    }
    }
}

EightyQuestion squares(Random& rng, int variant)
{
    const EightyCategory c = EightyCategory::Squares;
    const std::string sq = "\xC2\xB2";
    switch (variant) {
    case 0: {
        const int n = awkward(rng, 11, 30);
        return make(str(n) + sq, Rational(n) * Rational(n), c, variant);
    }
    case 1: { // 1.5², 2.5², ... 9.5²
        const Rational x = Rational::fromScaled(10 * rng.uniformInt(1, 9) + 5, 1);
        return make(num(x) + sq, x * x, c, variant);
    }
    case 2: {
        const int places = rng.chance(0.5) ? 1 : 2;
        const Rational x = Rational::fromScaled(rng.uniformInt(2, 12), places);
        return make(num(x) + sq, x * x, c, variant);
    }
    case 3: { // cubes
        const int n = rng.uniformInt(2, 15);
        return make(str(n) + "\xC2\xB3", Rational(n) * Rational(n) * Rational(n), c, variant);
    }
    case 4: { // square roots of perfect squares
        const int k = rng.uniformInt(11, 35);
        return make("\xE2\x88\x9A" + str(k * k), Rational(k), c, variant);
    }
    case 5: { // a difference of two squares: (a − b)(a + b)
        const int a = awkward(rng, 21, 99);
        const int gap = rng.uniformInt(1, 9);
        const int b = a - gap;
        return make(str(a) + sq + " " + kMinus + " " + str(b) + sq, Rational(a) * Rational(a) - Rational(b) * Rational(b), c, variant);
    }
    default: { // ending in 5, or just over 100
        const int n = rng.chance(0.5) ? 10 * rng.uniformInt(1, 9) + 5 : rng.uniformInt(101, 109);
        return make(str(n) + sq, Rational(n) * Rational(n), c, variant);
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

int eightyVariantCount(EightyCategory category)
{
    switch (category) {
    case EightyCategory::Multiplication: return 7;
    case EightyCategory::Decimals: return 6;
    case EightyCategory::Division: return 6;
    case EightyCategory::AddSubtract: return 5;
    case EightyCategory::Percentages: return 6;
    case EightyCategory::Fractions: return 7;
    case EightyCategory::MultiStep: return 7;
    case EightyCategory::Squares: return 7;
    }
    return 1;
}

EightyQuestion generateEightyQuestion(Random& rng, EightyCategory category)
{
    const int variant = rng.uniformInt(0, eightyVariantCount(category) - 1);
    return generateEightyQuestion(rng, category, variant);
}

EightyQuestion generateEightyQuestion(Random& rng, EightyCategory category, int variant)
{
    EightyQuestion q;
    switch (category) {
    case EightyCategory::Multiplication: q = multiplication(rng, variant); break;
    case EightyCategory::Decimals: q = decimals(rng, variant); break;
    case EightyCategory::Division: q = division(rng, variant); break;
    case EightyCategory::AddSubtract: q = addSubtract(rng, variant); break;
    case EightyCategory::Percentages: q = percentages(rng, variant); break;
    case EightyCategory::Fractions: q = fractions(rng, variant); break;
    case EightyCategory::MultiStep: q = multiStep(rng, variant); break;
    case EightyCategory::Squares: q = squares(rng, variant); break;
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
    // Per category, the templates in turns: a shuffled cycle of ten slots, so each template comes up at
    // most ceil(10 / templates) times among the category's ten questions.
    std::vector<std::vector<int>> cycles(kEightyCategoryCount);
    std::vector<std::size_t> used(kEightyCategoryCount, 0);
    for (int c = 0; c < kEightyCategoryCount; ++c) {
        const int k = eightyVariantCount(static_cast<EightyCategory>(c));
        std::vector<int>& cycle = cycles[static_cast<std::size_t>(c)];
        for (int i = 0; i < 10; ++i)
            cycle.push_back(i % k);
        rng.shuffle(cycle.begin(), cycle.end());
    }
    std::vector<EightyQuestion> paper;
    std::set<std::string> texts;
    for (EightyCategory c : plan) {
        const std::size_t ci = static_cast<std::size_t>(c);
        const std::vector<int>& cycle = cycles[ci];
        const int variant = cycle[used[ci] % cycle.size()];
        ++used[ci];
        EightyQuestion q = generateEightyQuestion(rng, c, variant);
        for (int tries = 0; tries < 20 && texts.count(q.text) > 0; ++tries)
            q = generateEightyQuestion(rng, c, variant);
        texts.insert(q.text);
        paper.push_back(q);
    }
    return paper;
}

} // namespace qp
