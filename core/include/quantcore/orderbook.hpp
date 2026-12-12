#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Order Book: reading a depth ladder and a trade tape. Prices are integer cents (tick $0.01) and sizes are lots,
// so the arithmetic is exact; prices are only turned into dollars when they are shown. Matching is price-time
// priority: a market order takes liquidity from the best price outward, and a limit order priced through the
// opposite best trades first and rests whatever is left at its limit.
enum class Side { Buy, Sell };

struct BookLevel {
    int price = 0; // cents
    int size = 0;  // lots
};

struct OrderBook {
    std::vector<BookLevel> bids; // best first, strictly decreasing prices
    std::vector<BookLevel> asks; // best first, strictly increasing prices

    int bestBid() const;
    int bestAsk() const;
    int spread() const;
    double mid() const; // cents
    // Both sides non-empty, prices strictly ordered on each side, sizes positive and best bid below best ask.
    bool valid() const;
};

struct Fill {
    int price = 0;
    int size = 0;
};

struct SweepResult {
    std::vector<Fill> fills;
    int filled = 0;
    double vwap = 0.0; // cents
    int lastPrice = 0;
};

// The fills a market order would get; a Buy takes the asks. Fills at most the displayed depth.
SweepResult sweep(const OrderBook& book, Side aggressor, int quantity);
OrderBook applyMarket(OrderBook book, Side aggressor, int quantity);
// Trades against the opposite side up to `price` first, then rests the remainder at `price`.
OrderBook applyLimit(OrderBook book, Side side, int price, int quantity, std::vector<Fill>* fills = nullptr);
// Takes `quantity` off the level at `price` (bids for Buy); the level goes when its size reaches 0.
OrderBook applyCancel(OrderBook book, Side side, int price, int quantity);

// (bid × askSize + ask × bidSize) / (bidSize + askSize) on the top of book, in cents.
double microprice(const OrderBook& book);
// bidSize / (bidSize + askSize) on the top of book.
double topImbalance(const OrderBook& book);

struct TapePrint {
    int price = 0;
    int size = 0;
    bool buyerInitiated = true;
};

double tapeVwap(const std::vector<TapePrint>& tape); // cents

std::string formatCents(int cents);                  // 2541 -> "25.41"
std::string formatPrice(double cents, int decimals); // in dollars with fixed decimals, − for negatives

enum class BookCategory {
    SpreadMid,
    SingleEvent,
    Sweep,
    Microprice,
    Queue,
    MultiEvent,
    Slippage,
    Tape,
};

constexpr int kBookCategoryCount = 8;
const char* bookCategoryName(BookCategory category);
// 1 for spread/mid and single events, 2 for sweeps, microprice and queues, 3 for the rest.
int bookCategoryTier(BookCategory category);

struct BookQuestion {
    OrderBook book;                  // as shown before any of the events
    std::vector<TapePrint> tape;     // oldest first, for tape questions
    std::vector<std::string> events; // "1. Limit BUY 300 @ 25.41"
    std::string text;                // UTF-8
    std::vector<std::string> choices; // five, distinct
    int correct = 0;
    std::string answer;              // == choices[correct]
    std::string explanation;         // the working
    BookCategory category = BookCategory::SpreadMid;
    int tier = 1;
    int variant = 0;                 // which template of the category (0 .. bookVariantCount - 1)
};

// The number of question templates in a category.
int bookVariantCount(BookCategory category);
// Every question only needs the top three levels of each side; a fourth is shown when there is room.
BookQuestion generateBookQuestion(Random& rng, BookCategory category);
BookQuestion generateBookQuestion(Random& rng, BookCategory category, int variant);
// `count` questions: 30% tier 1, 40% tier 2, the rest tier 3, categories spread evenly and shuffled within a tier.
// No template comes up twice in a paper, nor the same question on the same orders.
std::vector<BookQuestion> generateBookPaper(Random& rng, int count = 20);

// "Asks 25.44×300, 25.43×200 | Bids 25.41×600, 25.40×300"
std::string describeBook(const OrderBook& book);
// "B 300 @ 25.42, S 200 @ 25.40"
std::string describeTape(const std::vector<TapePrint>& tape);

} // namespace qp
