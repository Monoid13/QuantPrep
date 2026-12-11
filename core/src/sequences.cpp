#include "quantcore/sequences.hpp"

#include <cstdlib>
#include <functional>
#include <set>

namespace qp {

namespace {

std::string signedText(long long v)
{
    return v < 0 ? "\xE2\x88\x92" + std::to_string(-v) : "+" + std::to_string(v);
}

// Builds a puzzle from a term function: shows terms 0..shown-1 and asks for term `shown`.
SequencePuzzle fromTerms(const std::function<long long(int)>& term, int shown, std::string rule, int difficulty)
{
    SequencePuzzle p;
    for (int i = 0; i < shown; ++i)
        p.shown.push_back(term(i));
    p.answer = term(shown);
    p.rule = std::move(rule);
    p.difficulty = difficulty;
    return p;
}

SequencePuzzle fromRecurrence(std::vector<long long> start, int shown,
                              const std::function<long long(const std::vector<long long>&)>& next,
                              std::string rule, int difficulty)
{
    std::vector<long long> terms = std::move(start);
    while (static_cast<int>(terms.size()) <= shown)
        terms.push_back(next(terms));
    SequencePuzzle p;
    p.shown.assign(terms.begin(), terms.begin() + shown);
    p.answer = terms[static_cast<std::size_t>(shown)];
    p.rule = std::move(rule);
    p.difficulty = difficulty;
    return p;
}

int nonZero(Random& rng, int lo, int hi)
{
    for (;;) {
        const int v = rng.uniformInt(lo, hi);
        if (v != 0)
            return v;
    }
}

const std::vector<long long> kPrimes = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71};

SequencePuzzle make(Random& rng, int kind)
{
    switch (kind) {
    case 0: { // second differences constant
        const long long a = rng.uniformInt(-20, 40), d = nonZero(rng, -9, 15), s = nonZero(rng, -4, 6);
        return fromTerms([=](int n) { return a + d * n + s * n * (n - 1) / 2; }, 6,
                         "Differences grow by " + std::to_string(s) + " each step (start " + std::to_string(d) + ").", 1);
    }
    case 1: { // multiply then add
        const long long a = rng.uniformInt(1, 9), k = rng.uniformInt(2, 3), c = nonZero(rng, -5, 7);
        return fromRecurrence({a}, 6, [=](const auto& t) { return t.back() * k + c; },
                              "Each term is the previous " + std::string("\xC3\x97 ") + std::to_string(k) + " " + signedText(c) + ".", 1);
    }
    case 2: { // Fibonacci-like
        const long long a = rng.uniformInt(1, 12), b = rng.uniformInt(1, 15);
        return fromRecurrence({a, b}, 7, [](const auto& t) { return t[t.size() - 1] + t[t.size() - 2]; },
                              "Each term is the sum of the previous two.", 1);
    }
    case 3: { // two interleaved arithmetic sequences
        const long long a = rng.uniformInt(1, 50), da = nonZero(rng, -9, 12);
        const long long b = rng.uniformInt(1, 50), db = nonZero(rng, -9, 12);
        return fromTerms([=](int n) { return n % 2 == 0 ? a + da * (n / 2) : b + db * (n / 2); }, 8,
                         "Two sequences interleaved: odd places go " + signedText(da) + ", even places go " + signedText(db) + ".", 1);
    }
    case 4: { // alternating operations
        const long long a = rng.uniformInt(1, 12), add = nonZero(rng, -6, 9), mul = rng.uniformInt(2, 3);
        return fromRecurrence({a}, 7,
                              [=](const auto& t) { return t.size() % 2 == 1 ? t.back() + add : t.back() * mul; },
                              "Alternately " + signedText(add) + " and \xC3\x97 " + std::to_string(mul) + ".", 2);
    }
    case 5: { // squares or cubes, shifted
        const bool cubes = rng.chance(0.35);
        const long long start = rng.uniformInt(1, cubes ? 4 : 9), c = nonZero(rng, -7, 7);
        return fromTerms([=](int n) { const long long m = start + n; return (cubes ? m * m * m : m * m) + c; }, 6,
                         std::string(cubes ? "Cubes" : "Squares") + " of " + std::to_string(start) + ", " + std::to_string(start + 1)
                             + ", ... " + signedText(c) + ".", cubes ? 2 : 1);
    }
    case 6: { // differences are primes / differences double
        if (rng.chance(0.5)) {
            const long long a = rng.uniformInt(1, 30);
            const int offset = rng.uniformInt(0, 4);
            return fromTerms([=](int n) { long long v = a; for (int i = 0; i < n; ++i) v += kPrimes[static_cast<std::size_t>(offset + i)]; return v; },
                             6, "Differences are consecutive primes, starting at " + std::to_string(kPrimes[static_cast<std::size_t>(offset)]) + ".", 2);
        }
        const long long a = rng.uniformInt(1, 30), d = nonZero(rng, -3, 5), r = rng.uniformInt(2, 3);
        return fromTerms([=](int n) { long long v = a, step = d; for (int i = 0; i < n; ++i) { v += step; step *= r; } return v; },
                         6, "Differences multiply by " + std::to_string(r) + " (starting " + std::to_string(d) + ").", 2);
    }
    case 7: { // tribonacci-like
        const long long a = rng.uniformInt(0, 5), b = rng.uniformInt(1, 6), c = rng.uniformInt(1, 8);
        return fromRecurrence({a, b, c}, 7, [](const auto& t) { const auto n = t.size(); return t[n - 1] + t[n - 2] + t[n - 3]; },
                              "Each term is the sum of the previous three.", 2);
    }
    case 8: { // n-th term times n: a*n + b with multipliers 1,2,3...
        const long long a = rng.uniformInt(1, 6);
        return fromRecurrence({a}, 6, [](const auto& t) { return t.back() * static_cast<long long>(t.size()) + 1; },
                              "Multiply by 1, 2, 3, ... then add 1.", 2);
    }
    case 9: { // differences alternate sign / interleaved geometric and arithmetic
        const long long a = rng.uniformInt(1, 6), r = rng.uniformInt(2, 3), b = rng.uniformInt(10, 60), d = nonZero(rng, -8, 8);
        return fromTerms([=](int n) {
            if (n % 2 == 0) { long long v = a; for (int i = 0; i < n / 2; ++i) v *= r; return v; }
            return b + d * (n / 2);
        }, 8, "Interleaved: odd places \xC3\x97 " + std::to_string(r) + ", even places " + signedText(d) + ".", 2);
    }
    case 10: { // product of neighbours minus constant / n(n+1) style
        const long long k = rng.uniformInt(1, 5), c = rng.uniformInt(-5, 5);
        return fromTerms([=](int n) { const long long m = n + k; return m * (m + 1) + c; }, 6,
                         "n(n + 1) " + signedText(c) + " for n = " + std::to_string(k) + ", " + std::to_string(k + 1) + ", ...", 2);
    }
    default: { // a(n) = 2 a(n-1) - a(n-2) + c  i.e. quadratic in disguise, or a(n)=a(n-1)+a(n-2)-k
        const long long a = rng.uniformInt(5, 20), b = rng.uniformInt(5, 25), k = rng.uniformInt(1, 6);
        return fromRecurrence({a, b}, 7, [=](const auto& t) { return t[t.size() - 1] + t[t.size() - 2] - k; },
                              "Sum of the previous two, minus " + std::to_string(k) + ".", 2);
    }
    }
}

constexpr int kKinds = 12;

// Rejects puzzles with huge numbers or a flat start (such as 3, 3, 3, ...), which give the rule away
// or have more than one sensible answer.
bool usable(const SequencePuzzle& p)
{
    if (std::llabs(p.answer) >= 100000)
        return false;
    for (long long v : p.shown)
        if (std::llabs(v) >= 100000)
            return false;
    for (std::size_t i = 1; i < p.shown.size(); ++i)
        if (p.shown[i] == p.shown[i - 1])
            return false;
    return true;
}

} // namespace

SequencePuzzle generateSequence(Random& rng)
{
    for (;;) {
        SequencePuzzle p = make(rng, rng.uniformInt(0, kKinds - 1));
        if (usable(p))
            return p;
    }
}

std::vector<SequencePuzzle> generateSequenceSet(Random& rng, int count)
{
    // Cycle through the rule kinds in a shuffled order so a set has variety.
    std::vector<int> kinds;
    while (static_cast<int>(kinds.size()) < count)
        for (int k = 0; k < kKinds && static_cast<int>(kinds.size()) < count; ++k)
            kinds.push_back(k);
    rng.shuffle(kinds.begin(), kinds.end());
    std::vector<SequencePuzzle> set;
    std::set<std::vector<long long>> seen;
    for (int kind : kinds) {
        for (int attempt = 0; attempt < 50; ++attempt) {
            SequencePuzzle p = make(rng, kind);
            if (usable(p) && seen.insert(p.shown).second) {
                set.push_back(p);
                break;
            }
        }
    }
    while (static_cast<int>(set.size()) < count)
        set.push_back(generateSequence(rng));
    return set;
}

} // namespace qp
