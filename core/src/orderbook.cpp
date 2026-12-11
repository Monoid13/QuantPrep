#include "quantcore/orderbook.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <limits>
#include <optional>

namespace qp {

namespace {

const std::string kMinus = "\xE2\x88\x92";  // −
const std::string kTimes = "\xC3\x97";      // ×
const std::string kAbout = "\xE2\x89\x88";  // ≈
const std::string kDivide = "\xC3\xB7";     // ÷
const std::string kCent = "\xC2\xA2";       // ¢

std::string withCommas(long long v)
{
    const bool negative = v < 0;
    std::string digits = std::to_string(std::llabs(v));
    for (int i = static_cast<int>(digits.size()) - 3; i > 0; i -= 3)
        digits.insert(static_cast<std::size_t>(i), ",");
    return (negative ? kMinus : std::string()) + digits;
}

// "$15,256.00"
std::string money(double cents)
{
    const long long c = std::llround(cents);
    const long long a = std::llabs(c);
    const long long frac = a % 100;
    return (c < 0 ? kMinus : std::string()) + "$" + withCommas(a / 100) + "." + static_cast<char>('0' + frac / 10)
           + static_cast<char>('0' + frac % 10);
}

std::string lots(double n)
{
    return withCommas(std::llround(n)) + " lots";
}

std::string price(int cents)
{
    return formatCents(cents);
}

std::string sideWord(Side side)
{
    return side == Side::Buy ? "BUY" : "SELL";
}

Side other(Side side)
{
    return side == Side::Buy ? Side::Sell : Side::Buy;
}

int sizeDraw(Random& rng, int lo = 1, int hi = 15)
{
    return 100 * rng.uniformInt(lo, hi);
}

// ---- Choices ----

struct Style {
    std::function<std::string(double)> label;
    double step = 1.0;                                     // padding when the named mistakes run out
    double lowest = -std::numeric_limits<double>::infinity(); // smallest value allowed as a choice
};

Style priceStyle(int decimals = 2)
{
    Style s;
    s.label = [decimals](double v) { return formatPrice(v, decimals); };
    s.step = decimals == 2 ? 1.0 : decimals == 3 ? 0.1 : 0.25;
    s.lowest = 1.0;
    return s;
}

Style lotStyle()
{
    Style s;
    s.label = [](double v) { return lots(v); };
    s.step = 100;
    s.lowest = 0;
    return s;
}

Style centsStyle()
{
    Style s;
    s.label = [](double v) { return std::to_string(std::llround(v)) + kCent; };
    s.step = 1;
    s.lowest = 1;
    return s;
}

// Formats every choice the same way, drops duplicates after formatting, pads to five and shuffles.
void setChoices(Random& rng, BookQuestion& q, double answer, std::vector<double> mistakes, const Style& style)
{
    const std::string a = style.label(answer);
    std::vector<std::string> wrong;
    const auto tryAdd = [&](double v) {
        if (wrong.size() >= 4 || !std::isfinite(v) || v < style.lowest - 1e-9)
            return;
        const std::string s = style.label(v);
        if (s == a || std::find(wrong.begin(), wrong.end(), s) != wrong.end())
            return;
        wrong.push_back(s);
    };
    rng.shuffle(mistakes.begin(), mistakes.end());
    for (double m : mistakes)
        tryAdd(m);
    for (int k = 1; wrong.size() < 4 && k < 1000; ++k) {
        const double sign = rng.chance(0.5) ? 1.0 : -1.0;
        tryAdd(answer + sign * k * style.step);
        tryAdd(answer - sign * k * style.step);
    }
    q.answer = a;
    q.choices = wrong;
    q.choices.push_back(a);
    rng.shuffle(q.choices.begin(), q.choices.end());
    q.correct = static_cast<int>(std::find(q.choices.begin(), q.choices.end(), a) - q.choices.begin());
}

// ---- Books ----

int spreadFor(Random& rng, int tier)
{
    if (tier == 1 && rng.chance(0.3))
        return rng.uniformInt(2, 4);
    return rng.uniformInt(1, 3);
}

// Four levels a side; from tier 2 there is sometimes a two-tick gap between two levels.
OrderBook randomBook(Random& rng, int tier, int spreadTicks = 0)
{
    if (spreadTicks <= 0)
        spreadTicks = spreadFor(rng, tier);
    const int gap = tier >= 2 && rng.chance(0.25) ? rng.uniformInt(0, 5) : -1;
    OrderBook book;
    int p = rng.uniformInt(1000, 20000);
    for (int i = 0; i < 4; ++i) {
        book.bids.push_back({p, sizeDraw(rng)});
        p -= gap == i ? 2 : 1;
    }
    p = book.bids.front().price + spreadTicks;
    for (int i = 0; i < 4; ++i) {
        book.asks.push_back({p, sizeDraw(rng)});
        p += gap == 3 + i ? 2 : 1;
    }
    return book;
}

std::vector<BookLevel>& sideOf(OrderBook& book, Side side)
{
    return side == Side::Buy ? book.bids : book.asks;
}

const std::vector<BookLevel>& sideOf(const OrderBook& book, Side side)
{
    return side == Side::Buy ? book.bids : book.asks;
}

// True when `a` is a better price than `b` for orders on `side`.
bool better(Side side, int a, int b)
{
    return side == Side::Buy ? a > b : a < b;
}

// Adds resting size at `price` on `side`, keeping the levels sorted. Does not check for a cross.
void rest(OrderBook& book, Side side, int price, int quantity)
{
    if (quantity <= 0)
        return;
    std::vector<BookLevel>& levels = sideOf(book, side);
    auto it = levels.begin();
    while (it != levels.end() && better(side, it->price, price))
        ++it;
    if (it != levels.end() && it->price == price)
        it->size += quantity;
    else
        levels.insert(it, {price, quantity});
}

// ---- Questions about the top of the book ----

enum class Quantity { BestBid, BestAsk, Spread, BidSize, AskSize };

Quantity bestOf(Side side)
{
    return side == Side::Buy ? Quantity::BestBid : Quantity::BestAsk;
}

Quantity sizeOf(Side side)
{
    return side == Side::Buy ? Quantity::BidSize : Quantity::AskSize;
}

std::optional<double> value(const OrderBook& book, Quantity q)
{
    switch (q) {
    case Quantity::BestBid:
        return book.bids.empty() ? std::nullopt : std::optional<double>(book.bids.front().price);
    case Quantity::BestAsk:
        return book.asks.empty() ? std::nullopt : std::optional<double>(book.asks.front().price);
    case Quantity::Spread:
        return book.bids.empty() || book.asks.empty() ? std::nullopt : std::optional<double>(book.spread());
    case Quantity::BidSize:
        return book.bids.empty() ? std::nullopt : std::optional<double>(book.bids.front().size);
    case Quantity::AskSize:
        return book.asks.empty() ? std::nullopt : std::optional<double>(book.asks.front().size);
    }
    return std::nullopt;
}

std::string quantityQuestion(Quantity q)
{
    switch (q) {
    case Quantity::BestBid: return "the best bid";
    case Quantity::BestAsk: return "the best ask";
    case Quantity::Spread: return "the spread (in cents)";
    case Quantity::BidSize: return "the size at the best bid";
    case Quantity::AskSize: return "the size at the best ask";
    }
    return "";
}

Style quantityStyle(Quantity q)
{
    switch (q) {
    case Quantity::BestBid:
    case Quantity::BestAsk: return priceStyle();
    case Quantity::Spread: return centsStyle();
    default: {
        Style s = lotStyle();
        s.lowest = 100;
        return s;
    }
    }
}

double tickOf(Quantity q)
{
    return q == Quantity::BidSize || q == Quantity::AskSize ? 100.0 : 1.0;
}

// "best bid 25.41 × 300, best ask 25.43 × 200, spread 2¢"
std::string topText(const OrderBook& book)
{
    if (book.bids.empty() || book.asks.empty())
        return "";
    return "best bid " + price(book.bestBid()) + " " + kTimes + " " + withCommas(book.bids.front().size) + ", best ask "
           + price(book.bestAsk()) + " " + kTimes + " " + withCommas(book.asks.front().size) + ", spread "
           + std::to_string(book.spread()) + kCent;
}

std::string fillsText(const std::vector<Fill>& fills)
{
    std::string text;
    for (std::size_t i = 0; i < fills.size(); ++i)
        text += (i ? " + " : "") + withCommas(fills[i].size) + " @ " + price(fills[i].price);
    return text;
}

// ---- Events ----

enum class EventKind { Limit, Market, Cancel };

struct BookEvent {
    EventKind kind = EventKind::Limit;
    Side side = Side::Buy;
    int price = 0;
    int quantity = 0;
};

std::string eventText(const BookEvent& e)
{
    switch (e.kind) {
    case EventKind::Limit: return "Limit " + sideWord(e.side) + " " + withCommas(e.quantity) + " @ " + price(e.price);
    case EventKind::Market: return "Market " + sideWord(e.side) + " " + withCommas(e.quantity);
    case EventKind::Cancel:
        return "Cancel " + withCommas(e.quantity) + " of the " + (e.side == Side::Buy ? "bid" : "ask") + " @ " + price(e.price);
    }
    return "";
}

OrderBook applyEvent(const OrderBook& book, const BookEvent& e, std::vector<Fill>* fills = nullptr)
{
    switch (e.kind) {
    case EventKind::Limit: return applyLimit(book, e.side, e.price, e.quantity, fills);
    case EventKind::Market: {
        if (fills)
            *fills = sweep(book, e.side, e.quantity).fills;
        return applyMarket(book, e.side, e.quantity);
    }
    case EventKind::Cancel: return applyCancel(book, e.side, e.price, e.quantity);
    }
    return book;
}

bool marketable(const OrderBook& book, const BookEvent& e)
{
    if (e.kind != EventKind::Limit)
        return false;
    const std::vector<BookLevel>& opposite = sideOf(book, other(e.side));
    return !opposite.empty() && (e.side == Side::Buy ? e.price >= opposite.front().price : e.price <= opposite.front().price);
}

// What one event does, in a sentence or two.
std::string effectText(const OrderBook& before, const BookEvent& e)
{
    std::vector<Fill> fills;
    const OrderBook after = applyEvent(before, e, &fills);
    const std::string own = e.side == Side::Buy ? "bid" : "ask";
    const std::string opp = e.side == Side::Buy ? "ask" : "bid";
    int filled = 0;
    for (const Fill& f : fills)
        filled += f.size;
    switch (e.kind) {
    case EventKind::Limit: {
        if (filled > 0) {
            const std::string left = filled < e.quantity
                                         ? "; the other " + withCommas(e.quantity - filled) + " rest at " + price(e.price)
                                               + " as the new best " + own + "."
                                         : "; nothing is left to rest.";
            const int oppBest = sideOf(before, other(e.side)).front().price;
            return std::string(e.price == oppBest ? "It is priced at the best " : "It is priced through the best ") + opp
                   + ", so it trades first: " + fillsText(fills) + left;
        }
        const std::vector<BookLevel>& levels = sideOf(before, e.side);
        if (levels.empty() || better(e.side, e.price, levels.front().price))
            return "It improves on the best " + own + ", so " + price(e.price) + " is the new best " + own + " with "
                   + withCommas(e.quantity) + " lots.";
        if (e.price == levels.front().price)
            return "It joins the best " + own + " at " + price(e.price) + ", which grows from " + withCommas(levels.front().size)
                   + " to " + withCommas(levels.front().size + e.quantity) + " lots.";
        return "It rests behind the best " + own + ", at " + price(e.price) + ".";
    }
    case EventKind::Market: {
        std::string text = "It takes the " + opp + "s: " + fillsText(fills) + ".";
        const std::vector<BookLevel>& was = sideOf(before, other(e.side));
        const std::vector<BookLevel>& now = sideOf(after, other(e.side));
        if (!was.empty() && !now.empty() && now.front().price != was.front().price)
            text += " The new best " + opp + " is " + price(now.front().price) + ".";
        return text;
    }
    case EventKind::Cancel: {
        const std::vector<BookLevel>& was = sideOf(before, e.side);
        int size = 0;
        for (const BookLevel& l : was)
            if (l.price == e.price)
                size = l.size;
        if (e.quantity >= size)
            return "It removes all " + withCommas(size) + " lots at " + price(e.price) + ", so that level is gone.";
        return "It takes " + withCommas(e.quantity) + " of the " + withCommas(size) + " lots at " + price(e.price) + " away, leaving "
               + withCommas(size - e.quantity) + ".";
    }
    }
    return "";
}

// The ladder may show only the top three levels a side, so a sequence of events must be playable on those
// alone: every cancel hits a level that is shown, no order trades past the shown depth, and the top of the book
// ends up the same as on the full book.
bool readableFromTopThree(const OrderBook& start, const std::vector<BookEvent>& events, const OrderBook& end)
{
    if (!end.valid())
        return false;
    OrderBook shown = start;
    if (shown.bids.size() > 3)
        shown.bids.resize(3);
    if (shown.asks.size() > 3)
        shown.asks.resize(3);
    for (const BookEvent& e : events) {
        if (e.kind == EventKind::Cancel) {
            const std::vector<BookLevel>& levels = sideOf(shown, e.side);
            const bool found = std::any_of(levels.begin(), levels.end(), [&](const BookLevel& l) {
                return l.price == e.price && l.size >= e.quantity;
            });
            if (!found)
                return false;
        }
        shown = applyEvent(shown, e);
        if (!shown.valid())
            return false;
    }
    return shown.bestBid() == end.bestBid() && shown.bestAsk() == end.bestAsk()
           && shown.bids.front().size == end.bids.front().size && shown.asks.front().size == end.asks.front().size;
}

// A random order that keeps the book valid. `crossing` makes it a marketable limit order.
BookEvent randomEvent(Random& rng, const OrderBook& book, bool crossing)
{
    BookEvent e;
    e.side = rng.chance(0.5) ? Side::Buy : Side::Sell;
    const std::vector<BookLevel>& own = sideOf(book, e.side);
    const std::vector<BookLevel>& opp = sideOf(book, other(e.side));
    const int dir = e.side == Side::Buy ? 1 : -1; // towards the other side
    if (crossing) {
        e.kind = EventKind::Limit;
        const int reach = opp.size() > 1 && rng.chance(0.4) ? 1 : 0;
        e.price = opp[static_cast<std::size_t>(reach)].price;
        int available = 0;
        for (const BookLevel& l : opp)
            if (e.side == Side::Buy ? l.price <= e.price : l.price >= e.price)
                available += l.size;
        e.quantity = available + sizeDraw(rng, 1, 5);
        return e;
    }
    switch (rng.uniformInt(0, 2)) {
    case 0: {
        e.kind = EventKind::Limit;
        // Anywhere from two ticks behind the best to one tick short of the other side.
        const int lo = own.front().price - 2 * dir;
        const int hi = opp.front().price - dir;
        e.price = rng.uniformInt(std::min(lo, hi), std::max(lo, hi));
        e.quantity = sizeDraw(rng, 1, 10);
        return e;
    }
    case 1: {
        e.kind = EventKind::Market;
        // Never more than the top two levels, and always leave something on that side.
        const int depth = opp[0].size + (opp.size() > 1 ? opp[1].size : 0) - 100;
        e.quantity = depth >= 100 ? 100 * rng.uniformInt(1, depth / 100) : 0;
        return e;
    }
    default: {
        e.kind = EventKind::Cancel;
        const int level = rng.uniformInt(0, std::min(2, static_cast<int>(own.size()) - 1));
        const BookLevel& l = own[static_cast<std::size_t>(level)];
        e.price = l.price;
        e.quantity = rng.chance(0.4) ? l.size : 100 * rng.uniformInt(1, std::max(1, l.size / 100));
        return e;
    }
    }
}

// ---- Categories ----

BookQuestion base(BookCategory category)
{
    BookQuestion q;
    q.category = category;
    q.tier = bookCategoryTier(category);
    return q;
}

BookQuestion spreadMid(Random& rng)
{
    BookQuestion q = base(BookCategory::SpreadMid);
    q.book = randomBook(rng, 1);
    const OrderBook& b = q.book;
    const int bid = b.bestBid(), ask = b.bestAsk(), s = b.spread();
    const std::string sides = "The best bid is the highest price a buyer is showing: " + price(bid) + " for "
                              + withCommas(b.bids[0].size) + " lots. The best ask is the lowest price a seller is showing: "
                              + price(ask) + " for " + withCommas(b.asks[0].size) + " lots.";
    switch (rng.uniformInt(0, 3)) {
    case 0:
        q.text = "What is the best bid?";
        q.explanation = sides;
        setChoices(rng, q, bid, {double(ask), double(b.bids[1].price), double(bid + 1), double(b.asks[1].price), double(bid - 1)}, priceStyle());
        break;
    case 1:
        q.text = "What is the best ask?";
        q.explanation = sides;
        setChoices(rng, q, ask, {double(bid), double(b.asks[1].price), double(ask - 1), double(b.bids[1].price), double(ask + 1)}, priceStyle());
        break;
    case 2:
        q.text = "What is the spread, in cents?";
        q.explanation = sides + " Spread = " + price(ask) + " " + kMinus + " " + price(bid) + " = $" + formatPrice(s, 2) + " = "
                        + std::to_string(s) + kCent + ".";
        setChoices(rng, q, s, {double(s + 1), double(s - 1), double(2 * s), double(b.asks[1].price - b.bids[1].price)}, centsStyle());
        break;
    default: {
        const int decimals = s % 2 == 0 ? 2 : 3;
        const double mid = b.mid();
        q.text = "What is the mid price?";
        q.explanation = sides + " Mid = (" + price(bid) + " + " + price(ask) + ") " + kDivide + " 2 = " + formatPrice(mid, decimals) + ".";
        setChoices(rng, q, mid,
                   {mid + 1, mid - 1, (b.bids[1].price + b.asks[1].price) / 2.0, double(bid), double(ask), mid + 0.5, mid - 0.5},
                   priceStyle(decimals));
    }
    }
    return q;
}

BookQuestion singleEvent(Random& rng)
{
    BookQuestion q = base(BookCategory::SingleEvent);
    const int kind = rng.uniformInt(0, 4);
    const Side side = rng.chance(0.5) ? Side::Buy : Side::Sell; // the side of the book the event changes
    q.book = randomBook(rng, 1, kind == 0 ? rng.uniformInt(2, 4) : 0);
    OrderBook& b = q.book;
    std::vector<BookLevel>& own = sideOf(b, side);
    if (own[0].size < 200)
        own[0].size = sizeDraw(rng, 2, 15);
    const std::vector<BookLevel>& opp = sideOf(b, other(side));
    const int dir = side == Side::Buy ? 1 : -1;

    BookEvent e, mirror;
    std::vector<Quantity> asks;
    switch (kind) {
    case 0: // a limit order inside the spread
        e = {EventKind::Limit, side, own[0].price + dir * rng.uniformInt(1, b.spread() - 1), sizeDraw(rng, 1, 10)};
        mirror = {EventKind::Limit, other(side), e.price, e.quantity};
        asks = {bestOf(side), Quantity::Spread, sizeOf(side)};
        break;
    case 1: // the whole best level cancels
        e = {EventKind::Cancel, side, own[0].price, own[0].size};
        mirror = {EventKind::Cancel, other(side), opp[0].price, opp[0].size};
        asks = {bestOf(side), Quantity::Spread, sizeOf(side)};
        break;
    case 2: // a market order for exactly the best level on the other side
        e = {EventKind::Market, other(side), 0, own[0].size};
        mirror = {EventKind::Market, side, 0, own[0].size};
        asks = {bestOf(side), Quantity::Spread, sizeOf(side)};
        break;
    case 3: // a market order smaller than the best level
        e = {EventKind::Market, other(side), 0, 100 * rng.uniformInt(1, own[0].size / 100 - 1)};
        mirror = {EventKind::Market, side, 0, e.quantity};
        asks = {sizeOf(side), sizeOf(side), bestOf(side)};
        break;
    default: // a limit order joining the best level
        e = {EventKind::Limit, side, own[0].price, sizeDraw(rng, 1, 10)};
        mirror = {EventKind::Limit, other(side), opp[0].price, e.quantity};
        asks = {sizeOf(side), sizeOf(side), bestOf(side)};
        break;
    }
    const Quantity asked = rng.pick(asks);
    const OrderBook after = applyEvent(b, e);
    const OrderBook wrongSide = applyEvent(b, mirror);
    q.events = {"1. " + eventText(e)};
    q.text = "This order arrives. What is " + quantityQuestion(asked) + " now?";
    q.explanation = effectText(b, e) + " Now: " + topText(after) + ".";
    const double answer = *value(after, asked);
    std::vector<double> mistakes = {answer + tickOf(asked), answer - tickOf(asked)};
    for (const OrderBook* alt : {static_cast<const OrderBook*>(&b), &wrongSide})
        if (const auto v = value(*alt, asked))
            mistakes.push_back(*v);
    if (asked == Quantity::BidSize || asked == Quantity::AskSize) {
        mistakes.push_back(e.quantity);
        mistakes.push_back(own[0].size + e.quantity);
        mistakes.push_back(own[0].size);
        mistakes.push_back(own[1].size);
    } else if (asked == Quantity::Spread) {
        mistakes.push_back(b.spread());
    } else {
        mistakes.push_back(own[1].price);
        mistakes.push_back(opp[0].price);
    }
    setChoices(rng, q, answer, mistakes, quantityStyle(asked));
    return q;
}

// A market order that trades through `last` + 1 levels and ends partway into the last one.
int sweepQuantity(Random& rng, OrderBook& book, Side aggressor, int last)
{
    std::vector<BookLevel>& levels = sideOf(book, other(aggressor));
    if (levels[static_cast<std::size_t>(last)].size < 200)
        levels[static_cast<std::size_t>(last)].size = sizeDraw(rng, 2, 15);
    int qty = 0;
    for (int i = 0; i < last; ++i)
        qty += levels[static_cast<std::size_t>(i)].size;
    return qty + 100 * rng.uniformInt(1, levels[static_cast<std::size_t>(last)].size / 100 - 1);
}

// "200 @ 25.42 + 300 @ 25.43 = 500 lots for $12,713.00; ÷ 500 = 25.426"
std::string vwapWorking(const SweepResult& r, int decimals = 3)
{
    double notional = 0;
    for (const Fill& f : r.fills)
        notional += static_cast<double>(f.price) * f.size;
    const bool exact = std::abs(std::round(r.vwap * std::pow(10.0, decimals - 2)) - r.vwap * std::pow(10.0, decimals - 2)) < 1e-9;
    return fillsText(r.fills) + " = " + withCommas(r.filled) + " lots for " + money(notional) + "; " + kDivide + " "
           + withCommas(r.filled) + " " + (exact ? "=" : kAbout) + " " + formatPrice(r.vwap, decimals);
}

BookQuestion sweepQuestion(Random& rng)
{
    BookQuestion q = base(BookCategory::Sweep);
    q.book = randomBook(rng, 2);
    const Side side = rng.chance(0.5) ? Side::Buy : Side::Sell;
    const int last = rng.uniformInt(1, 2);
    const int qty = sweepQuantity(rng, q.book, side, last);
    const OrderBook& b = q.book;
    const std::vector<BookLevel>& levels = sideOf(b, other(side));
    const std::string opp = side == Side::Buy ? "ask" : "bid";
    const SweepResult r = sweep(b, side, qty);
    q.events = {"1. Market " + sideWord(side) + " " + withCommas(qty)};
    const std::string intro = "A market " + sideWord(side) + " order for " + withCommas(qty) + " lots arrives. ";
    const auto at = [&](int i) { return static_cast<double>(levels[static_cast<std::size_t>(i)].price); };
    switch (rng.uniformInt(0, 3)) {
    case 0: {
        q.text = intro + "What is its average fill price?";
        q.explanation = "It takes the " + opp + "s from the best outward: " + vwapWorking(r) + ".";
        double simple = 0;
        for (const Fill& f : r.fills)
            simple += f.price;
        simple /= static_cast<double>(r.fills.size());
        std::vector<double> mistakes = {simple, at(0), at(last), sweep(b, side, qty - r.fills.back().size + levels[static_cast<std::size_t>(last)].size).vwap};
        const SweepResult wrong = sweep(b, other(side), qty);
        if (wrong.filled == qty)
            mistakes.push_back(wrong.vwap);
        setChoices(rng, q, r.vwap, mistakes, priceStyle(3));
        break;
    }
    case 1:
        q.text = intro + (side == Side::Buy ? "What is the highest (last) price it pays?" : "What is the lowest (last) price it gets?");
        q.explanation = "It takes the " + opp + "s from the best outward: " + fillsText(r.fills) + ". The last fill is at "
                        + price(r.lastPrice) + ".";
        setChoices(rng, q, r.lastPrice, {at(0), at(last - 1), at(last + 1), std::round(r.vwap), double(sideOf(b, side)[0].price)}, priceStyle());
        break;
    case 2:
        q.text = intro + "At how many price levels does it trade?";
        q.explanation = "It takes the " + opp + "s from the best outward: " + fillsText(r.fills) + ". That is "
                        + std::to_string(r.fills.size()) + " levels.";
        {
            Style s;
            s.label = [](double v) { return std::to_string(std::llround(v)); };
            s.lowest = 1;
            setChoices(rng, q, static_cast<double>(r.fills.size()), {double(last), double(last + 2), 1, 4}, s);
        }
        break;
    default: {
        const OrderBook after = applyMarket(b, side, qty);
        const int left = sideOf(after, other(side))[0].size;
        q.text = intro + "What is the best " + opp + " afterwards?";
        q.explanation = "It takes the " + opp + "s from the best outward: " + fillsText(r.fills) + ". The " + price(r.lastPrice)
                        + " level keeps " + withCommas(left) + " of its " + withCommas(levels[static_cast<std::size_t>(last)].size)
                        + " lots, so it is the new best " + opp + ".";
        const double ans = r.lastPrice;
        setChoices(rng, q, ans, {at(last + 1), at(last - 1), at(0), ans + (side == Side::Buy ? 1 : -1), ans - (side == Side::Buy ? 1 : -1)}, priceStyle());
    }
    }
    return q;
}

BookQuestion micropriceQuestion(Random& rng)
{
    BookQuestion q = base(BookCategory::Microprice);
    struct Ratio {
        int p, q;
    };
    static const std::vector<Ratio> ratios = {{1, 5}, {1, 4}, {1, 3}, {2, 5}, {1, 2}, {3, 5}, {2, 3}, {3, 4}, {4, 5}};
    const Ratio ratio = rng.pick(ratios);
    q.book = randomBook(rng, 2, ratio.q == 3 ? 3 : rng.uniformInt(1, 3));
    OrderBook& b = q.book;
    const int m = rng.uniformInt(1, 15 / std::max(ratio.p, ratio.q - ratio.p));
    b.bids[0].size = 100 * ratio.p * m;
    b.asks[0].size = 100 * (ratio.q - ratio.p) * m;
    const int bid = b.bestBid(), ask = b.bestAsk();
    const double bs = b.bids[0].size, as = b.asks[0].size, total = bs + as;
    const std::string sizes = "Top of book: " + price(bid) + " " + kTimes + " " + withCommas(b.bids[0].size) + " bid, " + price(ask)
                              + " " + kTimes + " " + withCommas(b.asks[0].size) + " offered.";
    if (rng.chance(0.6)) {
        const double mp = microprice(b);
        const int decimals = std::abs(mp * 10 - std::round(mp * 10)) < 1e-6 ? 3 : 4;
        q.text = "What is the microprice?";
        const std::string lean = bs == as ? " The sizes are equal, so it is the mid."
                                 : bs > as ? " The bid has more size, so the fair price leans toward the ask."
                                           : " The ask has more size, so the fair price leans toward the bid.";
        q.explanation = sizes + " Microprice = (bid " + kTimes + " ask size + ask " + kTimes + " bid size) " + kDivide + " total = ("
                        + price(bid) + " " + kTimes + " " + withCommas(b.asks[0].size) + " + " + price(ask) + " " + kTimes + " "
                        + withCommas(b.bids[0].size) + ") " + kDivide + " " + withCommas(static_cast<long long>(total)) + " = "
                        + formatPrice(mp, decimals) + "." + lean;
        setChoices(rng, q, mp, {(bid * bs + ask * as) / total, b.mid(), double(bid), double(ask)}, priceStyle(decimals));
    } else {
        const int decimals = ratio.q == 3 ? 1 : 0;
        const double imb = 100 * bs / total;
        q.text = "What is the top-of-book imbalance, bid size " + kDivide + " (bid size + ask size)?";
        q.explanation = sizes + " Imbalance = " + withCommas(b.bids[0].size) + " " + kDivide + " (" + withCommas(b.bids[0].size) + " + "
                        + withCommas(b.asks[0].size) + ") = " + formatPrice(imb * 100, decimals) + "%. Above 50% means more "
                        "size bidding than offered.";
        Style s;
        s.label = [decimals](double v) { return formatPrice(v * 100, decimals) + "%"; };
        s.step = 5;
        s.lowest = 0;
        setChoices(rng, q, imb, {100 * as / total, 100 * bs / as, 50, 100 * as / bs}, s);
    }
    return q;
}

BookQuestion queueQuestion(Random& rng)
{
    BookQuestion q = base(BookCategory::Queue);
    q.book = randomBook(rng, 2);
    const Side side = rng.chance(0.5) ? Side::Buy : Side::Sell;
    std::vector<BookLevel>& own = sideOf(q.book, side);
    const int x = sizeDraw(rng, 4, 15);
    own[0].size = x;
    const int p = own[0].price;
    const int t = 100 * rng.uniformInt(1, x / 100 - 3);
    const int c = 100 * rng.uniformInt(1, (x - t) / 100 - 1);
    const int y = sizeDraw(rng, 1, 10);
    const bool trap = rng.chance(0.5);
    const int behind = trap ? sizeDraw(rng, 1, 5) : 0;
    const int ahead = x - t - c;
    const std::string where = side == Side::Buy ? "bid" : "ask";
    q.text = "You join the " + where + " at " + price(p) + " with " + withCommas(y) + " lots, behind the " + withCommas(x)
             + " lots already there. Then " + withCommas(t) + " lots trade at " + price(p) + (trap ? ", " : " and ") + withCommas(c)
             + " lots ahead of you cancel" + (trap ? ", and " + withCommas(behind) + " lots that joined behind you cancel" : "") + ". ";
    std::string working = "Price-time priority: trades fill the queue from the front, so only orders ahead of you matter. "
                          + withCommas(x) + " ahead " + kMinus + " " + withCommas(t) + " traded " + kMinus + " " + withCommas(c)
                          + " cancelled = " + withCommas(ahead) + " ahead.";
    if (trap)
        working += " The " + withCommas(behind) + " lots that cancelled were behind you, so they do not move you up.";
    if (rng.chance(0.5)) {
        q.text += "How many lots are ahead of you now?";
        q.explanation = working;
        setChoices(rng, q, ahead, {double(x - t), double(x - c), double(ahead - (trap ? behind : 100)), double(ahead + y), double(x)}, lotStyle());
    } else {
        q.text += "How many more lots must trade at " + price(p) + " before your order is completely filled?";
        q.explanation = working + " Then your own " + withCommas(y) + " must trade too: " + withCommas(ahead) + " + "
                        + withCommas(y) + " = " + withCommas(ahead + y) + ".";
        setChoices(rng, q, ahead + y, {double(ahead), double(x - t + y), double(x - c + y), double(ahead + y - (trap ? behind : 100)), double(x + y)},
                   lotStyle());
    }
    return q;
}

BookQuestion multiEvent(Random& rng)
{
    BookQuestion q = base(BookCategory::MultiEvent);
    const bool withCrossing = rng.chance(0.5);
    for (int attempt = 0; attempt < 200; ++attempt) {
        q.book = randomBook(rng, 3);
        const int count = rng.uniformInt(2, 3);
        const int crossingAt = withCrossing ? rng.uniformInt(0, count - 1) : -1;
        std::vector<BookEvent> events;
        OrderBook book = q.book;
        bool ok = true;
        for (int i = 0; i < count && ok; ++i) {
            const BookEvent e = randomEvent(rng, book, i == crossingAt);
            if (e.quantity <= 0 || (i == crossingAt) != marketable(book, e)) {
                ok = false;
                break;
            }
            book = applyEvent(book, e);
            ok = book.valid();
            events.push_back(e);
        }
        if (!ok || !readableFromTopThree(q.book, events, book))
            continue;

        const std::vector<Quantity> all = {Quantity::BestBid, Quantity::BestAsk, Quantity::Spread, Quantity::BidSize, Quantity::AskSize};
        const Quantity asked = rng.pick(all);
        const double answer = *value(book, asked);
        std::vector<double> mistakes = {answer + tickOf(asked), answer - tickOf(asked)};
        const auto run = [&](const std::vector<BookEvent>& list, bool restOnly) {
            OrderBook b = q.book;
            for (const BookEvent& e : list) {
                if (restOnly && marketable(b, e))
                    rest(b, e.side, e.price, e.quantity);
                else
                    b = applyEvent(b, e);
            }
            return value(b, asked);
        };
        for (std::size_t skip = 0; skip < events.size(); ++skip) {
            std::vector<BookEvent> fewer = events;
            fewer.erase(fewer.begin() + static_cast<std::ptrdiff_t>(skip));
            if (const auto v = run(fewer, false))
                mistakes.push_back(*v);
        }
        if (withCrossing)
            if (const auto v = run(events, true))
                mistakes.push_back(*v);
        std::vector<BookEvent> reversed(events.rbegin(), events.rend());
        if (const auto v = run(reversed, false))
            mistakes.push_back(*v);
        if (const auto v = value(q.book, asked))
            mistakes.push_back(*v);

        std::string working;
        OrderBook b = q.book;
        for (std::size_t i = 0; i < events.size(); ++i) {
            q.events.push_back(std::to_string(i + 1) + ". " + eventText(events[i]));
            working += (i ? " " : "") + std::to_string(i + 1) + ". " + effectText(b, events[i]);
            b = applyEvent(b, events[i]);
        }
        q.text = "These orders arrive in turn. What is " + quantityQuestion(asked) + " after all of them?";
        q.explanation = working + " Now: " + topText(book) + ".";
        setChoices(rng, q, answer, mistakes, quantityStyle(asked));
        return q;
    }
    return spreadMid(rng); // not reached in practice
}

BookQuestion slippage(Random& rng)
{
    BookQuestion q = base(BookCategory::Slippage);
    q.book = randomBook(rng, 3);
    const Side side = rng.chance(0.5) ? Side::Buy : Side::Sell;
    const int qty = sweepQuantity(rng, q.book, side, rng.uniformInt(1, 2));
    const OrderBook& b = q.book;
    const SweepResult r = sweep(b, side, qty);
    const double sign = side == Side::Buy ? 1.0 : -1.0;
    const bool vsMid = rng.chance(0.6);
    const double mid = b.mid();
    const double touch = side == Side::Buy ? b.bestAsk() : b.bestBid();
    const double near = side == Side::Buy ? b.bestBid() : b.bestAsk(); // the other side's best
    const double ref = vsMid ? mid : touch;
    double cost = 0, costOther = 0;
    for (const Fill& f : r.fills) {
        cost += sign * (f.price - ref) * f.size;
        costOther += sign * (f.price - (vsMid ? touch : mid)) * f.size;
    }
    const std::string refName = vsMid ? "the mid" : side == Side::Buy ? "the best ask when you arrived" : "the best bid when you arrived";
    q.events = {"1. Market " + sideWord(side) + " " + withCommas(qty)};
    q.text = std::string(side == Side::Buy ? "You buy " : "You sell ") + withCommas(qty) + " lots with a market order. What is your total "
             + "cost against " + refName + ", in dollars?";
    const int refDecimals = std::abs(ref - std::round(ref)) > 1e-9 ? 3 : 2;
    std::string working = (vsMid ? "Mid = (" + price(b.bestBid()) + " + " + price(b.bestAsk()) + ") " + kDivide + " 2 = " + formatPrice(mid, refDecimals)
                                 : "The " + std::string(side == Side::Buy ? "best ask" : "best bid") + " was " + price(static_cast<int>(touch)))
                          + ". The fills are " + fillsText(r.fills) + ". Cost = ";
    for (std::size_t i = 0; i < r.fills.size(); ++i) {
        const Fill& f = r.fills[i];
        working += (i ? " + " : "") + withCommas(f.size) + " " + kTimes + " " + formatPrice(sign * (f.price - ref), refDecimals);
    }
    working += " = " + money(cost) + ".";
    q.explanation = working;
    Style s;
    s.label = [](double v) { return money(v); };
    s.step = 100;
    s.lowest = 1;
    setChoices(rng, q, cost,
               {b.spread() / 2.0 * qty, costOther, cost / qty, sign * (r.vwap - near) * qty}, s);
    return q;
}

BookQuestion tapeQuestion(Random& rng)
{
    BookQuestion q = base(BookCategory::Tape);
    q.book = randomBook(rng, 3);
    const OrderBook& b = q.book;
    const int prints = rng.uniformInt(5, 6);
    for (int i = 0; i < prints; ++i) {
        const bool buy = rng.chance(0.5);
        const std::vector<BookLevel>& levels = buy ? b.asks : b.bids;
        q.tape.push_back({levels[rng.chance(0.25) ? 1u : 0u].price, sizeDraw(rng, 1, 10), buy});
    }
    int buys = 0, sells = 0, volume = 0;
    double simple = 0;
    std::vector<TapePrint> buyPrints, sellPrints;
    for (const TapePrint& t : q.tape) {
        (t.buyerInitiated ? buys : sells) += t.size;
        volume += t.size;
        simple += t.price;
        (t.buyerInitiated ? buyPrints : sellPrints).push_back(t);
    }
    simple /= static_cast<double>(q.tape.size());
    const std::string intro = "The last " + std::to_string(prints) + " trades, oldest first (B = buyer-initiated, lifted the ask; "
                              "S = seller-initiated, hit the bid). ";
    switch (rng.uniformInt(0, 2)) {
    case 0: {
        const double vwap = tapeVwap(q.tape);
        double notional = 0;
        std::string parts;
        for (std::size_t i = 0; i < q.tape.size(); ++i) {
            notional += static_cast<double>(q.tape[i].price) * q.tape[i].size;
            parts += (i ? " + " : "") + withCommas(q.tape[i].size) + " @ " + price(q.tape[i].price);
        }
        const bool exact = std::abs(vwap * 10 - std::round(vwap * 10)) < 1e-9;
        q.text = intro + "What is their volume-weighted average price?";
        q.explanation = parts + " = " + withCommas(volume) + " lots for " + money(notional) + "; " + kDivide + " " + withCommas(volume) + " "
                        + (exact ? "=" : kAbout) + " " + formatPrice(vwap, 3) + ". A simple average of the prices would ignore the sizes.";
        std::vector<double> mistakes = {simple, b.mid(), double(q.tape.back().price)};
        if (!buyPrints.empty())
            mistakes.push_back(tapeVwap(buyPrints));
        if (!sellPrints.empty())
            mistakes.push_back(tapeVwap(sellPrints));
        setChoices(rng, q, vwap, mistakes, priceStyle(3));
        break;
    }
    case 1: {
        const int net = buys - sells;
        q.text = intro + "What is the net aggressive volume, buyer-initiated minus seller-initiated?";
        q.explanation = "Buyer-initiated " + withCommas(buys) + " " + kMinus + " seller-initiated " + withCommas(sells) + " = "
                        + (net > 0 ? "+" : "") + withCommas(net) + (net > 0 ? ": buyers were the more aggressive side." : net < 0 ? ": sellers were the more aggressive side." : ": balanced.");
        Style s;
        s.label = [](double v) {
            const long long n = std::llround(v);
            return (n > 0 ? "+" : "") + withCommas(n);
        };
        s.step = 100;
        setChoices(rng, q, net, {double(volume), double(-net), double(buys), double(sells), double(-volume)}, s);
        break;
    }
    default: {
        q.text = intro + "What was the price of the last trade?";
        q.explanation = "The tape is oldest first, so the last trade is the final print: " + std::string(q.tape.back().buyerInitiated ? "B " : "S ")
                        + withCommas(q.tape.back().size) + " @ " + price(q.tape.back().price) + ".";
        setChoices(rng, q, q.tape.back().price,
                   {double(q.tape.front().price), std::round(tapeVwap(q.tape)), double(b.bestBid()), double(b.bestAsk()), double(b.asks[1].price),
                    double(b.bids[1].price)},
                   priceStyle());
    }
    }
    return q;
}

BookQuestion generate(Random& rng, BookCategory category)
{
    switch (category) {
    case BookCategory::SpreadMid: return spreadMid(rng);
    case BookCategory::SingleEvent: return singleEvent(rng);
    case BookCategory::Sweep: return sweepQuestion(rng);
    case BookCategory::Microprice: return micropriceQuestion(rng);
    case BookCategory::Queue: return queueQuestion(rng);
    case BookCategory::MultiEvent: return multiEvent(rng);
    case BookCategory::Slippage: return slippage(rng);
    case BookCategory::Tape: return tapeQuestion(rng);
    }
    return spreadMid(rng);
}

} // namespace

int OrderBook::bestBid() const
{
    return bids.empty() ? 0 : bids.front().price;
}

int OrderBook::bestAsk() const
{
    return asks.empty() ? 0 : asks.front().price;
}

int OrderBook::spread() const
{
    return bestAsk() - bestBid();
}

double OrderBook::mid() const
{
    return (bestBid() + bestAsk()) / 2.0;
}

bool OrderBook::valid() const
{
    if (bids.empty() || asks.empty() || bestBid() >= bestAsk())
        return false;
    for (std::size_t i = 0; i < bids.size(); ++i)
        if (bids[i].size <= 0 || bids[i].price <= 0 || (i > 0 && bids[i].price >= bids[i - 1].price))
            return false;
    for (std::size_t i = 0; i < asks.size(); ++i)
        if (asks[i].size <= 0 || (i > 0 && asks[i].price <= asks[i - 1].price))
            return false;
    return true;
}

SweepResult sweep(const OrderBook& book, Side aggressor, int quantity)
{
    SweepResult r;
    const std::vector<BookLevel>& levels = aggressor == Side::Buy ? book.asks : book.bids;
    double notional = 0;
    for (const BookLevel& l : levels) {
        if (r.filled >= quantity)
            break;
        const int take = std::min(l.size, quantity - r.filled);
        if (take <= 0)
            continue;
        r.fills.push_back({l.price, take});
        r.filled += take;
        notional += static_cast<double>(l.price) * take;
        r.lastPrice = l.price;
    }
    r.vwap = r.filled > 0 ? notional / r.filled : 0.0;
    return r;
}

OrderBook applyMarket(OrderBook book, Side aggressor, int quantity)
{
    std::vector<BookLevel>& levels = aggressor == Side::Buy ? book.asks : book.bids;
    while (quantity > 0 && !levels.empty()) {
        const int take = std::min(quantity, levels.front().size);
        levels.front().size -= take;
        quantity -= take;
        if (levels.front().size <= 0)
            levels.erase(levels.begin());
    }
    return book;
}

OrderBook applyLimit(OrderBook book, Side side, int price, int quantity, std::vector<Fill>* fills)
{
    if (fills)
        fills->clear();
    std::vector<BookLevel>& opposite = side == Side::Buy ? book.asks : book.bids;
    const auto crosses = [&](int p) { return side == Side::Buy ? p <= price : p >= price; };
    while (quantity > 0 && !opposite.empty() && crosses(opposite.front().price)) {
        const int take = std::min(quantity, opposite.front().size);
        if (fills)
            fills->push_back({opposite.front().price, take});
        opposite.front().size -= take;
        quantity -= take;
        if (opposite.front().size <= 0)
            opposite.erase(opposite.begin());
    }
    rest(book, side, price, quantity);
    return book;
}

OrderBook applyCancel(OrderBook book, Side side, int price, int quantity)
{
    std::vector<BookLevel>& levels = side == Side::Buy ? book.bids : book.asks;
    for (auto it = levels.begin(); it != levels.end(); ++it) {
        if (it->price != price)
            continue;
        it->size -= std::min(it->size, std::max(0, quantity));
        if (it->size <= 0)
            levels.erase(it);
        break;
    }
    return book;
}

double microprice(const OrderBook& book)
{
    if (book.bids.empty() || book.asks.empty())
        return 0.0;
    const double bs = book.bids.front().size, as = book.asks.front().size;
    if (bs + as <= 0)
        return book.mid();
    return (book.bestBid() * as + book.bestAsk() * bs) / (bs + as);
}

double topImbalance(const OrderBook& book)
{
    if (book.bids.empty() || book.asks.empty())
        return 0.5;
    const double bs = book.bids.front().size, as = book.asks.front().size;
    return bs + as > 0 ? bs / (bs + as) : 0.5;
}

double tapeVwap(const std::vector<TapePrint>& tape)
{
    double notional = 0, volume = 0;
    for (const TapePrint& t : tape) {
        notional += static_cast<double>(t.price) * t.size;
        volume += t.size;
    }
    return volume > 0 ? notional / volume : 0.0;
}

std::string formatCents(int cents)
{
    return formatPrice(cents, 2);
}

std::string formatPrice(double cents, int decimals)
{
    decimals = std::max(0, std::min(6, decimals));
    // Scale from cents to units of the last decimal shown, rounding once.
    const double scaled = decimals >= 2 ? cents * std::pow(10.0, decimals - 2) : cents / std::pow(10.0, 2 - decimals);
    const long long units = std::llround(scaled);
    long long unit = 1;
    for (int i = 0; i < decimals; ++i)
        unit *= 10;
    const long long a = std::llabs(units);
    std::string text = (units < 0 ? kMinus : std::string()) + std::to_string(a / unit);
    if (decimals > 0) {
        std::string frac = std::to_string(a % unit);
        text += "." + std::string(static_cast<std::size_t>(decimals) - frac.size(), '0') + frac;
    }
    return text;
}

const char* bookCategoryName(BookCategory category)
{
    switch (category) {
    case BookCategory::SpreadMid: return "Spread & mid";
    case BookCategory::SingleEvent: return "One order";
    case BookCategory::Sweep: return "Sweeping the book";
    case BookCategory::Microprice: return "Microprice & imbalance";
    case BookCategory::Queue: return "Queue position";
    case BookCategory::MultiEvent: return "Order sequences";
    case BookCategory::Slippage: return "Slippage";
    case BookCategory::Tape: return "Reading the tape";
    }
    return "";
}

int bookCategoryTier(BookCategory category)
{
    switch (category) {
    case BookCategory::SpreadMid:
    case BookCategory::SingleEvent:
        return 1;
    case BookCategory::Sweep:
    case BookCategory::Microprice:
    case BookCategory::Queue:
        return 2;
    default:
        return 3;
    }
}

BookQuestion generateBookQuestion(Random& rng, BookCategory category)
{
    BookQuestion q = generate(rng, category);
    for (int tries = 0; tries < 50 && (!q.book.valid() || q.choices.size() != 5); ++tries)
        q = generate(rng, category);
    return q;
}

std::vector<BookQuestion> generateBookPaper(Random& rng, int count)
{
    count = std::max(0, count);
    const int first = static_cast<int>(std::lround(count * 0.3));
    const int second = static_cast<int>(std::lround(count * 0.4));
    const int sizes[3] = {first, second, count - first - second};
    const std::vector<std::vector<BookCategory>> tiers = {
        {BookCategory::SpreadMid, BookCategory::SingleEvent},
        {BookCategory::Sweep, BookCategory::Microprice, BookCategory::Queue},
        {BookCategory::MultiEvent, BookCategory::Slippage, BookCategory::Tape},
    };
    std::vector<BookQuestion> paper;
    for (std::size_t t = 0; t < tiers.size(); ++t) {
        std::vector<BookCategory> cats = tiers[t];
        rng.shuffle(cats.begin(), cats.end()); // which categories get the odd extra question
        std::vector<BookCategory> plan;
        for (int i = 0; i < sizes[t]; ++i)
            plan.push_back(cats[static_cast<std::size_t>(i) % cats.size()]);
        rng.shuffle(plan.begin(), plan.end());
        for (BookCategory c : plan)
            paper.push_back(generateBookQuestion(rng, c));
    }
    return paper;
}

std::string describeBook(const OrderBook& book)
{
    std::string text = "Asks ";
    for (std::size_t i = book.asks.size(); i-- > 0;)
        text += price(book.asks[i].price) + kTimes + withCommas(book.asks[i].size) + (i ? ", " : "");
    text += " | Bids ";
    for (std::size_t i = 0; i < book.bids.size(); ++i)
        text += (i ? ", " : "") + price(book.bids[i].price) + kTimes + withCommas(book.bids[i].size);
    return text;
}

std::string describeTape(const std::vector<TapePrint>& tape)
{
    std::string text;
    for (std::size_t i = 0; i < tape.size(); ++i)
        text += (i ? ", " : "") + std::string(tape[i].buyerInitiated ? "B " : "S ") + withCommas(tape[i].size) + " @ "
                + price(tape[i].price);
    return text;
}

} // namespace qp
