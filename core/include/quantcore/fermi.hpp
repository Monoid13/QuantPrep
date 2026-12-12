#pragma once

#include "quantcore/random.hpp"

#include <optional>
#include <string>
#include <vector>

namespace qp {

// Fermi Markets: make a market (a low bid and a high ask) on an unknown positive quantity, aiming at an honest
// 70% range. Quotes are scored with the interval score in log10 space: the width of the market in decades,
// plus 2 / alpha (about 6.7) times each decade by which the truth falls outside it; a penalty of 3 decades or
// more scores 0. Before clipping this is a proper scoring rule: quoting your own 15th and 85th percentiles
// scores best on average. Reference points: a hit with ask = 2, 3, 10 or 100 × bid scores 90, 84, 67 or 33;
// ask = 2 × bid missing by 10% scores 81, missing by a factor of 2 scores 23.
constexpr int kFermiQuestions = 10;
constexpr double kFermiAlpha = 0.3;
constexpr int kFermiMaxPoints = 100;
constexpr int kFermiShotSeconds = 60;

struct FermiQuestion {
    std::string prompt;   // UTF-8
    std::string unit;     // may be empty for pure numbers
    std::string category;
    double truth = 0.0;
    std::string explanation; // the shortcut or anchor; may be empty for facts
    bool computed = true;
    int tier = 1; // 1-3 for computed questions, 0 for facts
    int kind = 0; // which computed question of its tier (0 .. fermiComputedKindCount(tier) - 1)
};

// The 36 facts, in a fixed order.
const std::vector<FermiQuestion>& fermiFacts();
// A computed question (time, powers, counting, compounding, expectations) of tier 1, 2 or 3.
FermiQuestion generateFermiComputed(Random& rng, int tier);
FermiQuestion generateFermiComputed(Random& rng, int tier, int kind);
// The number of computed question kinds in a tier: 10, 11 and 12.
int fermiComputedKindCount(int tier);
// Ten questions: facts at positions 2, 4, 7 and 9 (four different ones), computed ones of tiers 1, 1, 2, 2, 3, 3
// in the other places.
std::vector<FermiQuestion> generateFermiPaper(Random& rng);

// "2.5M", "40k", "1,200", "0.95", "3B", "1.5T": digits with at most one point, commas allowed, and at most one
// suffix k, M, B or T (thousand, million, billion, trillion; any case). Nothing for empty, zero or negative
// input, a bare suffix, two suffixes or anything else.
std::optional<double> parseQuantity(const std::string& text);
// Three significant figures with a suffix: 1234567 -> "1.23M", 999 -> "999", 9.81 -> "9.81", 1e12 -> "1T".
std::string formatQuantity(double value);
// In full with thousands separators: 331449281 -> "331,449,281", 9.80665 -> "9.80665".
std::string formatFull(double value);

struct FermiScore {
    bool quoted = false;
    bool hit = false;
    double widthDecades = 0.0; // log10(ask / bid)
    double missDecades = 0.0;  // log10 distance from the market to the truth, 0 when inside
    double penalty = 0.0;      // widthDecades + (2 / alpha) × missDecades
    int points = 0;            // round(100 × max(0, 1 − penalty / 3))
};

// Needs 0 < bid <= ask and truth > 0; a truth on the bid or the ask counts as inside.
FermiScore scoreFermiQuote(double bid, double ask, double truth);

struct FermiRound {
    FermiQuestion question;
    double bid = 0.0;
    double ask = 0.0;
    FermiScore score;
};

class FermiGame {
public:
    void start(Random& rng);
    // Quotes the current question; false (and nothing changes) for an invalid market or when not running.
    bool quote(double bid, double ask);
    // The shot clock ran out: no quote, no points. Does nothing unless a question is open.
    void timeout();

    bool started() const { return !paper_.empty(); }
    bool finished() const { return started() && round() >= kFermiQuestions; }
    int round() const { return static_cast<int>(history_.size()); }
    // The open question (the last one once finished).
    const FermiQuestion& current() const;
    int total() const;
    int hits() const;
    int quotedCount() const;
    // Median of ask / bid over the quoted rounds; 0 when none were quoted.
    double medianWidthFactor() const;
    const std::vector<FermiRound>& history() const { return history_; }

private:
    std::vector<FermiQuestion> paper_;
    std::vector<FermiRound> history_;
};

// Helpers, exposed for the tests.
double fermiChoose(int n, int k);
double fermiFactorial(int n);
double couponCollector(int n); // n × (1 + 1/2 + ... + 1/n)

} // namespace qp
