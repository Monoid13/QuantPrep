#include "quantcore/options.hpp"

#include "quantcore/probability.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <set>
#include <utility>

namespace qp {

namespace {

const std::string kMinus = "\xE2\x88\x92"; // −
const std::string kTimes = "\xC3\x97";     // ×
const std::string kRoot = "\xE2\x88\x9A";  // √
const std::string kSigma = "\xCF\x83";     // σ
const std::string kAbout = "\xE2\x89\x88"; // ≈

std::string n(double v)
{
    return formatOptionsNumber(v);
}

std::string pct(double fraction)
{
    return formatOptionsNumber(fraction * 100) + "%";
}

// A multiple of 0.5 in [lo, hi].
double half(Random& rng, double lo, double hi)
{
    return lo + 0.5 * rng.uniformInt(0, static_cast<int>(std::lround((hi - lo) * 2)));
}

double normalCdf(double x)
{
    return 1.0 - normalUpperTail(x);
}

// How the numbers of a question are rounded, spaced and labelled.
struct NumberStyle {
    double grid = 0.01;         // choices are rounded to a multiple of this
    double gap = 0.0;           // and at least this far apart
    double step = 1.0;          // padding when the named mistakes run out
    bool allowNegative = false;
    std::string suffix;
};

void placeChoices(Random& rng, OptionsQuestion& q, const std::string& answer, std::vector<std::string> wrong)
{
    q.answer = answer;
    q.choices = std::move(wrong);
    q.correct = rng.uniformInt(0, 4);
    q.choices.insert(q.choices.begin() + q.correct, answer);
}

// Five numeric choices: the answer and four of the named mistakes, padded with nearby values.
OptionsQuestion numeric(Random& rng, OptionsCategory category, std::string text, std::string explanation,
                        double answer, std::vector<double> mistakes, const NumberStyle& style = {})
{
    const auto snap = [&](double v) { return std::round(v / style.grid) * style.grid; };
    const auto label = [&](double v) { return formatOptionsNumber(v) + style.suffix; };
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
    OptionsQuestion q;
    q.text = std::move(text);
    q.explanation = std::move(explanation);
    q.category = category;
    q.tier = optionsCategoryTier(category);
    placeChoices(rng, q, label(a), labels);
    return q;
}

// Five text choices: the answer and four of the wrong ones.
OptionsQuestion textChoices(Random& rng, OptionsCategory category, std::string text, std::string explanation,
                            const std::string& answer, std::vector<std::string> wrong)
{
    rng.shuffle(wrong.begin(), wrong.end());
    std::vector<std::string> picked;
    for (const std::string& w : wrong)
        if (w != answer && std::find(picked.begin(), picked.end(), w) == picked.end() && picked.size() < 4)
            picked.push_back(w);
    OptionsQuestion q;
    q.text = std::move(text);
    q.explanation = std::move(explanation);
    q.category = category;
    q.tier = optionsCategoryTier(category);
    placeChoices(rng, q, answer, picked);
    return q;
}

std::string i2s(int v)
{
    return formatOptionsNumber(v);
}

// "a" or "an", as said before `word`: "an 80-strike call", "an at-the-money call", "a 180-strike put".
std::string article(const std::string& word)
{
    if (word.empty())
        return "a";
    const char c = word[0];
    const std::size_t digits = word.find_first_not_of("0123456789");
    const std::size_t length = digits == std::string::npos ? word.size() : digits;
    // Spoken: eight..., eleven, eighteen (and eleven/eighteen thousand...).
    const bool spokenVowel = c == '8' || ((length == 2 || length == 5) && (word.compare(0, 2, "11") == 0 || word.compare(0, 2, "18") == 0));
    if (length > 0)
        return spokenVowel ? "an" : "a";
    return std::string("aeiouAEIOU").find(c) != std::string::npos ? "an" : "a";
}

std::string capitalised(std::string text)
{
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z')
        text[0] = static_cast<char>(text[0] - 'a' + 'A');
    return text;
}

// "max(112 − 100, 0)"
std::string maxText(double a, double b)
{
    return "max(" + n(a) + " " + kMinus + " " + n(b) + ", 0)";
}

OptionsQuestion payoffMore(Random& rng, int variant);

OptionsQuestion payoff(Random& rng, int variant)
{
    if (variant >= 4)
        return payoffMore(rng, variant);
    const int strike = 5 * rng.uniformInt(7, 36);
    const bool isCall = rng.chance(0.5);
    const bool itm = rng.chance(0.65);
    const int d = rng.uniformInt(1, 15);
    const int spot = strike + (isCall == itm ? d : -d);
    const double own = isCall ? callPayoff(spot, strike) : putPayoff(spot, strike);
    const double other = isCall ? putPayoff(spot, strike) : callPayoff(spot, strike);
    const double raw = isCall ? spot - strike : strike - spot;
    const double premium = half(rng, 1, 12);
    const std::string name = isCall ? "call" : "put";
    const std::string option = i2s(strike) + "-strike " + name;
    const std::string atExpiry = " At expiry the stock is at " + i2s(spot) + ".";
    const std::string rule = "A " + name + " pays " + (isCall ? "max(S " + kMinus + " K, 0) = " + maxText(spot, strike)
                                                              : "max(K " + kMinus + " S, 0) = " + maxText(strike, spot))
                             + " = " + n(own) + " at expiry.";
    NumberStyle style;
    style.allowNegative = true;
    const auto cat = OptionsCategory::Payoff;
    switch (variant) {
    case 0:
        return numeric(rng, cat, "You are long " + article(option) + " " + option + "." + atExpiry + " What is the payoff?", rule, own,
                       {other, raw, -own, std::abs(raw), own + 5}, style);
    case 1:
        return numeric(rng, cat, "You are short " + article(option) + " " + option + "." + atExpiry + " What is your payoff, leaving out the premium?",
                       rule + " The seller pays that, so the payoff is " + n(-own) + ".", -own,
                       {own, -other, -raw, raw, -std::abs(raw)}, style);
    case 2:
        return numeric(rng, cat, "You paid " + n(premium) + " for " + article(option) + " " + option + "." + atExpiry + " What is your profit?",
                       rule + " Take off the " + n(premium) + " you paid: " + n(own) + " " + kMinus + " " + n(premium)
                           + " = " + n(own - premium) + ".",
                       own - premium, {own, own + premium, other - premium, premium - own, raw - premium}, style);
    default:
        return numeric(rng, cat, "You sold " + article(option) + " " + option + " for " + n(premium) + "." + atExpiry + " What is your profit?",
                       rule + " You keep the " + n(premium) + " you received and pay what the option is worth: "
                           + n(premium) + " " + kMinus + " " + n(own) + " = " + n(premium - own) + ".",
                       premium - own, {-own, premium + own, premium - other, own - premium, premium - raw}, style);
    }
}

OptionsQuestion intrinsicMore(Random& rng, int variant);

OptionsQuestion intrinsicValue(Random& rng, int variant)
{
    if (variant >= 3)
        return intrinsicMore(rng, variant);
    const auto cat = OptionsCategory::IntrinsicValue;
    const int strike = 5 * rng.uniformInt(7, 36);
    const bool isCall = rng.chance(0.5);
    const bool itm = rng.chance(0.65);
    const int d = rng.uniformInt(1, 15);
    const int spot = strike + (isCall == itm ? d : -d);
    const double own = isCall ? callPayoff(spot, strike) : putPayoff(spot, strike);
    const std::string name = isCall ? "call" : "put";
    const std::string option = i2s(strike) + "-strike " + name;
    const double timeValue = half(rng, 0.5, 6);
    const double price = own + timeValue;
    const std::string intrinsic = "Intrinsic value is what the option would pay if exercised now: "
                                  + std::string(isCall ? "max(S " + kMinus + " K, 0) = " + maxText(spot, strike)
                                                       : "max(K " + kMinus + " S, 0) = " + maxText(strike, spot))
                                  + " = " + n(own) + ".";
    switch (variant) {
    case 0:
        return numeric(rng, cat, "The stock is at " + i2s(spot) + ". " + capitalised(article(option)) + " " + option + " costs " + n(price) + ". What is its time value?",
                       intrinsic + " Time value is the rest of the price: " + n(price) + " " + kMinus + " " + n(own)
                           + " = " + n(timeValue) + ".",
                       timeValue, {price, own, price - static_cast<double>(std::abs(spot - strike)), price + own, static_cast<double>(std::abs(spot - strike))});
    case 1:
        return numeric(rng, cat, "The stock is at " + i2s(spot) + ". " + capitalised(article(option)) + " " + option + " costs " + n(price) + ". What is its intrinsic value?",
                       intrinsic + " The other " + n(timeValue) + " of the price is time value.",
                       own, {price, timeValue, own > 0 ? 0.0 : static_cast<double>(std::abs(spot - strike)), own + 1});
    default: {
        const std::string dist = i2s(d);
        const std::string answer = itm ? "In the money, intrinsic value " + dist : "Out of the money, intrinsic value 0";
        return textChoices(rng, cat, "The stock is at " + i2s(spot) + ". " + capitalised(article(option)) + " " + option + " is:",
                           std::string(isCall ? "A call is in the money when the stock is above the strike."
                                              : "A put is in the money when the stock is below the strike.")
                               + " " + intrinsic,
                           answer,
                           {"In the money, intrinsic value " + dist, "Out of the money, intrinsic value 0",
                            "In the money, intrinsic value 0", "Out of the money, intrinsic value " + dist,
                            "At the money, intrinsic value 0"});
    }
    }
}

OptionsQuestion parityMore(Random& rng, int variant);

OptionsQuestion putCallParity(Random& rng, int variant)
{
    if (variant >= 5)
        return parityMore(rng, variant);
    const auto cat = OptionsCategory::PutCallParity;
    const int strike = 5 * rng.uniformInt(8, 36);
    const int spot = strike + rng.uniformInt(-10, 10);
    const double sk = spot - strike;
    const std::string intro = "No interest. The stock is at " + i2s(spot) + "; the " + i2s(strike)
                              + "-strike call and put have the same expiry.";
    const std::string parity = "Put-call parity: C " + kMinus + " P = S " + kMinus + " K";
    NumberStyle style;
    style.step = 0.5;
    switch (variant) {
    case 0: {
        const double put = std::max(0.0, -sk) + half(rng, 1, 8);
        const double call = put + sk;
        return numeric(rng, cat, intro + " The call costs " + n(call) + ". What should the put cost?",
                       parity + ", so P = C " + kMinus + " S + K = " + n(call) + " " + kMinus + " " + i2s(spot) + " + "
                           + i2s(strike) + " = " + n(put) + ".",
                       put, {call + sk, call, std::abs(sk), call + std::abs(sk), put + 1}, style);
    }
    case 1: {
        const double put = std::max(0.0, -sk) + half(rng, 1, 8);
        const double call = put + sk;
        return numeric(rng, cat, intro + " The put costs " + n(put) + ". What should the call cost?",
                       parity + ", so C = P + S " + kMinus + " K = " + n(put) + " + " + i2s(spot) + " " + kMinus + " "
                           + i2s(strike) + " = " + n(call) + ".",
                       call, {put - sk, put, std::abs(sk), put + std::abs(sk), call + 1}, style);
    }
    case 2: {
        const int discount = rng.uniformInt(1, 5);
        const int pv = strike - discount;
        const double ss = spot - pv;
        const double put = std::max(0.0, -ss) + half(rng, 1, 8);
        const double call = put + ss;
        return numeric(rng, cat,
                       "The stock is at " + i2s(spot) + ". " + capitalised(article(i2s(strike))) + " " + i2s(strike) + "-strike put costs " + n(put)
                           + ". With interest, " + i2s(strike) + " paid at expiry is worth " + i2s(pv)
                           + " today. What should the call with the same strike and expiry cost?",
                       "With interest, parity uses the present value of the strike: C " + kMinus + " P = S " + kMinus
                           + " PV(K). So C = " + n(put) + " + " + i2s(spot) + " " + kMinus + " " + i2s(pv) + " = "
                           + n(call) + ".",
                       call, {put + sk, put - ss, put - sk, call + discount * 2, put}, style);
    }
    case 3: {
        const double put = std::max(0.0, -sk) + half(rng, 1, 8);
        const double call = put + sk;
        return numeric(rng, cat,
                       "No interest. The " + i2s(strike) + "-strike call costs " + n(call) + " and the put with the same "
                           + "strike and expiry costs " + n(put) + ". Where is the stock?",
                       parity + ", so S = C " + kMinus + " P + K = " + n(call) + " " + kMinus + " " + n(put) + " + "
                           + i2s(strike) + " = " + i2s(spot) + ".",
                       spot, {strike - call + put, strike + call + put, static_cast<double>(strike), strike - call - put}, style);
    }
    default: {
        const double timeValue = half(rng, 3, 8);
        const double put = std::max(0.0, -sk) + timeValue;
        const double gap = half(rng, 1, 2.5);
        const bool callRich = rng.chance(0.5);
        const double call = put + sk + (callRich ? gap : -gap);
        const std::string rich = callRich ? "Sell the call, buy the put, buy the stock"
                                          : "Buy the call, sell the put, sell the stock";
        std::vector<std::string> wrong = {"No trade: the prices are fair"};
        for (int c = 0; c < 2; ++c)
            for (int p = 0; p < 2; ++p)
                for (int s = 0; s < 2; ++s)
                    wrong.push_back(std::string(c ? "Sell" : "Buy") + " the call, " + (p ? "sell" : "buy") + " the put, "
                                    + (s ? "sell" : "buy") + " the stock");
        return textChoices(rng, cat,
                           intro + " The call costs " + n(call) + " and the put " + n(put)
                               + ". Which trade locks in a riskless profit?",
                           parity + " = " + n(sk) + ", but here C " + kMinus + " P = " + n(call - put) + ". The call is "
                               + (callRich ? "too dear" : "too cheap") + " against the put. "
                               + (callRich ? "Selling the call and buying the put is a short stock at " + i2s(strike)
                                                 + "; buy the stock to cover it."
                                           : "Buying the call and selling the put is a long stock at " + i2s(strike)
                                                 + "; sell the stock against it.")
                               + " You lock in " + n(gap) + " per share.",
                           rich, wrong);
    }
    }
}

// Vertical spreads: {bull call, bear put} bought for a debit, {bear call, bull put} sold for a credit, each
// asked for its most profit, most loss, breakeven or the P&L at a given price (variants 0..15), and the call
// butterfly (16..18).
OptionsQuestion spreads(Random& rng, int variant)
{
    const auto cat = OptionsCategory::Spreads;
    NumberStyle style;
    style.step = 0.5;
    if (variant >= 16) {
        const int k = 5 * rng.uniformInt(8, 30);
        const int w = rng.chance(0.5) ? 5 : 10;
        const double c = half(rng, 0.5, w - 0.5);
        const std::string intro = "Butterfly: buy one " + i2s(k - w) + " call, sell two " + i2s(k) + " calls and buy one "
                                  + i2s(k + w) + " call, same expiry, for a net cost of " + n(c) + ". ";
        const std::string pays = "It pays nothing outside " + i2s(k - w) + "\xE2\x80\x93" + i2s(k + w) + " and most, " + i2s(w)
                                 + ", at " + i2s(k) + ".";
        if (variant == 16)
            return numeric(rng, cat, intro + "What is the most you can make?",
                           pays + " Take off the cost: " + i2s(w) + " " + kMinus + " " + n(c) + " = " + n(w - c) + ".",
                           w - c, {static_cast<double>(w), w + c, c, 2.0 * w - c}, style);
        if (variant == 17)
            return numeric(rng, cat, intro + "What is the lower breakeven at expiry?",
                           pays + " Above " + i2s(k - w) + " it pays the stock minus " + i2s(k - w) + ", which covers the "
                               + n(c) + " at " + i2s(k - w) + " + " + n(c) + " = " + n(k - w + c) + ".",
                           k - w + c, {k - c, k - w - c, k + w - c, static_cast<double>(k - w)}, style);
        const int spot = k + rng.uniformInt(-w - 5, w + 5);
        const double pays0 = std::max(0.0, static_cast<double>(w - std::abs(spot - k)));
        style.allowNegative = true;
        return numeric(rng, cat, intro + "At expiry the stock is at " + i2s(spot) + ". What is your profit or loss?",
                       pays + " At " + i2s(spot) + " it pays " + n(pays0) + "; less the " + n(c) + " it cost: " + n(pays0 - c) + ".",
                       pays0 - c, {pays0, -c, pays0 + c, w - c, c - pays0}, style);
    }
    const int structure = variant / 4; // 0 bull call, 1 bear put, 2 bear call, 3 bull put
    const int ask = variant % 4;       // 0 most profit, 1 most loss, 2 breakeven, 3 P&L at a price
    const int width = rng.chance(0.5) ? 5 : 10;
    const int low = 5 * rng.uniformInt(6, 34);
    const int high = low + width;
    const double net = half(rng, 1, width - 1.0);
    const double cheap = half(rng, 0.5, 6);
    const double dear = cheap + net;
    const bool debit = structure < 2;
    const bool calls = structure == 0 || structure == 2;
    static const char* const names[] = {"Bull call spread", "Bear put spread", "Bear call spread", "Bull put spread"};
    // The option nearer the money is the dear one: the low-strike call, the high-strike put.
    const int dearStrike = calls ? low : high;
    const int cheapStrike = calls ? high : low;
    const std::string kindName = calls ? " call" : " put";
    const std::string legs = debit ? "buy the " + i2s(dearStrike) + kindName + " for " + n(dear) + " and sell the "
                                         + i2s(cheapStrike) + kindName + " for " + n(cheap)
                                   : "sell the " + i2s(dearStrike) + kindName + " for " + n(dear) + " and buy the "
                                         + i2s(cheapStrike) + kindName + " for " + n(cheap);
    const std::string cost = debit ? "The spread costs " + n(dear) + " " + kMinus + " " + n(cheap) + " = " + n(net) + "."
                                   : "You take in " + n(dear) + " " + kMinus + " " + n(cheap) + " = " + n(net) + ".";
    const std::string intro = std::string(names[structure]) + ": " + legs + ", same expiry. ";
    const double maxProfit = debit ? width - net : net;
    const double maxLoss = debit ? net : width - net;
    // Call spreads break even `net` above the low strike, put spreads `net` below the high one.
    const double be = calls ? low + net : high - net;
    switch (ask) {
    case 0:
        return numeric(rng, cat, intro + "What is the most you can make?",
                       cost + (debit ? " At best it pays the gap between the strikes, " + i2s(width) + ", so the most you make is "
                                           + i2s(width) + " " + kMinus + " " + n(net) + " = " + n(maxProfit) + "."
                                     : " At best both options expire worthless and you keep all of it: " + n(net) + "."),
                       maxProfit, {static_cast<double>(width), width + net, debit ? net : width - net, dear, width - dear}, style);
    case 1:
        return numeric(rng, cat, intro + "What is the most you can lose?",
                       cost + (debit ? " If both options expire worthless you lose all of it: " + n(net) + "."
                                     : " At worst you pay out the gap between the strikes, " + i2s(width) + ", so you lose "
                                           + i2s(width) + " " + kMinus + " " + n(net) + " = " + n(maxLoss) + "."),
                       maxLoss, {static_cast<double>(width), dear, debit ? width - net : net, dear + cheap, width + net}, style);
    case 2:
        return numeric(rng, cat, intro + "At what stock price at expiry do you break even?",
                       cost + (calls ? " The stock must be " + n(net) + " above " + i2s(low) + " for the " + i2s(low)
                                           + " call to be worth that: " + i2s(low) + " + " + n(net) + " = " + n(be) + "."
                                     : " The stock must be " + n(net) + " below " + i2s(high) + " for the " + i2s(high)
                                           + " put to be worth that: " + i2s(high) + " " + kMinus + " " + n(net) + " = " + n(be) + "."),
                       be,
                       calls ? std::vector<double>{low - net, high + net, high - net, low + dear}
                             : std::vector<double>{high + net, low - net, low + net, high - dear},
                       style);
    default: {
        const int spot = low + rng.uniformInt(-5, width + 5);
        const double inside = calls ? std::min<double>(width, std::max(0, spot - low))
                                    : std::min<double>(width, std::max(0, high - spot));
        const double pnl = debit ? inside - net : net - inside;
        style.allowNegative = true;
        return numeric(rng, cat, intro + "At expiry the stock is at " + i2s(spot) + ". What is your profit or loss?",
                       cost + " At " + i2s(spot) + " the spread is worth " + n(inside) + " (between 0 and " + i2s(width) + "). "
                           + (debit ? "Profit = " + n(inside) + " " + kMinus + " " + n(net) : "Profit = " + n(net) + " " + kMinus + " " + n(inside))
                           + " = " + n(pnl) + ".",
                       pnl, {inside, -pnl, debit ? inside + net : net + inside, maxProfit, -maxLoss}, style);
    }
    }
}

OptionsQuestion straddlesMore(Random& rng, int variant);

OptionsQuestion straddles(Random& rng, int variant)
{
    if (variant >= 5)
        return straddlesMore(rng, variant);
    const auto cat = OptionsCategory::Straddles;
    const double call = half(rng, 1.5, 9);
    const double put = half(rng, 1.5, 9);
    const double total = call + put;
    NumberStyle style;
    style.step = 0.5;
    if (variant < 3) {
        const int strike = 5 * rng.uniformInt(8, 36);
        const std::string intro = "You buy the " + i2s(strike) + " straddle: the call for " + n(call) + " and the put for "
                                  + n(put) + ". ";
        const std::string paid = "You paid " + n(call) + " + " + n(put) + " = " + n(total) + " in all.";
        switch (variant) {
        case 0:
            return numeric(rng, cat, intro + "What is the upper breakeven at expiry?",
                           paid + " Above the strike only the call pays, so the stock must rise to " + i2s(strike) + " + "
                               + n(total) + " = " + n(strike + total) + ".",
                           strike + total, {strike + call, strike + put, strike - total, strike + total + 1}, style);
        case 1:
            return numeric(rng, cat, intro + "What is the lower breakeven at expiry?",
                           paid + " Below the strike only the put pays, so the stock must fall to " + i2s(strike) + " "
                               + kMinus + " " + n(total) + " = " + n(strike - total) + ".",
                           strike - total, {strike - put, strike - call, strike + total, strike - total - 1}, style);
        default: {
            const int sign = rng.chance(0.5) ? 1 : -1;
            const int spot = strike + sign * rng.uniformInt(1, 20);
            const double move = std::abs(spot - strike);
            style.allowNegative = true;
            return numeric(rng, cat, intro + "At expiry the stock is at " + i2s(spot) + ". What is your profit?",
                           paid + " At expiry the straddle pays the distance from the strike, " + n(move) + ". Profit = "
                               + n(move) + " " + kMinus + " " + n(total) + " = " + n(move - total) + ".",
                           move - total, {move, move + total, total - move, spot - strike - total}, style);
        }
        }
    }
    const int low = 5 * rng.uniformInt(8, 34);
    const int high = low + 10;
    const std::string intro = "You buy a strangle: the " + i2s(low) + " put for " + n(put) + " and the " + i2s(high)
                              + " call for " + n(call) + ". ";
    const std::string paid = "You paid " + n(total) + " in all.";
    if (variant == 3)
        return numeric(rng, cat, intro + "What is the upper breakeven at expiry?",
                       paid + " Above " + i2s(high) + " only the call pays, so the stock must reach " + i2s(high) + " + "
                           + n(total) + " = " + n(high + total) + ".",
                       high + total, {high + call, low + total, high - total, high + put}, style);
    return numeric(rng, cat, intro + "What is the lower breakeven at expiry?",
                   paid + " Below " + i2s(low) + " only the put pays, so the stock must fall to " + i2s(low) + " " + kMinus
                       + " " + n(total) + " = " + n(low - total) + ".",
                   low - total, {low - put, high - total, low + total, low - call}, style);
}

struct Horizon {
    double years;
    const char* name;
    const char* root; // √T as written in the working
};

OptionsQuestion straddleRuleMore(Random& rng, int variant);

OptionsQuestion straddleRule(Random& rng, int variant)
{
    if (variant >= 2)
        return straddleRuleMore(rng, variant);
    const auto cat = OptionsCategory::StraddleRule;
    static const std::vector<Horizon> horizons = {
        {1.0, "one-year", "1"}, {0.25, "three-month", "0.5"}, {1.0 / 12, "one-month", "0.29"}, {1.0 / 52, "one-week", "0.139"}};
    static const std::vector<double> vols = {0.15, 0.2, 0.25, 0.3, 0.4, 0.5};
    const int spot = 10 * rng.uniformInt(5, 20);
    const double sigma = rng.pick(vols);
    const std::string rule = "The rule of thumb: an at-the-money straddle costs about 0.8 " + kTimes + " " + kSigma + " "
                             + kTimes + " S " + kTimes + " " + kRoot + "T.";
    if (variant == 0) {
        const Horizon& h = rng.pick(horizons);
        const double price = straddleApprox(spot, sigma, h.years);
        NumberStyle style;
        style.grid = price >= 5 ? 0.5 : 0.1;
        style.gap = std::max(style.grid, price * 0.12);
        style.step = std::max(style.gap, price * 0.25);
        const double rounded = std::round(price / style.grid) * style.grid;
        return numeric(rng, cat,
                       "The stock is at " + i2s(spot) + " and implied volatility is " + pct(sigma) + ". Roughly what does the "
                           + h.name + " at-the-money straddle cost?",
                       rule + " Here " + kRoot + "T " + kAbout + " " + h.root + ", so 0.8 " + kTimes + " " + n(sigma) + " "
                           + kTimes + " " + i2s(spot) + " " + kTimes + " " + h.root + " " + kAbout + " " + n(price)
                           + (std::abs(rounded - price) > 0.005 ? ", so about " + n(rounded) : std::string()) + ".",
                       price,
                       {price * 1.25, price * 0.5, 0.8 * sigma * spot * h.years, 0.8 * sigma * spot, price * 2},
                       style);
    }
    const Horizon& h = horizons[static_cast<std::size_t>(rng.uniformInt(0, 1))];
    const double price = straddleApprox(spot, sigma, h.years);
    const double root = std::sqrt(h.years);
    NumberStyle style;
    style.grid = 1;
    style.gap = 3;
    style.step = 5;
    style.suffix = "%";
    return numeric(rng, cat,
                   "The stock is at " + i2s(spot) + " and the " + h.name + " at-the-money straddle costs " + n(price)
                       + ". Roughly what implied volatility is that?",
                   rule + " Turn it round: " + kSigma + " " + kAbout + " straddle / (0.8 " + kTimes + " S " + kTimes + " "
                       + kRoot + "T) = " + n(price) + " / (0.8 " + kTimes + " " + i2s(spot) + " " + kTimes + " " + h.root
                       + ") = " + pct(sigma) + ".",
                   sigma * 100,
                   {100 * price / spot, 100 * price / (0.8 * spot), 100 * price / (0.8 * spot * h.years), sigma * 200,
                    sigma * 50, 100 * price / (0.8 * spot) * root},
                   style);
}

OptionsQuestion deltaMore(Random& rng, int variant);

OptionsQuestion delta(Random& rng, int variant)
{
    if (variant >= 5)
        return deltaMore(rng, variant);
    const auto cat = OptionsCategory::Delta;
    switch (variant) {
    case 0: {
        static const std::vector<double> deltas = {0.2, 0.25, 0.3, 0.4, 0.45, 0.6, 0.7, 0.75, 0.8};
        const int count = 10 * rng.uniformInt(1, 5);
        const double d = rng.pick(deltas);
        const bool calls = rng.chance(0.6);
        const double hedge = count * d;
        NumberStyle style;
        style.step = 1;
        return numeric(rng, cat,
                       calls ? "You buy " + i2s(count) + " calls, each on one share, with delta " + n(d)
                                   + ". How many shares do you sell to be delta neutral?"
                             : "You buy " + i2s(count) + " puts, each on one share, with delta " + kMinus + n(d)
                                   + ". How many shares do you buy to be delta neutral?",
                       std::string(calls ? "Long calls gain when the stock rises: " : "Long puts lose when the stock rises: ")
                           + "the position's delta is " + i2s(count) + " " + kTimes + " " + (calls ? "" : kMinus) + n(d)
                           + " = " + (calls ? "" : kMinus) + n(hedge) + " shares. "
                           + (calls ? "Sell " : "Buy ") + n(hedge) + " shares to cancel it.",
                       hedge, {count * (1 - d), static_cast<double>(count), hedge * 2, hedge / 2}, style);
    }
    case 1: {
        const double callDelta = 0.05 * rng.uniformInt(3, 17);
        NumberStyle style;
        style.allowNegative = true;
        style.step = 0.05;
        return numeric(rng, cat,
                       "A call has delta " + n(callDelta) + ". What is the delta of the put with the same strike and expiry?",
                       "Call delta " + kMinus + " put delta = 1 (from put-call parity: C " + kMinus + " P = S " + kMinus
                           + " K, and S has delta 1). So the put's delta is " + n(callDelta) + " " + kMinus + " 1 = "
                           + n(callDelta - 1) + ".",
                       callDelta - 1, {1 - callDelta, -callDelta, callDelta, callDelta + 1}, style);
    }
    case 2: {
        const int calls = 10 * rng.uniformInt(1, 4);
        const int puts = 10 * rng.uniformInt(1, 4);
        const double callDelta = 0.1 * rng.uniformInt(3, 8);
        const double putDelta = -0.1 * rng.uniformInt(2, 7);
        const bool shortPuts = rng.chance(0.5);
        const int sharesSign = rng.chance(0.5) ? 1 : -1;
        const int shares = sharesSign * 5 * rng.uniformInt(1, 6);
        const double putSide = (shortPuts ? -1 : 1) * puts * putDelta;
        const double total = calls * callDelta + putSide + shares;
        NumberStyle style;
        style.allowNegative = true;
        const std::string sharesText = shares > 0 ? "long " + i2s(shares) + " shares" : "short " + i2s(-shares) + " shares";
        return numeric(rng, cat,
                       "You are long " + i2s(calls) + " calls with delta " + n(callDelta) + ", " + (shortPuts ? "short " : "long ")
                           + i2s(puts) + " puts with delta " + n(putDelta) + ", and " + sharesText
                           + ". What is your total delta, in shares?",
                       "Add up quantity " + kTimes + " delta, with short positions negative. Calls: " + i2s(calls) + " "
                           + kTimes + " " + n(callDelta) + " = " + n(calls * callDelta) + ". Puts: "
                           + (shortPuts ? kMinus : std::string()) + i2s(puts) + " " + kTimes + " " + n(putDelta) + " = "
                           + n(putSide) + ". Shares: " + n(shares) + ". Total " + n(total) + ".",
                       total,
                       {calls * callDelta - putSide + shares, calls * callDelta + putSide, calls * callDelta + std::abs(putSide) + shares,
                        -total},
                       style);
    }
    case 3: {
        const double d = 0.05 * rng.uniformInt(2, 18);
        const double shown = std::abs(d - 0.5) < 1e-9 ? 0.35 : d;
        const bool isPut = rng.chance(0.35);
        NumberStyle style;
        style.grid = 1;
        style.gap = 8; // "roughly": no choice within 8 points of the answer (no 50% against 45%)
        style.step = 10;
        style.suffix = "%";
        return numeric(rng, cat,
                       std::string("A short-dated ") + (isPut ? "put" : "call") + " has delta " + (isPut ? kMinus : std::string())
                           + n(shown) + ". Roughly what is the chance it expires in the money?",
                       "A handy approximation: the size of an option's delta is roughly the chance it ends in the money. "
                       "So about " + pct(shown) + ".",
                       shown * 100, {100 * (1 - shown), 50, 50 * shown, std::min(100.0, 200 * shown)}, style);
    }
    default: {
        const int where = rng.uniformInt(0, 2);
        static const char* const names[] = {"deep in-the-money", "at-the-money", "far out-of-the-money"};
        static const char* const answers[] = {"About 1", "About 0.5", "About 0"};
        static const char* const why[] = {
            "A deep in-the-money call moves almost one for one with the stock: it will almost surely be exercised.",
            "An at-the-money call has delta close to 0.5: it is about as likely to end in the money as not.",
            "A far out-of-the-money call barely moves with the stock: it will almost surely expire worthless."};
        return textChoices(rng, cat,
                           "What is the delta of " + article(names[where]) + " " + names[where] + " call that expires soon?",
                           why[where], answers[where],
                           {"About 1", "About 0.5", "About 0", "About 0.25", "About 0.75", "About " + kMinus + "0.5"});
    }
    }
}

std::string signs(bool gamma, bool theta, bool vega)
{
    const auto s = [](bool plus) { return plus ? std::string("+") : kMinus; };
    return "Gamma " + s(gamma) + ", theta " + s(theta) + ", vega " + s(vega);
}

OptionsQuestion greeksMore(Random& rng, int variant);

OptionsQuestion greeksBounds(Random& rng, int variant)
{
    if (variant >= 2)
        return greeksMore(rng, variant);
    const auto cat = OptionsCategory::GreeksBounds;
    if (variant == 0) {
        static const char* const positions[] = {"a long straddle", "a short straddle", "a long call", "a long put",
                                                "a short put", "a short call", "a long strangle", "a short strangle"};
        const int which = rng.uniformInt(0, 7);
        const bool isLong = std::string(positions[which]).find("long") != std::string::npos;
        std::vector<std::string> wrong;
        for (int g = 0; g < 2; ++g)
            for (int t = 0; t < 2; ++t)
                for (int v = 0; v < 2; ++v)
                    wrong.push_back(signs(g == 1, t == 1, v == 1));
        return textChoices(rng, cat, std::string("What are the signs of gamma, theta and vega for ") + positions[which] + "?",
                           isLong ? "Owning options means long gamma and long vega (you gain from big moves and from "
                                    "higher volatility), paid for with time decay: theta is negative."
                                  : "Selling options is the other side: short gamma and short vega (big moves and rising "
                                    "volatility hurt), but time decay pays you: theta is positive.",
                           signs(isLong, !isLong, isLong), wrong);
    }

    // Which quote breaks a no-arbitrage bound? Same stock, same expiry (unless a quote says), no interest.
    const int spot = 10 * rng.uniformInt(6, 15);
    const int lo = spot - 10, hi = spot + 10;
    const auto callText = [](int k, double price) { return i2s(k) + " call at " + n(price); };
    const auto putText = [](int k, double price) { return i2s(k) + " put at " + n(price); };
    std::vector<std::string> fine = {
        callText(lo, 10 + half(rng, 1, 4)),
        putText(hi, 10 + half(rng, 1, 4)),
        callText(spot, half(rng, 3, 7)),
        putText(lo, half(rng, 0.5, 2)),
        i2s(lo) + " and " + i2s(spot) + " calls at 13 and 6",
        i2s(lo) + ", " + i2s(spot) + ", " + i2s(hi) + " calls at 14, 7, 3",
    };
    struct Bad {
        std::string text;
        std::string why;
    };
    const double over = half(rng, 1, 5);
    const std::vector<Bad> bad = {
        {callText(lo, spot + over), "A call can never cost more than the stock: buying the stock instead is always at least as good."},
        {putText(spot, spot + over), "A put can never cost more than its strike: the most it can ever pay is the strike."},
        {i2s(lo) + " and " + i2s(spot) + " calls at 6 and 8",
         "A call with a higher strike can never cost more: it pays less in every case. Buy the " + i2s(lo) + " call and "
             "sell the " + i2s(spot) + " call for a credit that can never lose."},
        {i2s(lo) + ", " + i2s(spot) + ", " + i2s(hi) + " calls at 14, 9, 2",
         "The butterfly (buy one " + i2s(lo) + " call, sell two " + i2s(spot) + " calls, buy one " + i2s(hi)
             + " call) never pays less than 0, but here it costs 14 " + kMinus + " 18 + 2 = " + kMinus + "2: you are paid to own it."},
        {callText(spot - 20, 15), "The call is below its intrinsic value of " + i2s(spot) + " " + kMinus + " " + i2s(spot - 20)
                                      + " = 20: buy it, sell the stock and exercise."},
        {i2s(lo) + " and " + i2s(spot) + " calls at 20 and 6",
         "Two calls 10 apart can differ in price by at most 10, the most the spread between them can pay."},
        {i2s(spot) + " call at 6 for one month, 5 for three months",
         "With no interest a longer-dated call is worth at least the shorter one with the same strike: it has every "
         "right the short one has, for longer. Buy the three-month call and sell the one-month call."},
        {i2s(lo) + " and " + i2s(spot) + " puts at 2 and 14",
         "Two puts 10 apart can differ in price by at most 10: the put spread between them never pays more than 10."},
        {putText(hi, 5), "The put is below its intrinsic value of " + i2s(hi) + " " + kMinus + " " + i2s(spot)
                             + " = 10: buy it, buy the stock and exercise."},
    };
    const Bad& pick = rng.pick(bad);
    return textChoices(rng, cat,
                       "The stock is at " + i2s(spot) + ", no interest, all options have the same expiry unless a quote says "
                       "otherwise. Which of these prices is impossible without an arbitrage? (Judge each answer on its own.)",
                       pick.why, pick.text, fine);
}

OptionsQuestion payoffMore(Random& rng, int variant)
{
    const auto cat = OptionsCategory::Payoff;
    NumberStyle style;
    style.allowNegative = true;
    switch (variant) {
    case 4: { // covered call
        const int strike = 5 * rng.uniformInt(7, 36);
        const int bought = strike - rng.uniformInt(1, 10);
        const double premium = half(rng, 1, 6);
        const int spot = strike + rng.uniformInt(-15, 15);
        const double owed = callPayoff(spot, strike);
        const double profit = (spot - bought) - owed + premium;
        return numeric(rng, cat,
                       "You bought the stock at " + i2s(bought) + " and sold the " + i2s(strike) + " call for " + n(premium)
                           + ". At expiry the stock is at " + i2s(spot) + ". What is your profit?",
                       "Stock: " + i2s(spot) + " " + kMinus + " " + i2s(bought) + " = " + n(spot - bought) + ". The call you sold costs you "
                           + maxText(spot, strike) + " = " + n(owed) + ". Plus the premium: " + n(spot - bought) + " " + kMinus + " "
                           + n(owed) + " + " + n(premium) + " = " + n(profit) + ".",
                       profit, {spot - bought + premium, (spot - bought) - owed, (spot - bought) + owed + premium, owed, profit - 2 * premium}, style);
    }
    case 5: { // protective put
        const int bought = 5 * rng.uniformInt(8, 36);
        const int strike = bought - 5 * rng.uniformInt(0, 2);
        const double premium = half(rng, 1, 6);
        const int spot = bought + rng.uniformInt(-20, 15);
        const double paid = putPayoff(spot, strike);
        const double profit = (spot - bought) + paid - premium;
        return numeric(rng, cat,
                       "You bought the stock at " + i2s(bought) + " and the " + i2s(strike) + " put for " + n(premium)
                           + ". At expiry the stock is at " + i2s(spot) + ". What is your profit?",
                       "Stock: " + n(spot - bought) + ". The put pays " + maxText(strike, spot) + " = " + n(paid) + ". Less the premium: "
                           + n(spot - bought) + " + " + n(paid) + " " + kMinus + " " + n(premium) + " = " + n(profit) + ".",
                       profit, {spot - bought - premium, (spot - bought) + paid, (spot - bought) - paid - premium, paid - premium, -premium}, style);
    }
    case 6: { // the stock price from the payoff
        const int strike = 5 * rng.uniformInt(7, 36);
        const bool isCall = rng.chance(0.5);
        const int pays = rng.uniformInt(1, 15);
        const int spot = isCall ? strike + pays : strike - pays;
        NumberStyle plain;
        return numeric(rng, cat,
                       "A long " + i2s(strike) + "-strike " + (isCall ? "call" : "put") + " pays " + i2s(pays)
                           + " at expiry. Where is the stock?",
                       std::string(isCall ? "A call pays the amount the stock is above the strike: " + i2s(strike) + " + " + i2s(pays)
                                          : "A put pays the amount the stock is below the strike: " + i2s(strike) + " " + kMinus + " " + i2s(pays))
                           + " = " + i2s(spot) + ".",
                       spot, {static_cast<double>(isCall ? strike - pays : strike + pays), static_cast<double>(pays),
                              static_cast<double>(strike), static_cast<double>(isCall ? strike + 2 * pays : strike - 2 * pays)}, plain);
    }
    default: { // call spread payoff
        const int low = 5 * rng.uniformInt(7, 34);
        const int width = rng.chance(0.5) ? 5 : 10;
        const int high = low + width;
        const int spot = low + rng.uniformInt(-5, width + 8);
        const double payoff = std::min<double>(width, std::max(0, spot - low));
        return numeric(rng, cat,
                       "Long the " + i2s(low) + " call, short the " + i2s(high) + " call; at expiry the stock is at " + i2s(spot)
                           + ". What does the spread pay?",
                       "The long call pays " + maxText(spot, low) + ", the short call costs " + maxText(spot, high)
                           + ": together between 0 and " + i2s(width) + ", here " + n(payoff) + ".",
                       payoff, {static_cast<double>(spot - low), static_cast<double>(width), callPayoff(spot, high),
                                static_cast<double>(high - spot)}, style);
    }
    }
}

OptionsQuestion intrinsicMore(Random& rng, int variant)
{
    const auto cat = OptionsCategory::IntrinsicValue;
    switch (variant) {
    case 3: { // which strike is in the money
        const int spot = 5 * rng.uniformInt(10, 30);
        const bool isCall = rng.chance(0.5);
        const int depth = 5 * rng.uniformInt(1, 3);
        const std::string name = isCall ? " call" : " put";
        const int sign = isCall ? 1 : -1;
        const std::string answer = "The " + i2s(spot - sign * depth) + name;
        std::vector<std::string> wrong;
        for (int k = 0; k < 4; ++k)
            wrong.push_back("The " + i2s(spot + sign * 5 * k) + name);
        return textChoices(rng, cat, "The stock is at " + i2s(spot) + ". Which of these is in the money?",
                           std::string(isCall ? "A call is in the money when its strike is below the stock price; at " + i2s(spot)
                                              : "A put is in the money when its strike is above the stock price; at " + i2s(spot))
                               + " the option is exactly at the money, which is not in the money.",
                           answer, wrong);
    }
    case 4: { // intrinsic value of contracts
        const int contracts = rng.uniformInt(2, 20);
        const int strike = 5 * rng.uniformInt(7, 36);
        const int spot = strike + rng.uniformInt(1, 15);
        const double total = contracts * 100.0 * (spot - strike);
        NumberStyle style;
        style.grid = 1;
        style.step = 100;
        return numeric(rng, cat,
                       "You hold " + i2s(contracts) + " call contracts, each on 100 shares, with strike " + i2s(strike)
                           + ". The stock is at " + i2s(spot) + ". What is their total intrinsic value in dollars?",
                       "Each share is worth " + i2s(spot) + " " + kMinus + " " + i2s(strike) + " = " + i2s(spot - strike) + "; "
                           + i2s(contracts) + " " + kTimes + " 100 shares " + kTimes + " " + i2s(spot - strike) + " = $" + n(total) + ".",
                       total, {contracts * (spot - strike) * 1.0, total * 10, 100.0 * (spot - strike), total / 2}, style);
    }
    default: { // a call below intrinsic value
        const int strike = 5 * rng.uniformInt(7, 36);
        const int spot = strike + rng.uniformInt(3, 15);
        const double gap = half(rng, 0.5, 2.5);
        const double price = (spot - strike) - gap;
        NumberStyle style;
        style.step = 0.5;
        return numeric(rng, cat,
                       "The stock is at " + i2s(spot) + " and the " + i2s(strike) + " call is offered at " + n(price)
                           + ". What riskless profit per share do you make by buying it, selling the stock and exercising?",
                       "Exercising buys the stock at " + i2s(strike) + " to cover the sale at " + i2s(spot) + ": " + i2s(spot - strike)
                           + " in all, for an option that cost " + n(price) + ". Profit " + n(gap) + ".",
                       gap, {static_cast<double>(spot - strike), price, gap * 2, gap + 1}, style);
    }
    }
}

OptionsQuestion parityMore(Random& rng, int variant)
{
    const auto cat = OptionsCategory::PutCallParity;
    const int strike = 5 * rng.uniformInt(8, 36);
    const std::string k = i2s(strike);
    if (variant == 5) { // synthetics
        static const char* const positions[] = {"long the call and short the put", "short the call and long the put",
                                                "long the stock and long the put", "long the stock and short the call"};
        const int which = rng.uniformInt(0, 3);
        const std::vector<std::string> all = {"Long stock at " + k, "Short stock at " + k, "A " + k + " call plus " + k + " in cash",
                                              "A short " + k + " put plus " + k + " in cash"};
        std::vector<std::string> wrong;
        for (int i = 0; i < 4; ++i)
            if (i != which)
                wrong.push_back(all[static_cast<std::size_t>(i)]);
        wrong.push_back("A long " + k + " straddle");
        wrong.push_back(k + " in cash");
        const std::string why[] = {
            "At expiry the call pays above the strike and the short put costs you below it: either way you end up "
            "buying the stock at the strike.",
            "The short call and long put mean you sell the stock at the strike whatever happens.",
            "Put-call parity: S + P = C + K. The stock with a put below it behaves like a call plus cash.",
            "Put-call parity: S " + kMinus + " C = K " + kMinus + " P. A covered call is a short put plus cash."};
        return textChoices(rng, cat,
                           "No interest; the " + k + "-strike options have the same expiry. Being " + positions[which] + " is the same as:",
                           why[which], all[static_cast<std::size_t>(which)], wrong);
    }
    // a straddle priced from the call
    const int spot = strike + rng.uniformInt(-10, 10);
    const double sk = spot - strike;
    const double put = std::max(0.0, -sk) + half(rng, 1, 8);
    const double call = put + sk;
    NumberStyle style;
    style.step = 0.5;
    return numeric(rng, cat,
                   "No interest. The stock is at " + i2s(spot) + " and the " + k + "-strike call costs " + n(call)
                       + ". What does the " + k + " straddle (the call plus the put, same expiry) cost?",
                   "Parity gives the put: P = C " + kMinus + " S + K = " + n(put) + ". Straddle = C + P = 2C " + kMinus + " (S " + kMinus
                       + " K) = " + n(call + put) + ".",
                   call + put, {2 * call, call + sk, 2 * call + sk, call}, style);
}

OptionsQuestion straddlesMore(Random& rng, int variant)
{
    const auto cat = OptionsCategory::Straddles;
    const double call = half(rng, 1.5, 9);
    const double put = half(rng, 1.5, 9);
    const double total = call + put;
    NumberStyle style;
    style.step = 0.5;
    if (variant == 5 || variant == 6) {
        const int strike = 5 * rng.uniformInt(8, 36);
        const std::string intro = "You sell the " + i2s(strike) + " straddle: the call for " + n(call) + " and the put for "
                                  + n(put) + ". ";
        if (variant == 5)
            return numeric(rng, cat, intro + "What is the most you can make?",
                           "You keep the whole premium, " + n(total) + ", if the stock ends exactly at " + i2s(strike) + ".",
                           total, {call, put, 2 * total, std::max(call, put)}, style);
        const int spot = strike + rng.uniformInt(-20, 20);
        const double move = std::abs(spot - strike);
        style.allowNegative = true;
        return numeric(rng, cat, intro + "At expiry the stock is at " + i2s(spot) + ". What is your profit or loss?",
                       "You took in " + n(total) + " and pay out the distance from the strike, " + n(move) + ": " + n(total) + " "
                           + kMinus + " " + n(move) + " = " + n(total - move) + ".",
                       total - move, {move - total, total, total + move, -move}, style);
    }
    if (variant == 7) { // strangle P&L
        const int low = 5 * rng.uniformInt(8, 34);
        const int high = low + 10;
        const int spot = low + rng.uniformInt(-15, 25);
        const double pays = putPayoff(spot, low) + callPayoff(spot, high);
        style.allowNegative = true;
        return numeric(rng, cat,
                       "You buy a strangle: the " + i2s(low) + " put for " + n(put) + " and the " + i2s(high) + " call for " + n(call)
                           + ". At expiry the stock is at " + i2s(spot) + ". What is your profit or loss?",
                       "It pays " + n(pays) + " at " + i2s(spot) + " (nothing between " + i2s(low) + " and " + i2s(high)
                           + "), less the " + n(total) + " paid: " + n(pays - total) + ".",
                       pays - total, {pays, -total, total - pays, pays + total, std::abs(spot - (low + high) / 2.0) - total}, style);
    }
    // the move needed to break even, in percent
    const int strike = 5 * rng.uniformInt(8, 36);
    const double movePct = 100.0 * total / strike;
    style.grid = 0.1;
    style.gap = 0.3;
    style.step = 0.5;
    style.suffix = "%";
    return numeric(rng, cat,
                   "The " + i2s(strike) + " straddle costs " + n(total) + ". By what percentage must the stock move by expiry for a "
                   "buyer to break even?",
                   "It must move by the premium, " + n(total) + ": " + n(total) + " / " + i2s(strike) + " = " + n(std::round(movePct * 10) / 10) + "%.",
                   movePct, {100.0 * call / strike, 200.0 * total / strike, 50.0 * total / strike, total}, style);
}

OptionsQuestion straddleRuleMore(Random& rng, int variant)
{
    const auto cat = OptionsCategory::StraddleRule;
    switch (variant) {
    case 2: { // rule of 16
        static const std::vector<int> vols = {16, 20, 24, 32, 40, 48};
        const int spot = 10 * rng.uniformInt(5, 20);
        const int vol = rng.pick(vols);
        const double move = spot * vol / 1600.0;
        NumberStyle style;
        style.gap = std::max(0.01, move * 0.1);
        style.step = std::max(0.05, move * 0.25);
        return numeric(rng, cat,
                       "The stock is at " + i2s(spot) + " and its volatility is " + i2s(vol) + "% a year. Roughly how far does it move "
                       "in a day (one standard deviation)?",
                       "There are about 256 trading days, and " + kRoot + "256 = 16: daily vol " + kAbout + " " + i2s(vol) + "% / 16 = "
                           + n(vol / 16.0) + "%, so " + n(vol / 16.0) + "% of " + i2s(spot) + " = " + n(move) + ".",
                       move, {spot * vol / 25200.0, spot * vol / 100.0, spot * vol / 1200.0, move * 16 / 100.0 * 16, move * 2}, style);
    }
    case 3: { // scaling with the square root of time
        const int price = rng.uniformInt(2, 10);
        const int which = rng.uniformInt(0, 2);
        static const int months[] = {4, 9};
        NumberStyle style;
        style.grid = 0.1;
        if (which < 2) {
            const int m = months[which];
            const double root = m == 4 ? 2.0 : 3.0;
            style.gap = 0.5;
            return numeric(rng, cat,
                           "The one-month at-the-money straddle costs " + i2s(price) + ". Roughly what does the " + i2s(m)
                               + "-month one cost (same volatility)?",
                           "Straddles grow with " + kRoot + "T: " + kRoot + i2s(m) + " = " + n(root) + ", so about " + i2s(price) + " "
                               + kTimes + " " + n(root) + " = " + n(price * root) + ".",
                           price * root, {price * 1.0 * m, price / root, static_cast<double>(price), price * (m / 2.0)}, style);
        }
        const double week = price * std::sqrt(12.0 / 52.0);
        style.gap = 0.2;
        return numeric(rng, cat,
                       "The one-month at-the-money straddle costs " + i2s(price) + ". Roughly what does the one-week one cost (same volatility)?",
                       "Straddles grow with " + kRoot + "T: a week is about 12/52 of a month, and " + kRoot + "(12/52) " + kAbout
                           + " 0.48, so about " + n(std::round(week * 10) / 10) + ".",
                       week, {price / 4.0, price * 12.0 / 52.0, static_cast<double>(price), price / 2.0 + 1}, style);
    }
    default: { // daily move to annual volatility
        static const std::vector<double> moves = {0.5, 1, 1.5, 2, 2.5, 3};
        const double d = rng.pick(moves);
        NumberStyle style;
        style.grid = 1;
        style.gap = 3;
        style.step = 5;
        style.suffix = "%";
        return numeric(rng, cat,
                       "A stock typically moves about " + n(d) + "% a day (one standard deviation). Roughly what is its annual volatility?",
                       "Annual vol " + kAbout + " daily vol " + kTimes + " " + kRoot + "256 = " + n(d) + "% " + kTimes + " 16 = " + n(16 * d) + "%.",
                       16 * d, {d * 252, d * 12, d * std::sqrt(52.0), d * 100, d * 4}, style);
    }
    }
}

OptionsQuestion deltaMore(Random& rng, int variant)
{
    const auto cat = OptionsCategory::Delta;
    switch (variant) {
    case 5: { // gamma moves delta
        const int deltaTwentieths = rng.uniformInt(4, 12);  // 0.20 .. 0.60
        const int gammaHundredths = rng.uniformInt(1, 10);  // 0.01 .. 0.10
        int move = rng.uniformInt(1, 5);
        // Keep the new delta below 0.95 (in whole hundredths, so no rounding decides it).
        while (move > 1 && deltaTwentieths * 5 + gammaHundredths * move > 95)
            --move;
        const double d = deltaTwentieths * 0.05, g = gammaHundredths * 0.01;
        const double next = d + g * move;
        NumberStyle style;
        style.step = 0.01;
        return numeric(rng, cat,
                       "A call has delta " + n(d) + " and gamma " + n(g) + ". The stock rises " + i2s(move)
                           + ". Roughly what is its delta now?",
                       "Gamma is how much delta changes per 1 the stock moves: " + n(d) + " + " + n(g) + " " + kTimes + " " + i2s(move)
                           + " = " + n(next) + ".",
                       next, {d + g, d - g * move, d * move, g * move}, style);
    }
    case 6: { // delta P&L
        const int count = 10 * rng.uniformInt(1, 10);
        const double d = 0.1 * rng.uniformInt(2, 8);
        const double move = half(rng, 0.5, 3);
        const double pnl = count * d * move;
        NumberStyle style;
        style.step = 1;
        return numeric(rng, cat,
                       "You are long " + i2s(count) + " calls, each on one share, with delta " + n(d) + ". The stock rises " + n(move)
                           + ". Roughly how much do you make?",
                       "Delta is the shares-equivalent: " + i2s(count) + " " + kTimes + " " + n(d) + " = " + n(count * d) + " shares, "
                           + kTimes + " " + n(move) + " = " + n(pnl) + ".",
                       pnl, {count * move, count * d, d * move, count * (1 - d) * move}, style);
    }
    case 7: { // straddle delta
        const double d = 0.05 * rng.uniformInt(6, 14);
        NumberStyle style;
        style.allowNegative = true;
        style.step = 0.05;
        return numeric(rng, cat,
                       "The call in a straddle has delta " + n(d) + ". What is the delta of the straddle (the call plus the put)?",
                       "The put's delta is " + n(d) + " " + kMinus + " 1 = " + n(d - 1) + "; together " + n(d) + " + (" + n(d - 1) + ") = 2 "
                           + kTimes + " " + n(d) + " " + kMinus + " 1 = " + n(2 * d - 1) + ".",
                       2 * d - 1, {1.0, 0.0, 2 * d, 1 - 2 * d, d - 1, d}, style);
    }
    default: { // rebalancing a hedge
        const int count = 10 * rng.uniformInt(2, 10);
        const int before = rng.uniformInt(4, 14);
        int step = rng.uniformInt(-4, 3);
        if (step >= 0)
            ++step; // -4..-1 or 1..4
        const double d1 = 0.05 * before, d2 = 0.05 * (before + step);
        const double trade = count * (d2 - d1);
        NumberStyle style;
        style.allowNegative = true;
        style.step = 1;
        return numeric(rng, cat,
                       "You are long " + i2s(count) + " calls (one share each) and short shares to stay delta neutral. Delta moves from "
                           + n(d1) + " to " + n(d2) + ". How many more shares do you sell? (A negative answer means buy back.)",
                       "The hedge is " + i2s(count) + " " + kTimes + " delta shares short: " + n(count * d1) + " before, " + n(count * d2)
                           + " now, so sell " + n(trade) + ".",
                       trade, {count * d2, count * d1, -trade, count * (d1 + d2)}, style);
    }
    }
}

OptionsQuestion greeksMore(Random& rng, int variant)
{
    const auto cat = OptionsCategory::GreeksBounds;
    switch (variant) {
    case 2: { // definitions
        static const char* const greeks[] = {"Delta", "Gamma", "Theta", "Vega", "Rho"};
        static const char* const meaning[] = {
            "how much an option's price moves for a 1 move in the stock", "how fast an option's delta changes as the stock moves",
            "how much value an option loses as a day passes", "how much an option's price moves for a 1-point change in implied volatility",
            "how much an option's price moves when interest rates change"};
        const int which = rng.uniformInt(0, 4);
        std::vector<std::string> wrong = {"Lambda"};
        for (int i = 0; i < 5; ++i)
            if (i != which)
                wrong.push_back(greeks[i]);
        return textChoices(rng, cat, std::string("Which Greek measures ") + meaning[which] + "?",
                           std::string(greeks[which]) + " is " + meaning[which] + ".", greeks[which], wrong);
    }
    case 3: { // vega
        const double vega = 0.05 * rng.uniformInt(2, 10);
        const int points = rng.uniformInt(2, 5);
        NumberStyle style;
        style.step = 0.05;
        return numeric(rng, cat,
                       "An option has vega " + n(vega) + " (per volatility point). Implied volatility rises " + i2s(points)
                           + " points. Roughly how much does its price rise?",
                       "Vega is the change per point: " + n(vega) + " " + kTimes + " " + i2s(points) + " = " + n(vega * points) + ".",
                       vega * points, {vega, static_cast<double>(points), vega / points, vega * points * 2}, style);
    }
    case 4: { // theta
        const double theta = 0.01 * rng.uniformInt(2, 15);
        const int days = rng.uniformInt(3, 10);
        NumberStyle style;
        style.step = 0.05;
        return numeric(rng, cat,
                       "An option has theta " + kMinus + n(theta) + " a day. Roughly how much value does it lose over " + i2s(days)
                           + " days, if nothing else changes?",
                       "Theta is the loss per day: " + n(theta) + " " + kTimes + " " + i2s(days) + " = " + n(theta * days) + ".",
                       theta * days, {theta, theta * days * 2, theta * std::sqrt(static_cast<double>(days)), theta * (days - 1) + 1}, style);
    }
    default: { // bounds
        const int strike = 5 * rng.uniformInt(8, 30);
        NumberStyle style;
        style.step = 5;
        if (rng.chance(0.5)) {
            const int spot = strike + 5 * rng.uniformInt(-4, 4);
            return numeric(rng, cat,
                           "The stock is at " + i2s(spot) + ". What is the most the " + i2s(strike) + " put could ever be worth?",
                           "A put pays K " + kMinus + " S at most, and S can't go below 0: it is never worth more than its strike, "
                               + i2s(strike) + ".",
                           strike, {static_cast<double>(spot), static_cast<double>(std::abs(strike - spot)), static_cast<double>(strike + spot),
                                    strike / 2.0}, style);
        }
        const int spot = strike + 5 * rng.uniformInt(1, 4);
        return numeric(rng, cat,
                       "No interest. The stock is at " + i2s(spot) + ". What is the least the " + i2s(strike) + " call can be worth?",
                       "Never less than its intrinsic value: you could exercise it at once. " + maxText(spot, strike) + " = "
                           + i2s(spot - strike) + ".",
                       spot - strike, {0.0, static_cast<double>(spot), static_cast<double>(strike), static_cast<double>(spot + strike)}, style);
    }
    }
}

} // namespace

const char* optionsCategoryName(OptionsCategory category)
{
    switch (category) {
    case OptionsCategory::Payoff: return "Payoffs";
    case OptionsCategory::IntrinsicValue: return "Intrinsic & time value";
    case OptionsCategory::PutCallParity: return "Put-call parity";
    case OptionsCategory::Spreads: return "Spreads";
    case OptionsCategory::Straddles: return "Straddles & strangles";
    case OptionsCategory::StraddleRule: return "Straddle rule of thumb";
    case OptionsCategory::Delta: return "Delta & hedging";
    case OptionsCategory::GreeksBounds: return "Greeks & price bounds";
    }
    return "";
}

int optionsCategoryTier(OptionsCategory category)
{
    switch (category) {
    case OptionsCategory::Payoff:
    case OptionsCategory::IntrinsicValue:
        return 1;
    case OptionsCategory::PutCallParity:
    case OptionsCategory::Spreads:
    case OptionsCategory::Straddles:
        return 2;
    default:
        return 3;
    }
}

double callPayoff(double spot, double strike)
{
    return std::max(0.0, spot - strike);
}

double putPayoff(double spot, double strike)
{
    return std::max(0.0, strike - spot);
}

double bsCall(double spot, double strike, double sigma, double years)
{
    const double vol = sigma * std::sqrt(std::max(0.0, years));
    if (vol <= 0 || spot <= 0 || strike <= 0)
        return callPayoff(spot, strike);
    const double d1 = (std::log(spot / strike) + vol * vol / 2) / vol;
    return spot * normalCdf(d1) - strike * normalCdf(d1 - vol);
}

double bsPut(double spot, double strike, double sigma, double years)
{
    return bsCall(spot, strike, sigma, years) - spot + strike;
}

double bsCallDelta(double spot, double strike, double sigma, double years)
{
    const double vol = sigma * std::sqrt(std::max(0.0, years));
    if (vol <= 0 || spot <= 0 || strike <= 0)
        return spot > strike ? 1.0 : 0.0;
    return normalCdf((std::log(spot / strike) + vol * vol / 2) / vol);
}

double straddleApprox(double spot, double sigma, double years)
{
    return 0.8 * sigma * spot * std::sqrt(std::max(0.0, years));
}

std::string formatOptionsNumber(double value)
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

int optionsVariantCount(OptionsCategory category)
{
    switch (category) {
    case OptionsCategory::Payoff: return 8;
    case OptionsCategory::IntrinsicValue: return 6;
    case OptionsCategory::PutCallParity: return 7;
    case OptionsCategory::Spreads: return 19;
    case OptionsCategory::Straddles: return 9;
    case OptionsCategory::StraddleRule: return 5;
    case OptionsCategory::Delta: return 9;
    case OptionsCategory::GreeksBounds: return 6;
    }
    return 1;
}

OptionsQuestion generateOptionsQuestion(Random& rng, OptionsCategory category)
{
    const int variant = rng.uniformInt(0, optionsVariantCount(category) - 1);
    return generateOptionsQuestion(rng, category, variant);
}

OptionsQuestion generateOptionsQuestion(Random& rng, OptionsCategory category, int variant)
{
    OptionsQuestion q;
    switch (category) {
    case OptionsCategory::Payoff: q = payoff(rng, variant); break;
    case OptionsCategory::IntrinsicValue: q = intrinsicValue(rng, variant); break;
    case OptionsCategory::PutCallParity: q = putCallParity(rng, variant); break;
    case OptionsCategory::Spreads: q = spreads(rng, variant); break;
    case OptionsCategory::Straddles: q = straddles(rng, variant); break;
    case OptionsCategory::StraddleRule: q = straddleRule(rng, variant); break;
    case OptionsCategory::Delta: q = delta(rng, variant); break;
    case OptionsCategory::GreeksBounds: q = greeksBounds(rng, variant); break;
    }
    q.variant = variant;
    return q;
}

std::vector<OptionsQuestion> generateOptionsPaper(Random& rng, int count)
{
    count = std::max(0, count);
    const int first = static_cast<int>(std::lround(count * 0.3));
    const int second = static_cast<int>(std::lround(count * 0.4));
    const int sizes[3] = {first, second, count - first - second};
    const std::vector<std::vector<OptionsCategory>> tiers = {
        {OptionsCategory::Payoff, OptionsCategory::IntrinsicValue},
        {OptionsCategory::PutCallParity, OptionsCategory::Spreads, OptionsCategory::Straddles},
        {OptionsCategory::StraddleRule, OptionsCategory::Delta, OptionsCategory::GreeksBounds},
    };
    std::vector<OptionsQuestion> paper;
    std::set<std::pair<int, int>> templates;
    std::set<std::string> texts;
    for (std::size_t t = 0; t < tiers.size(); ++t) {
        std::vector<OptionsCategory> cats = tiers[t];
        rng.shuffle(cats.begin(), cats.end()); // which categories get the odd extra question
        std::vector<OptionsCategory> plan;
        for (int i = 0; i < sizes[t]; ++i)
            plan.push_back(cats[static_cast<std::size_t>(i) % cats.size()]);
        rng.shuffle(plan.begin(), plan.end());
        for (OptionsCategory c : plan) {
            // A template not used yet in this paper, and a text not seen.
            OptionsQuestion q = generateOptionsQuestion(rng, c);
            for (int tries = 0; tries < 20
                                && (templates.count({static_cast<int>(c), q.variant}) > 0 || texts.count(q.text) > 0);
                 ++tries)
                q = generateOptionsQuestion(rng, c);
            templates.insert({static_cast<int>(c), q.variant});
            texts.insert(q.text);
            paper.push_back(std::move(q));
        }
    }
    return paper;
}

} // namespace qp
