#include "quantcore/fermi.hpp"

#include "quantcore/probability.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace qp {

namespace {

const std::string kTimes = "\xC3\x97";  // ×
const std::string kAbout = "\xE2\x89\x88"; // ≈
const std::string kRoot = "\xE2\x88\x9A";  // √
const std::string kCube = "\xE2\x88\x9B";  // ∛
const std::string kDivide = "\xC3\xB7";    // ÷
const std::string kMinus = "\xE2\x88\x92"; // −

struct Fact {
    const char* category;
    const char* prompt;
    const char* unit;
    double truth;
    const char* note;
};

// The fact bank. Fixed: questions are only ever drawn from these.
const Fact kFacts[] = {
    {"Earth & space", "Mean distance from the Earth to the Moon", "km", 384400, "About 30 Earth diameters"},
    {"Earth & space", "Mean distance from the Earth to the Sun, 1 astronomical unit", "km", 149600000, "149.6 million km"},
    {"Earth & space", "Speed of light in a vacuum", "km per second", 299792, "299,792,458 m/s exactly"},
    {"Earth & space", "Time for sunlight to reach the Earth", "seconds", 499, "1 AU \xC3\xB7 c \xE2\x89\x88 8 min 19 s"},
    {"Earth & space", "Earth's circumference at the equator", "km", 40075,
     "The metre was once defined as 1/10,000,000 of pole-to-equator"},
    {"Earth & space", "Earth's mean radius", "km", 6371, ""},
    {"Earth & space", "Mean diameter of the Moon", "km", 3474, "About 27% of Earth's"},
    {"Earth & space", "Earth's average orbital speed around the Sun", "km per second", 29.8,
     "2\xCF\x80 \xC3\x97 1 AU \xC3\xB7 1 year"},
    {"Earth & space", "One light-year", "km", 9461000000000,
     "c \xC3\x97 seconds in a year \xE2\x89\x88 3\xC3\x97" "10^5 \xC3\x97 3.16\xC3\x97" "10^7"},
    {"Earth & space", "Diameter of the Sun as a multiple of Earth's", "times", 109, ""},
    {"Earth & space", "Mass of the Earth as a multiple of the Moon's", "times", 81.3, ""},
    {"Earth & space", "Time for Jupiter to orbit the Sun", "Earth years", 11.86, ""},
    {"Earth & space", "Synodic month, new moon to new moon", "days", 29.53, ""},
    {"Earth & space", "Tilt of Earth's axis", "degrees", 23.44, ""},
    {"Science", "Speed of sound in dry air at 20 \xC2\xB0" "C", "metres per second", 343, "About 1 km in 3 s"},
    {"Science", "Standard gravity at Earth's surface", "m/s\xC2\xB2", 9.80665, "Usually rounded to 9.81"},
    {"Science", "Chemical elements in the periodic table (named as of 2016)", "elements", 118, ""},
    {"Science", "Atomic number of gold", "protons", 79, ""},
    {"Science", "Density of gold", "grams per cubic centimetre", 19.32, "About 19\xC3\x97 water"},
    {"Science", "Melting point of pure iron", "\xC2\xB0" "C", 1538, ""},
    {"Science", "Boiling point of water at 1 atmosphere", "kelvin", 373.15, "100 \xC2\xB0" "C + 273.15"},
    {"Human body", "Bones in an adult human skeleton", "bones", 206, ""},
    {"Human body", "Teeth in a full adult set, including wisdom teeth", "teeth", 32, ""},
    {"Human body", "Chromosomes in a typical human body cell", "chromosomes", 46, "23 pairs"},
    {"Places & records", "Height of Mount Everest, 2020 survey", "metres", 8849, ""},
    {"Places & records", "Official height of the Burj Khalifa", "metres", 828, ""},
    {"Places & records", "Floors in the Empire State Building", "floors", 102, ""},
    {"Places & records", "Length of the Channel Tunnel", "km", 50.45, ""},
    {"Places & records", "Length of a marathon", "km", 42.195, "26.2 miles"},
    {"Places & records", "Keys on a standard modern piano", "keys", 88, ""},
    {"Places & records", "Member states of the United Nations (since 2011)", "states", 193, ""},
    {"Places & records", "US resident population in the 2020 census", "people", 331449281, ""},
    {"Markets", "Trading days in a year, the usual volatility convention", "days", 252, "\xE2\x88\x9A" "252 \xE2\x89\x88 15.9"},
    {"Markets", "Minutes in the regular NYSE session, 9:30 to 16:00 ET", "minutes", 390, "6.5 hours"},
    {"Markets & misc", "Coloured stickers on a standard 3\xC3\x97" "3\xC3\x97" "3 Rubik's cube", "stickers", 54, "6 faces \xC3\x97 9"},
    {"Markets & misc", "Mass of a US 5-cent coin, the nickel", "grams", 5.0, ""},
};

// "2³⁷"
std::string superscript(int n)
{
    static const char* digits[] = {"\xE2\x81\xB0", "\xC2\xB9", "\xC2\xB2", "\xC2\xB3", "\xE2\x81\xB4",
                                   "\xE2\x81\xB5", "\xE2\x81\xB6", "\xE2\x81\xB7", "\xE2\x81\xB8", "\xE2\x81\xB9"};
    std::string text;
    for (char c : std::to_string(n))
        text += digits[c - '0'];
    return text;
}

// Fixed decimals without the C locale's help.
std::string fixed(double v, int decimals)
{
    long long unit = 1;
    for (int i = 0; i < decimals; ++i)
        unit *= 10;
    const long long scaled = std::llround(std::abs(v) * static_cast<double>(unit));
    std::string text = std::to_string(scaled / unit);
    if (decimals > 0) {
        const std::string frac = std::to_string(scaled % unit);
        text += "." + std::string(static_cast<std::size_t>(decimals) - frac.size(), '0') + frac;
    }
    return (v < 0 && scaled != 0 ? kMinus : std::string()) + text;
}

std::string commas(long long v)
{
    std::string digits = std::to_string(std::llabs(v));
    for (int i = static_cast<int>(digits.size()) - 3; i > 0; i -= 3)
        digits.insert(static_cast<std::size_t>(i), ",");
    return (v < 0 ? kMinus : std::string()) + digits;
}

std::string full(double v)
{
    return formatFull(v);
}

// "an 8-digit", "an 11-digit", "a 7-digit"
std::string article(int n)
{
    return n == 8 || n == 11 || n == 18 ? "an" : "a";
}

FermiQuestion make(std::string category, std::string prompt, std::string unit, double truth, std::string explanation, int tier)
{
    FermiQuestion q;
    q.category = std::move(category);
    q.prompt = std::move(prompt);
    q.unit = std::move(unit);
    q.truth = truth;
    q.explanation = std::move(explanation);
    q.computed = true;
    q.tier = tier;
    return q;
}

constexpr int kKinds[3] = {10, 11, 12}; // computed kinds per tier

// "1.2M" style rounding to two significant figures, for a rough first estimate.
double twoFigures(double v)
{
    if (v <= 0)
        return v;
    double scale = 1;
    while (v / scale >= 100)
        scale *= 10;
    return std::round(v / scale) * scale;
}

// Letters of a word and how often each appears, for the multinomial.
double arrangements(const std::string& word, std::string* counts)
{
    int n[26] = {};
    for (char c : word)
        if (c >= 'A' && c <= 'Z')
            ++n[c - 'A'];
    double t = fermiFactorial(static_cast<int>(word.size()));
    std::string text;
    for (int i = 0; i < 26; ++i) {
        t /= fermiFactorial(n[i]);
        if (n[i] > 1)
            text += (text.empty() ? "" : ", ") + std::string(1, static_cast<char>('A' + i)) + " " + kTimes + std::to_string(n[i]);
    }
    if (counts)
        *counts = text;
    return t;
}

FermiQuestion computed(Random& rng, int tier, int kind)
{
    if (tier <= 1) {
        switch (kind) {
        case 0: {
            const int n = rng.uniformInt(2, 30);
            return make("Time", "Seconds in " + std::to_string(n) + " days", "seconds", 86400.0 * n,
                        "A day has 86,400 seconds (about 10\xE2\x81\xB5), so " + std::to_string(n) + " " + kTimes + " 86,400 = "
                            + full(86400.0 * n) + ".",
                        1);
        }
        case 1: {
            const int n = rng.uniformInt(2, 52);
            return make("Time", "Minutes in " + std::to_string(n) + " weeks", "minutes", 10080.0 * n,
                        "A week has 60 " + kTimes + " 24 " + kTimes + " 7 = 10,080 minutes (about 10\xE2\x81\xB4), so "
                            + std::to_string(n) + " " + kTimes + " 10,080 = " + full(10080.0 * n) + ".",
                        1);
        }
        case 2: {
            const int n = rng.uniformInt(2, 50);
            return make("Time", "Hours in " + std::to_string(n) + " years of 365 days", "hours", 8760.0 * n,
                        "A year has 24 " + kTimes + " 365 = 8,760 hours (about 10\xE2\x81\xB4), so " + std::to_string(n) + " "
                            + kTimes + " 8,760 = " + full(8760.0 * n) + ".",
                        1);
        }
        case 3: {
            const int a = rng.uniformInt(11, 99), b = rng.uniformInt(11, 99), c = rng.uniformInt(11, 99);
            const double t = static_cast<double>(a) * b * c;
            const auto round1 = [](int v) {
                const int tens = static_cast<int>(std::lround(v / 10.0));
                return tens * 10;
            };
            const double rough = static_cast<double>(round1(a)) * round1(b) * round1(c);
            return make("Products", std::to_string(a) + " " + kTimes + " " + std::to_string(b) + " " + kTimes + " " + std::to_string(c),
                        "", t,
                        "Round each to the nearest ten: " + std::to_string(round1(a)) + " " + kTimes + " " + std::to_string(round1(b)) + " "
                            + kTimes + " " + std::to_string(round1(c)) + " = " + full(rough) + ". Exactly " + std::to_string(a) + " "
                            + kTimes + " " + std::to_string(b) + " = " + full(static_cast<double>(a) * b) + ", " + kTimes + " "
                            + std::to_string(c) + " = " + full(t) + ".",
                        1);
        }
        case 4: {
            const int n = rng.uniformInt(16, 40);
            const int q = n / 10, r = n % 10;
            const double t = std::ldexp(1.0, n);
            const std::string split = r == 0 ? "(2\xC2\xB9\xE2\x81\xB0)" + superscript(q) + " " + kAbout + " 10" + superscript(3 * q)
                                             : "2" + superscript(r) + " " + kTimes + " 2" + superscript(10 * q) + " " + kAbout + " "
                                                   + std::to_string(1 << r) + " " + kTimes + " 10" + superscript(3 * q);
            return make("Powers & roots", "2" + superscript(n), "", t,
                        "2\xC2\xB9\xE2\x81\xB0 = 1,024 " + kAbout + " 1,000, so 2" + superscript(n) + " = " + split + ". Exactly "
                            + full(t) + " (each 1,024 adds 2.4%).",
                        1);
        }
        case 5: {
            const int n = rng.uniformInt(2, 40);
            const double t = 31536000.0 * n;
            return make("Time", "Seconds in " + std::to_string(n) + " years of 365 days", "seconds", t,
                        "A year of 365 days has 31,536,000 seconds (about Ï " + kTimes + " 10â·), so " + std::to_string(n) + " "
                            + kTimes + " 31,536,000 = " + full(t) + ".",
                        1);
        }
        case 6: {
            const int days = rng.uniformInt(2, 30);
            const int rate = rng.uniformInt(60, 80);
            const double t = rate * 1440.0 * days;
            return make("Time", "Heartbeats in " + std::to_string(days) + " days at " + std::to_string(rate) + " beats a minute", "beats", t,
                        "A day has 1,440 minutes: " + std::to_string(rate) + " " + kTimes + " 1,440 " + kTimes + " " + std::to_string(days) + " = "
                            + full(t) + ".",
                        1);
        }
        case 7: {
            int a = rng.uniformInt(101, 999);
            while (a % 10 == 0)
                a = rng.uniformInt(101, 999);
            int b = rng.uniformInt(101, 999);
            while (b % 10 == 0)
                b = rng.uniformInt(101, 999);
            const double t = static_cast<double>(a) * b;
            const double ra = twoFigures(a), rb = twoFigures(b);
            return make("Products", std::to_string(a) + " " + kTimes + " " + std::to_string(b), "", t,
                        "To two figures: " + full(ra) + " " + kTimes + " " + full(rb) + " = " + full(ra * rb) + ". Exactly " + full(t) + ".", 1);
        }
        case 8: {
            const int n = rng.uniformInt(13, 97);
            const double t = 1e6 / n;
            return make("Products", "1,000,000 " + kDivide + " " + std::to_string(n), "", t,
                        "1,000,000 " + kDivide + " " + std::to_string(n) + ": 1,000,000 " + kDivide + " " + full(twoFigures(n)) + " " + kAbout + " "
                            + full(std::round(1e6 / twoFigures(n))) + ". Exactly " + full(t) + ".",
                        1);
        }
        default: {
            const int km = rng.uniformInt(2, 42);
            const double t = km * 1000.0 / 0.75;
            return make("Time", "Steps to walk " + std::to_string(km) + " km at 0.75 m a step", "steps", t,
                        "1,000 " + kDivide + " 0.75 " + kAbout + " 1,333 steps a kilometre, so " + std::to_string(km) + " " + kTimes + " 1,333 "
                            + kAbout + " " + full(t) + ".",
                        1);
        }
        }
    }
    if (tier == 2) {
        switch (kind) {
        case 0: {
            const int n = rng.uniformInt(8, 16);
            return make("Counting", std::to_string(n) + "!", "", fermiFactorial(n),
                        "Anchor: 10! = 3,628,800 " + kAbout + " 3.6 million; each step multiplies by the next number. "
                            + std::to_string(n) + "! = " + full(fermiFactorial(n)) + ".",
                        2);
        }
        case 1: {
            struct Pick {
                int n, k;
                const char* what;
            };
            static const std::vector<Pick> picks = {
                {52, 5, "Five-card poker hands from a 52-card deck"}, {52, 2, "Two-card starting hands from a 52-card deck"},
                {52, 3, "Three-card hands from a 52-card deck"},      {49, 6, "Lottery tickets choosing 6 numbers from 49"},
                {40, 20, "Ways to choose 20 of 40 people"},           {30, 15, "Ways to choose 15 of 30 people"},
                {20, 10, "Ways to choose 10 of 20 people"},           {100, 3, "Ways to choose 3 of 100 people"},
                {36, 6, "Ways to choose 6 numbers from 36"},
            };
            const Pick& p = rng.pick(picks);
            const double t = fermiChoose(p.n, p.k);
            std::string top;
            for (int i = 0; i < std::min(p.k, 3); ++i)
                top += (i ? " " + kTimes + " " : "") + std::to_string(p.n - i);
            if (p.k > 3)
                top += " " + kTimes + " \xE2\x80\xA6";
            return make("Counting", std::string(p.what) + ", C(" + std::to_string(p.n) + ", " + std::to_string(p.k) + ")", "ways", t,
                        "C(n, k) = n " + kTimes + " (n " + kMinus + " 1) " + kTimes + " \xE2\x80\xA6 " + kDivide + " k!: " + top + " "
                            + kDivide + " " + std::to_string(p.k) + "! = " + full(t) + ".",
                        2);
        }
        case 2: {
            const int n = rng.uniformInt(10, 29); // 3^29 is just under 10^14
            const double t = std::pow(3.0, n);
            return make("Powers & roots", "3" + superscript(n), "", t,
                        "log\xE2\x82\x81\xE2\x82\x80 3 " + kAbout + " 0.477, so 3" + superscript(n) + " " + kAbout + " 10 to the "
                            + fixed(0.4771 * n, 2) + " (3\xE2\x81\xB5 = 243, 3\xC2\xB9\xE2\x81\xB0 " + kAbout + " 59,000). Exactly "
                            + full(t) + ".",
                        2);
        }
        case 3: {
            const int n = rng.uniformInt(5, 16); // 7^16 is just under 10^14
            const double t = std::pow(7.0, n);
            return make("Powers & roots", "7" + superscript(n), "", t,
                        "7\xC2\xB2 = 49 " + kAbout + " 50, or log\xE2\x82\x81\xE2\x82\x80 7 " + kAbout + " 0.845, so 7" + superscript(n)
                            + " " + kAbout + " 10 to the " + fixed(0.8451 * n, 2) + ". Exactly " + full(t) + ".",
                        2);
        }
        case 4: {
            const int digits = rng.uniformInt(6, 10);
            const long long lo = static_cast<long long>(std::pow(10.0, digits - 1));
            const long long n = rng.uniformLong(lo, lo * 10 - 1);
            const double t = std::sqrt(static_cast<double>(n));
            return make("Powers & roots", kRoot + commas(n), "", t,
                        "Pair the digits from the right: " + article(digits) + " " + std::to_string(digits) + "-digit number has a square root with "
                            + std::to_string((digits + 1) / 2) + " digits before the point. " + kRoot + commas(n) + " " + kAbout + " "
                            + full(t) + ".",
                        2);
        }
        case 5: {
            const int digits = rng.uniformInt(7, 12);
            const long long lo = static_cast<long long>(std::pow(10.0, digits - 1));
            const long long n = rng.uniformLong(lo, lo * 10 - 1);
            const double t = std::cbrt(static_cast<double>(n));
            return make("Powers & roots", kCube + commas(n), "", t,
                        "Group the digits in threes from the right: " + article(digits) + " " + std::to_string(digits) + "-digit number has a cube root with "
                            + std::to_string((digits + 2) / 3) + " digits before the point. " + kCube + commas(n) + " " + kAbout + " "
                            + full(t) + ".",
                        2);
        }
        case 6: {
            const int n = rng.uniformInt(8, 40);
            const double t = static_cast<double>(n) * (n - 1) * (n - 2);
            return make("Counting", "Ways to award gold, silver and bronze among " + std::to_string(n) + " runners", "ways", t,
                        std::to_string(n) + " for gold, " + std::to_string(n - 1) + " for silver, " + std::to_string(n - 2) + " for bronze: "
                            + full(t) + ".",
                        2);
        }
        case 7: {
            static const std::vector<std::string> words = {"MISSISSIPPI", "BANANA", "STATISTICS", "BOOKKEEPER", "PEPPER",
                                                           "ARRANGEMENT", "COMMITTEE", "PROBABILITY"};
            const std::string& word = rng.pick(words);
            std::string counts;
            const double t = arrangements(word, &counts);
            return make("Counting", "Different arrangements of the letters of " + word, "arrangements", t,
                        std::to_string(word.size()) + "! divided by the factorial of each repeat (" + counts + "): " + full(t) + ".", 2);
        }
        case 8: {
            const int a = rng.uniformInt(5, 15);
            const int b = rng.uniformInt(5, 15);
            const double t = fermiChoose(a + b, a);
            return make("Counting", "Shortest paths along the lines of a " + std::to_string(a) + " " + kTimes + " " + std::to_string(b)
                                        + " grid, corner to opposite corner", "paths", t,
                        "Every path is " + std::to_string(a + b) + " steps, " + std::to_string(a) + " of them across: C(" + std::to_string(a + b) + ", "
                            + std::to_string(a) + ") = " + full(t) + ".",
                        2);
        }
        case 9: {
            static const std::vector<int> bases = {5, 6, 11, 12};
            static const std::vector<int> highest = {20, 17, 13, 12}; // largest power below 10^14
            const int i = rng.uniformInt(0, 3);
            const int base = bases[static_cast<std::size_t>(i)];
            const int n = rng.uniformInt(5, highest[static_cast<std::size_t>(i)]);
            double t = 1;
            for (int k = 0; k < n; ++k)
                t *= base;
            static const char* const logs[] = {"0.699", "0.778", "1.041", "1.079"};
            return make("Powers & roots", std::to_string(base) + superscript(n), "", t,
                        "logââ " + std::to_string(base) + " " + kAbout + " " + logs[i] + ", so about 10 to the "
                            + fixed(std::log10(static_cast<double>(base)) * n, 2) + ". Exactly " + full(t) + ".",
                        2);
        }
        default: {
            const int n = rng.uniformInt(50, 5000);
            const double t = fermiChoose(n, 2);
            return make("Counting", "Handshakes when each of " + commas(n) + " people shakes hands with every other once", "handshakes", t,
                        "C(" + commas(n) + ", 2) = " + commas(n) + " " + kTimes + " " + commas(n - 1) + " " + kDivide + " 2 = " + full(t) + ".", 2);
        }
        }
    }
    switch (kind) {
    case 0: {
        const int r = rng.uniformInt(3, 12), n = rng.uniformInt(10, 40);
        const double t = 1000.0 * std::pow(1.0 + r / 100.0, n);
        return make("Compounding & vol", "$1,000 invested at " + std::to_string(r) + "% a year for " + std::to_string(n) + " years, compounded yearly",
                    "dollars", t,
                    "Rule of 72: money doubles about every 72 " + kDivide + " " + std::to_string(r) + " = " + fixed(72.0 / r, 1) + " years, so "
                        + std::to_string(n) + " years is about " + fixed(n * r / 72.0, 1) + " doublings. Exactly 1,000 " + kTimes + " "
                        + fixed(1 + r / 100.0, 2) + superscript(n) + " = " + full(t) + ".",
                    3);
    }
    case 1: {
        const int r = rng.uniformInt(2, 15);
        const double t = std::log(2.0) / std::log(1.0 + r / 100.0);
        return make("Compounding & vol", "Years for money to double at " + std::to_string(r) + "% a year, compounded yearly", "years", t,
                    "Rule of 72: 72 " + kDivide + " " + std::to_string(r) + " " + kAbout + " " + fixed(72.0 / r, 2) + ". Exactly ln 2 "
                        + kDivide + " ln " + fixed(1 + r / 100.0, 2) + " = " + full(t) + ".",
                    3);
    }
    case 2: {
        const int s = rng.uniformInt(16, 80); // at least 1% a day
        const double t = s / std::sqrt(252.0);
        return make("Compounding & vol", "Daily volatility of a stock with " + std::to_string(s) + "% annual volatility", "% a day", t,
                    "Volatility grows with the square root of time and a year has 252 trading days: " + std::to_string(s) + " " + kDivide
                        + " " + kRoot + "252 = " + full(t) + " (" + kRoot + "252 " + kAbout + " 15.9). A handy anchor: 16% a year " + kAbout + " 1% a day.",
                    3);
    }
    case 3: {
        const double d = 0.5 * rng.uniformInt(1, 8);
        const double t = d * std::sqrt(252.0);
        return make("Compounding & vol", "Annual volatility of a stock whose daily moves have a standard deviation of " + fixed(d, 1) + "%",
                    "% a year", t,
                    "Scale by the square root of the 252 trading days: " + fixed(d, 1) + " " + kTimes + " " + kRoot + "252 = " + full(t)
                        + " (" + kRoot + "252 " + kAbout + " 15.9). 1% a day " + kAbout + " 16% a year.",
                    3);
    }
    case 4: {
        const int n = rng.uniformInt(5, 30);
        const double t = std::exp(static_cast<double>(n));
        return make("Powers & roots", "e" + superscript(n), "", t,
                    "ln 10 " + kAbout + " 2.303, so e" + superscript(n) + " = 10 to the " + std::to_string(n) + " " + kDivide + " 2.303 = 10 to the "
                        + fixed(n / std::log(10.0), 2) + " (e\xC2\xB3 " + kAbout + " 20, e\xE2\x81\xB7 " + kAbout + " 1,100). Exactly "
                        + full(t) + ".",
                    3);
    }
    case 5: {
        const int n = rng.uniformInt(5, 15);
        const double t = std::ldexp(1.0, n + 1) - 2;
        return make("Expectations", "Expected tosses of a fair coin until " + std::to_string(n) + " heads in a row", "tosses", t,
                    "For n heads in a row the expected wait is 2" + superscript(n + 1) + " " + kMinus + " 2 (each extra head doubles it, "
                    "plus 2): " + full(t) + ".",
                    3);
    }
    case 6: {
        static const std::vector<int> sizes = {6, 10, 20, 52, 100};
        const int n = rng.pick(sizes);
        const double t = couponCollector(n);
        const std::string prompt = n == 6 ? "Expected rolls of a fair die to see all six faces"
                                   : n == 52 ? "Expected draws from a shuffled deck, with replacement, to see all 52 cards"
                                             : "Expected random draws, with replacement, to see all of " + std::to_string(n)
                                                   + " equally likely coupons";
        return make("Expectations", prompt, n == 6 ? "rolls" : "draws", t,
                    "Coupon collector: n " + kTimes + " (1 + 1/2 + \xE2\x80\xA6 + 1/n) " + kAbout + " n " + kTimes + " (ln n + 0.58) = "
                        + std::to_string(n) + " " + kTimes + " " + fixed(std::log(static_cast<double>(n)) + 0.5772, 2) + " " + kAbout + " "
                        + formatQuantity(n * (std::log(static_cast<double>(n)) + 0.5772)) + ". Exactly " + full(t) + ".",
                    3);
    }
    case 7: {
        const int r = rng.uniformInt(3, 12);
        const int n = rng.uniformInt(10, 40);
        const double t = 1000.0 * std::pow(1.0 + r / 1200.0, 12.0 * n);
        return make("Compounding & vol", "$1,000 invested at " + std::to_string(r) + "% a year for " + std::to_string(n) + " years, compounded monthly",
                    "dollars", t,
                    "Monthly compounding is close to continuous: about 1,000 " + kTimes + " e^(" + fixed(r / 100.0, 2) + " " + kTimes + " "
                        + std::to_string(n) + ") = " + full(1000.0 * std::exp(r / 100.0 * n)) + ". Exactly 1,000 " + kTimes + " (1 + "
                        + fixed(r / 1200.0, 4) + ")" + superscript(12 * n) + " = " + full(t) + ".",
                    3);
    }
    case 8: {
        static const std::vector<std::string> patterns = {"HTHT", "HHTT", "HTTH", "HHHH", "HTHH", "HHHHH", "HTHTHT", "HHHHHH", "HHHHHHHH"};
        const std::string& pattern = rng.pick(patterns);
        const double t = expectedTossesForPattern(pattern);
        return make("Expectations", "Expected tosses of a fair coin until " + pattern + " first appears", "tosses", t,
                    "Add 2^k for every k where the first k letters of " + pattern + " equal its last k: " + full(t) + ".", 3);
    }
    case 9: {
        static const std::vector<int> days = {5, 21, 63};
        const int n = rng.pick(days);
        const int vol = rng.uniformInt(10, 80);
        const double t = vol * std::sqrt(n / 252.0);
        static const char* const names[] = {"a week", "a month", "three months"};
        const std::size_t which = n == 5 ? 0u : n == 21 ? 1u : 2u;
        return make("Compounding & vol", "Standard deviation of a stock's return over " + std::string(names[which]) + " (" + std::to_string(n)
                                             + " trading days) at " + std::to_string(vol) + "% annual volatility", "%", t,
                    "Scale by the square root of time: " + std::to_string(vol) + " " + kTimes + " " + kRoot + "(" + std::to_string(n) + "/252) = "
                        + full(t) + ".",
                    3);
    }
    case 10: {
        struct Hand {
            const char* name;
            double count;
        };
        const double flushes = 4 * fermiChoose(13, 5) - 40;
        static const std::vector<Hand> hands = {{"four of a kind", 13.0 * 48},
                                                {"a full house", 13.0 * 4 * 12 * 6},
                                                {"a flush (not a straight flush)", 0},
                                                {"a straight (not a straight flush)", 10.0 * 1024 - 40},
                                                {"three of a kind", 13.0 * 4 * 66 * 16},
                                                {"two pair", 78.0 * 36 * 44}};
        const Hand& h = rng.pick(hands);
        const double count = h.count > 0 ? h.count : flushes;
        const double t = fermiChoose(52, 5) / count;
        return make("Expectations", std::string("One in how many five-card hands is ") + h.name + "?", "hands", t,
                    "There are 2,598,960 hands and " + full(count) + " of them are " + h.name + ": 2,598,960 " + kDivide + " " + full(count)
                        + " = " + full(t) + ".",
                    3);
    }
    default: {
        static const std::vector<int> spans = {365, 1000, 10000, 1000000};
        const int m = rng.pick(spans);
        double none = 1.0;
        int n = 1;
        while (none > 0.5) {
            none *= static_cast<double>(m - n) / m;
            ++n;
        }
        return make("Expectations", "People needed for an even chance that two share a birthday, with " + commas(m) + " equally likely days",
                    "people", n,
                    "The chance of no match falls below a half once n " + kAbout + " 1.18 " + kTimes + " " + kRoot + commas(m) + " = "
                        + full(std::round(1.1774 * std::sqrt(static_cast<double>(m)))) + ". Exactly " + std::to_string(n) + ".",
                    3);
    }
    }
}

int digitValue(char c)
{
    return c >= '0' && c <= '9' ? c - '0' : -1;
}

} // namespace

const std::vector<FermiQuestion>& fermiFacts()
{
    static const std::vector<FermiQuestion> facts = [] {
        std::vector<FermiQuestion> list;
        for (const Fact& f : kFacts) {
            FermiQuestion q;
            q.category = f.category;
            q.prompt = f.prompt;
            q.unit = f.unit;
            q.truth = f.truth;
            q.explanation = f.note;
            q.computed = false;
            q.tier = 0;
            list.push_back(q);
        }
        return list;
    }();
    return facts;
}

int fermiComputedKindCount(int tier)
{
    return kKinds[std::max(1, std::min(3, tier)) - 1];
}

FermiQuestion generateFermiComputed(Random& rng, int tier)
{
    tier = std::max(1, std::min(3, tier));
    const int kind = rng.uniformInt(0, kKinds[tier - 1] - 1);
    return generateFermiComputed(rng, tier, kind);
}

FermiQuestion generateFermiComputed(Random& rng, int tier, int kind)
{
    tier = std::max(1, std::min(3, tier));
    FermiQuestion q = computed(rng, tier, kind);
    q.kind = kind;
    return q;
}

std::vector<FermiQuestion> generateFermiPaper(Random& rng)
{
    const std::vector<FermiQuestion>& facts = fermiFacts();
    std::vector<std::size_t> order(facts.size());
    for (std::size_t i = 0; i < order.size(); ++i)
        order[i] = i;
    rng.shuffle(order.begin(), order.end());

    // Two different kinds of computed question from each tier.
    std::vector<FermiQuestion> computedQs;
    for (int tier = 1; tier <= 3; ++tier) {
        std::vector<int> kinds;
        for (int k = 0; k < kKinds[tier - 1]; ++k)
            kinds.push_back(k);
        rng.shuffle(kinds.begin(), kinds.end());
        computedQs.push_back(generateFermiComputed(rng, tier, kinds[0]));
        computedQs.push_back(generateFermiComputed(rng, tier, kinds[1]));
    }

    std::vector<FermiQuestion> paper;
    std::size_t nextFact = 0, nextComputed = 0;
    for (int position = 1; position <= kFermiQuestions; ++position) {
        if (position == 2 || position == 4 || position == 7 || position == 9)
            paper.push_back(facts[order[nextFact++]]);
        else
            paper.push_back(computedQs[nextComputed++]);
    }
    return paper;
}

std::optional<double> parseQuantity(const std::string& text)
{
    std::size_t begin = 0, end = text.size();
    while (begin < end && (text[begin] == ' ' || text[begin] == '\t'))
        ++begin;
    while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t'))
        --end;
    if (begin == end)
        return std::nullopt;

    double scale = 1.0;
    switch (text[end - 1]) {
    case 'k': case 'K': scale = 1e3; break;
    case 'm': case 'M': scale = 1e6; break;
    case 'b': case 'B': scale = 1e9; break;
    case 't': case 'T': scale = 1e12; break;
    default: break;
    }
    if (scale != 1.0)
        --end;

    long double digits = 0;
    int decimals = 0;
    bool point = false, anyDigit = false;
    for (std::size_t i = begin; i < end; ++i) {
        const char c = text[i];
        const int d = digitValue(c);
        if (d >= 0) {
            anyDigit = true;
            digits = digits * 10 + d;
            decimals += point ? 1 : 0;
        } else if (c == '.' && !point) {
            point = true;
        } else if (c == ',' && !point) {
            continue;
        } else {
            return std::nullopt; // a sign, a second point or suffix, a space inside, or anything else
        }
    }
    const double value = static_cast<double>(digits / std::pow(10.0L, decimals)) * scale;
    if (!anyDigit || !std::isfinite(value) || value <= 0)
        return std::nullopt;
    return value;
}

std::string formatQuantity(double value)
{
    if (!std::isfinite(value) || value <= 0)
        return "0";
    // Round to three significant figures first, then choose the suffix.
    int e = static_cast<int>(std::floor(std::log10(value)));
    double step = std::pow(10.0, e - 2);
    double r = std::round(value / step) * step;
    if (r >= std::pow(10.0, e + 1)) {
        ++e;
        step *= 10;
        r = std::round(value / step) * step;
    }
    struct Suffix {
        double unit;
        const char* text;
    };
    static const Suffix suffixes[] = {{1e12, "T"}, {1e9, "B"}, {1e6, "M"}, {1e3, "k"}};
    double unit = 1.0;
    std::string suffix;
    for (const Suffix& s : suffixes) {
        if (r >= s.unit * (1 - 1e-12)) {
            unit = s.unit;
            suffix = s.text;
            break;
        }
    }
    const double mantissa = r / unit;
    const int intDigits = static_cast<int>(std::floor(std::log10(mantissa) + 1e-9));
    const int decimals = std::max(0, 2 - intDigits);
    std::string text = fixed(mantissa, decimals);
    if (text.find('.') != std::string::npos) {
        while (text.back() == '0')
            text.pop_back();
        if (text.back() == '.')
            text.pop_back();
    }
    return text + suffix;
}

std::string formatFull(double value)
{
    if (!std::isfinite(value))
        return "";
    const double a = std::abs(value);
    int decimals = 0;
    if (a >= 1) {
        const int intDigits = static_cast<int>(std::floor(std::log10(a))) + 1;
        decimals = std::max(0, std::min(5, 6 - intDigits));
    } else if (a > 0) {
        decimals = std::min(9, 3 - static_cast<int>(std::floor(std::log10(a)))); // four significant figures
    }
    long long unit = 1;
    for (int i = 0; i < decimals; ++i)
        unit *= 10;
    const long long scaled = std::llround(a * static_cast<double>(unit));
    std::string text = commas(scaled / unit);
    if (decimals > 0 && scaled % unit != 0) {
        std::string frac = std::to_string(scaled % unit);
        frac = std::string(static_cast<std::size_t>(decimals) - frac.size(), '0') + frac;
        while (!frac.empty() && frac.back() == '0')
            frac.pop_back();
        text += "." + frac;
    }
    return (value < 0 && scaled != 0 ? kMinus : std::string()) + text;
}

FermiScore scoreFermiQuote(double bid, double ask, double truth)
{
    FermiScore s;
    if (!(bid > 0) || !(ask >= bid) || !(truth > 0) || !std::isfinite(ask))
        return s;
    s.quoted = true;
    s.widthDecades = std::log10(ask / bid);
    if (truth < bid)
        s.missDecades = std::log10(bid / truth);
    else if (truth > ask)
        s.missDecades = std::log10(truth / ask);
    s.hit = truth >= bid && truth <= ask;
    s.penalty = s.widthDecades + (2.0 / kFermiAlpha) * s.missDecades;
    s.points = static_cast<int>(std::lround(kFermiMaxPoints * std::max(0.0, 1.0 - s.penalty / 3.0)));
    return s;
}

void FermiGame::start(Random& rng)
{
    paper_ = generateFermiPaper(rng);
    history_.clear();
}

const FermiQuestion& FermiGame::current() const
{
    static const FermiQuestion none;
    if (paper_.empty())
        return none;
    return paper_[static_cast<std::size_t>(std::min(round(), static_cast<int>(paper_.size()) - 1))];
}

bool FermiGame::quote(double bid, double ask)
{
    if (!started() || finished() || !std::isfinite(bid) || !std::isfinite(ask) || !(bid > 0) || !(ask >= bid))
        return false;
    FermiRound r;
    r.question = current();
    r.bid = bid;
    r.ask = ask;
    r.score = scoreFermiQuote(bid, ask, r.question.truth);
    history_.push_back(r);
    return true;
}

void FermiGame::timeout()
{
    if (!started() || finished())
        return;
    FermiRound r;
    r.question = current();
    history_.push_back(r);
}

int FermiGame::total() const
{
    int sum = 0;
    for (const FermiRound& r : history_)
        sum += r.score.points;
    return sum;
}

int FermiGame::hits() const
{
    int n = 0;
    for (const FermiRound& r : history_)
        n += r.score.hit ? 1 : 0;
    return n;
}

int FermiGame::quotedCount() const
{
    int n = 0;
    for (const FermiRound& r : history_)
        n += r.score.quoted ? 1 : 0;
    return n;
}

double FermiGame::medianWidthFactor() const
{
    std::vector<double> widths;
    for (const FermiRound& r : history_)
        if (r.score.quoted)
            widths.push_back(r.ask / r.bid);
    if (widths.empty())
        return 0.0;
    std::sort(widths.begin(), widths.end());
    const std::size_t m = widths.size() / 2;
    return widths.size() % 2 ? widths[m] : (widths[m - 1] + widths[m]) / 2;
}

double fermiChoose(int n, int k)
{
    if (k < 0 || k > n)
        return 0.0;
    k = std::min(k, n - k);
    long double c = 1;
    for (int i = 1; i <= k; ++i)
        c = c * (n - k + i) / i;
    return static_cast<double>(std::round(c));
}

double fermiFactorial(int n)
{
    long double f = 1;
    for (int i = 2; i <= n; ++i)
        f *= i;
    return static_cast<double>(f);
}

double couponCollector(int n)
{
    double h = 0;
    for (int i = 1; i <= n; ++i)
        h += 1.0 / i;
    return n * h;
}

} // namespace qp
