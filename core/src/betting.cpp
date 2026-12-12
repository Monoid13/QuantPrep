#include "quantcore/betting.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace qp {

namespace {

enum Kind {
    StatedChance,   // a = percent, b = wording
    DieAtLeast,     // a = lowest winning face
    CardHeart,
    CardFace,
    CardTenOrHigher,
    CardRed,
    Urn,            // a red, b blue
    TwoDiceSum,     // sum at least a
    SixInRolls,     // at least one six in a rolls
    TwoRedCards,    // two cards, both red
    MaxOfTwoDice,   // larger die at least a
    TwoDiceDouble,  // a double
    HeadInFlips,    // at least one head in a flips
    TwoCardsSuit,   // two cards, same suit
    CardSet,        // a = 13-bit rank mask (bit 0 = 2 ... bit 12 = ace), b = suit mask (bit 0 hearts, 1 diamonds,
                    // 2 clubs, 3 spades); bit 4 of b: win on the rank OR the suit, otherwise both
    Urn3,           // a = red + green (winning), b = blue
    CoinsMatch,     // two coins land the same way
    ThreeDiceSum,   // three dice add up to at least a
    TwoDiceProduct, // two dice multiply to at least a
    PointBeforeSeven, // two dice: a total of a before a 7
    UrnTwoRed,      // a red, b blue: two drawn without replacement, both red
    ExactHeads,     // exactly a heads in b tosses
    AceInCards,     // at least one ace in a cards
};

constexpr int kTierOneWordings = 8;

double chooseInt(int n, int k)
{
    double r = 1.0;
    for (int i = 1; i <= k; ++i)
        r = r * (n - k + i) / i;
    return r;
}

bool inCardSet(int card, int rankMask, int suitMask)
{
    const bool rank = (rankMask >> (card % 13)) & 1;
    const bool suit = (suitMask >> (card / 13)) & 1;
    return (suitMask & 16) ? rank || suit : rank && suit;
}

const std::string kDeck = "Draw a card from a shuffled 52-card deck. ";
const std::string kTimes = "\xC3\x97"; // ×
const std::string kMinus = "\xE2\x88\x92"; // −

std::string percent(double p)
{
    char buffer[32];
    std::snprintf(buffer, sizeof buffer, "%.1f%%", p * 100);
    return buffer;
}

std::string fraction(int top, int bottom)
{
    return std::to_string(top) + "/" + std::to_string(bottom) + " = " + percent(static_cast<double>(top) / bottom);
}

BetOffer event(Kind kind, int a, int b, std::string text, double p, std::string working, int tier)
{
    BetOffer o;
    o.kind = kind;
    o.a = a;
    o.b = b;
    o.text = std::move(text);
    o.p = p;
    o.working = std::move(working);
    o.tier = tier;
    return o;
}

BetOffer randomEvent(Random& rng, int tier)
{
    if (tier <= 1) {
        const int pct = rng.uniformInt(20, 80);
        const int wording = rng.uniformInt(0, kTierOneWordings - 1);
        // Sometimes "7 in 10" or "13 in 20" instead of a percentage.
        const bool counted = pct % 5 == 0 && rng.chance(0.4);
        const std::string n = !counted ? std::to_string(pct) + "%"
                              : pct % 10 == 0 ? std::to_string(pct / 10) + " in 10"
                                              : std::to_string(pct / 5) + " in 20";
        std::string text;
        switch (wording) {
        case 0: text = "A biased coin lands heads " + n + " of the time. You win if it lands heads."; break;
        case 1: text = "A spinner lands on green " + n + " of the time. You win on green."; break;
        case 2: text = "A basketball player makes " + n + " of her free throws. You win if she makes the next one."; break;
        case 3: text = "The forecast puts the chance of rain tomorrow at " + n + ". You win if it rains."; break;
        case 4: text = "Your model says the stock beats its earnings estimate " + n + " of the time. You win if it beats."; break;
        case 5: text = "A penalty taker scores " + n + " of his penalties. You win if he scores the next one."; break;
        case 6: text = "A horse wins " + n + " of races like this one. You win if it wins."; break;
        default: text = "A weighted die lands on 6 " + n + " of the time. You win on a 6."; break;
        }
        return event(StatedChance, pct, wording, text, pct / 100.0,
                     "The chance is given: " + n + (counted ? " = " + std::to_string(pct) + "%." : "."), 1);
    }
    if (tier == 2) {
        switch (rng.uniformInt(0, 9)) {
        case 0: {
            const int face = rng.uniformInt(2, 6);
            const int ways = 7 - face;
            return event(DieAtLeast, face, 0,
                         "Roll a fair die. You win on " + (face == 6 ? std::string("a 6.") : "a " + std::to_string(face) + " or higher."),
                         ways / 6.0, std::to_string(ways) + " of the 6 faces win: " + fraction(ways, 6) + ".", 2);
        }
        case 1:
            return event(CardHeart, 0, 0, kDeck + "You win on a heart.", 0.25, "13 of the 52 cards are hearts: " + fraction(13, 52) + ".", 2);
        case 2:
            return event(CardFace, 0, 0, kDeck + "You win on a jack, queen or king.", 12 / 52.0,
                         "3 face cards in each of 4 suits: " + fraction(12, 52) + ".", 2);
        case 3:
            return event(CardTenOrHigher, 0, 0, kDeck + "You win on a 10, jack, queen, king or ace.", 20 / 52.0,
                         "5 ranks in each of 4 suits: " + fraction(20, 52) + ".", 2);
        case 4:
            return event(CardRed, 0, 0, kDeck + "You win on a red card.", 0.5, "Half the deck is red: 26/52 = 50.0%.", 2);
        case 6: { // a set of cards
            struct Set {
                int ranks, suits;
                const char* what;
                const char* why;
            };
            static const std::vector<Set> sets = {
                {1 << 12, 8 | 16, "a spade or an ace", "13 spades plus the 3 other aces"},
                {(1 << 9) | (1 << 10) | (1 << 11), 4 | 8, "a black jack, queen or king", "3 face cards in each of the 2 black suits"},
                {0x3F, 15, "a 2, 3, 4, 5, 6 or 7", "6 ranks in each of 4 suits"},
                {(1 << 12) | (1 << 11), 15, "an ace or a king", "4 aces and 4 kings"},
                {0x1FFF, 2 | 4 | 8, "anything but a heart", "the 39 cards that are not hearts"},
            };
            const Set& set = rng.pick(sets);
            int ways = 0;
            for (int card = 0; card < 52; ++card)
                ways += inCardSet(card, set.ranks, set.suits) ? 1 : 0;
            return event(CardSet, set.ranks, set.suits, kDeck + "You win on " + set.what + ".", ways / 52.0,
                         std::string(set.why) + ": " + fraction(ways, 52) + ".", 2);
        }
        case 7: { // a bigger die
            static const std::vector<int> sizes = {8, 10, 12};
            const int sides = rng.pick(sizes);
            const int face = rng.uniformInt(2, sides);
            const int ways = sides - face + 1;
            return event(DieAtLeast, face, sides,
                         "Roll a fair " + std::to_string(sides) + "-sided die. You win on " + (face == sides ? "a " + std::to_string(sides) + "."
                                                                                                             : "a " + std::to_string(face) + " or higher."),
                         static_cast<double>(ways) / sides,
                         std::to_string(ways) + " of the " + std::to_string(sides) + " faces win: " + fraction(ways, sides) + ".", 2);
        }
        case 8: { // three colours
            const int red = rng.uniformInt(1, 6);
            const int green = rng.uniformInt(1, 6);
            const int blue = rng.uniformInt(1, 8);
            const int total = red + green + blue;
            return event(Urn3, red + green, blue,
                         "An urn holds " + std::to_string(red) + " red, " + std::to_string(green) + " green and " + std::to_string(blue)
                             + " blue balls. Draw one at random; you win on red or green.",
                         static_cast<double>(red + green) / total,
                         std::to_string(red) + " + " + std::to_string(green) + " of the " + std::to_string(total) + " balls win: "
                             + fraction(red + green, total) + ".",
                         2);
        }
        case 9:
            return event(CoinsMatch, 0, 0, "Toss two fair coins. You win if they land the same way.", 0.5,
                         "Whatever the first coin shows, the second matches half the time: 50.0%.", 2);
        default: {
            const int red = rng.uniformInt(1, 9);
            const int blue = rng.uniformInt(1, 9);
            return event(Urn, red, blue,
                         "An urn holds " + std::to_string(red) + " red and " + std::to_string(blue)
                             + " blue balls. Draw one at random; you win on red.",
                         static_cast<double>(red) / (red + blue),
                         std::to_string(red) + " of the " + std::to_string(red + blue) + " balls are red: "
                             + fraction(red, red + blue) + ".",
                         2);
        }
        }
    }
    switch (rng.uniformInt(0, 12)) {
    case 0: {
        const int total = rng.uniformInt(6, 11);
        int ways = 0;
        for (int x = 1; x <= 6; ++x)
            for (int y = 1; y <= 6; ++y)
                ways += x + y >= total ? 1 : 0;
        return event(TwoDiceSum, total, 0,
                     "Roll two dice. You win if they add up to " + std::to_string(total) + " or more.", ways / 36.0,
                     "Count the ordered pairs: " + std::to_string(ways) + " of the 36 add up to " + std::to_string(total)
                         + " or more, so " + fraction(ways, 36) + ".",
                     3);
    }
    case 1: {
        const int rolls = rng.uniformInt(2, 4);
        const double none = std::pow(5.0 / 6.0, rolls);
        return event(SixInRolls, rolls, 0,
                     "Roll a die " + std::to_string(rolls) + " times. You win if at least one 6 comes up.", 1 - none,
                     "No 6 at all has chance (5/6)^" + std::to_string(rolls) + " = " + percent(none) + ", so at least one 6 is 1 "
                         + kMinus + " " + percent(none) + " = " + percent(1 - none) + ".",
                     3);
    }
    case 2:
        return event(TwoRedCards, 0, 0, "Draw two cards from a shuffled deck. You win if both are red.", 25 / 102.0,
                     "26/52 for the first, then 25/51 for the second: 1/2 " + kTimes + " 25/51 = 25/102 = " + percent(25 / 102.0) + ".",
                     3);
    case 3: {
        const int face = rng.uniformInt(3, 6);
        const int below = face - 1;
        return event(MaxOfTwoDice, face, 0,
                     "Roll two dice. You win if the higher one shows " + (face == 6 ? std::string("a 6.") : std::to_string(face) + " or more."),
                     1 - below * below / 36.0,
                     "You lose only if both dice show " + std::to_string(below) + " or less: " + std::to_string(below * below)
                         + " of 36 pairs. So you win with " + fraction(36 - below * below, 36) + ".",
                     3);
    }
    case 4: // (different numbers, 30/36, never fitted a payout)
        return event(TwoDiceDouble, 0, 0, "Roll two dice. You win if they show the same number.", 6 / 36.0,
                     "Whatever the first die shows, the second matches it 1 time in 6: " + fraction(6, 36) + ".", 3);
    case 5: {
        const int flips = rng.uniformInt(2, 4);
        const int none = 1 << flips;
        return event(HeadInFlips, flips, 0,
                     "Toss a fair coin " + std::to_string(flips) + " times. You win if it lands heads at least once.",
                     1 - 1.0 / none,
                     "You lose only on all tails, 1 in " + std::to_string(none) + ", so you win with "
                         + fraction(none - 1, none) + ".",
                     3);
    }
    case 6:
        return event(TwoCardsSuit, 0, 0, "Draw two cards from a shuffled deck. You win if they are the same suit.", 12 / 51.0,
                     "Whatever the first card is, 12 of the other 51 cards share its suit: " + fraction(12, 51) + ".", 3);
    case 7: {
        const int total = rng.uniformInt(9, 14);
        int ways = 0;
        for (int x = 1; x <= 6; ++x)
            for (int y = 1; y <= 6; ++y)
                for (int z = 1; z <= 6; ++z)
                    ways += x + y + z >= total ? 1 : 0;
        return event(ThreeDiceSum, total, 0, "Roll three dice. You win if they add up to " + std::to_string(total) + " or more.", ways / 216.0,
                     "Count the 216 ordered triples: " + std::to_string(ways) + " add up to " + std::to_string(total) + " or more, so "
                         + fraction(ways, 216) + ".",
                     3);
    }
    case 8: {
        const int target = rng.uniformInt(6, 20);
        int ways = 0;
        for (int x = 1; x <= 6; ++x)
            for (int y = 1; y <= 6; ++y)
                ways += x * y >= target ? 1 : 0;
        return event(TwoDiceProduct, target, 0, "Roll two dice. You win if they multiply to " + std::to_string(target) + " or more.", ways / 36.0,
                     std::to_string(ways) + " of the 36 ordered pairs multiply to " + std::to_string(target) + " or more: " + fraction(ways, 36) + ".",
                     3);
    }
    case 9: {
        static const std::vector<int> points = {4, 5, 6, 8, 9, 10};
        const int point = rng.pick(points);
        const int ways = 6 - std::abs(point - 7);
        return event(PointBeforeSeven, point, 0,
                     "Roll two dice again and again until the total is " + std::to_string(point) + " or 7. You win if "
                         + std::to_string(point) + " comes first.",
                     static_cast<double>(ways) / (ways + 6),
                     "Only the rolls that end it matter: " + std::to_string(ways) + " ways to make " + std::to_string(point)
                         + " against 6 ways to make 7, so " + fraction(ways, ways + 6) + ".",
                     3);
    }
    case 10: {
        const int red = rng.uniformInt(2, 8);
        const int blue = rng.uniformInt(2, 8);
        const int n = red + blue;
        return event(UrnTwoRed, red, blue,
                     "An urn holds " + std::to_string(red) + " red and " + std::to_string(blue)
                         + " blue balls. Draw two without replacement; you win if both are red.",
                     static_cast<double>(red * (red - 1)) / (n * (n - 1)),
                     std::to_string(red) + "/" + std::to_string(n) + " " + kTimes + " " + std::to_string(red - 1) + "/" + std::to_string(n - 1)
                         + " = " + fraction(red * (red - 1), n * (n - 1)) + ".",
                     3);
    }
    case 11: {
        const int tosses = rng.uniformInt(3, 6);
        const int heads = rng.uniformInt(1, tosses - 1);
        const int ways = static_cast<int>(std::lround(chooseInt(tosses, heads)));
        return event(ExactHeads, heads, tosses,
                     "Toss a fair coin " + std::to_string(tosses) + " times. You win on exactly " + std::to_string(heads) + " heads.",
                     static_cast<double>(ways) / (1 << tosses),
                     "C(" + std::to_string(tosses) + "," + std::to_string(heads) + ") = " + std::to_string(ways) + " of the "
                         + std::to_string(1 << tosses) + " sequences: " + fraction(ways, 1 << tosses) + ".",
                     3);
    }
    default: {
        const int cards = rng.uniformInt(2, 4);
        const double none = chooseInt(48, cards) / chooseInt(52, cards);
        return event(AceInCards, cards, 0,
                     "Draw " + std::to_string(cards) + " cards from a shuffled deck. You win if at least one is an ace.", 1 - none,
                     "No ace has chance C(48," + std::to_string(cards) + ")/C(52," + std::to_string(cards) + ") = " + percent(none)
                         + ", so at least one is " + percent(1 - none) + ".",
                     3);
    }
    }
}

bool fits(double p, double payout, bool favourable)
{
    const double edge = betEdge(p, payout);
    if (!favourable)
        return edge <= -0.02 && edge >= -0.20;
    const double f = edge / payout;
    return edge >= 0.02 && edge <= 0.20 && f >= 0.03 && f <= 0.40;
}

int drawCard(Random& rng)
{
    return rng.uniformInt(0, 51); // suit = card / 13 (0 hearts, 1 diamonds, 2 clubs, 3 spades), rank = card % 13 (8 = 10, 12 = ace)
}

int die(Random& rng)
{
    return rng.uniformInt(1, 6);
}

} // namespace

int betEventKindCount()
{
    return AceInCards + 1;
}

int betTierOneWordings()
{
    return kTierOneWordings;
}

const std::vector<double>& betPayouts()
{
    static const std::vector<double> payouts = {0.5, 0.8, 1, 1.5, 2, 2.5, 3, 4, 5, 9};
    return payouts;
}

std::string betPayoutText(double payout)
{
    if (std::abs(payout - 1) < 1e-9)
        return "even money";
    // Smallest whole-number odds: 1.5 -> 3 to 2, 0.8 -> 4 to 5.
    for (int den = 1; den <= 10; ++den) {
        const double num = payout * den;
        if (std::abs(num - std::round(num)) < 1e-9)
            return std::to_string(static_cast<int>(std::lround(num))) + " to " + std::to_string(den);
    }
    char buffer[32];
    std::snprintf(buffer, sizeof buffer, "%.2f to 1", payout);
    return buffer;
}

double betEdge(double p, double payout)
{
    return payout * p - (1 - p);
}

double kellyFraction(double p, double payout)
{
    if (payout <= 0)
        return 0.0;
    return std::max(0.0, betEdge(p, payout) / payout);
}

double expectedLogGrowth(double p, double payout, double fraction)
{
    fraction = std::clamp(fraction, 0.0, 0.999999);
    return p * std::log1p(fraction * payout) + (1 - p) * std::log1p(-fraction);
}

BetOffer generateBetOffer(Random& rng, int tier)
{
    return generateBetOffer(rng, tier, rng.chance(0.63));
}

BetOffer generateBetOffer(Random& rng, int tier, bool favourable)
{
    tier = std::clamp(tier, 1, 3);
    for (int attempt = 0; attempt < 500; ++attempt) {
        BetOffer o = randomEvent(rng, tier);
        std::vector<double> options;
        for (double payout : betPayouts())
            if (fits(o.p, payout, favourable))
                options.push_back(payout);
        if (options.empty())
            continue;
        o.payout = rng.pick(options);
        return o;
    }
    // Practically unreachable: a stated 55% (or 45%) at even money.
    BetOffer o = event(StatedChance, favourable ? 55 : 45, 0,
                       std::string("A biased coin lands heads ") + (favourable ? "55" : "45") + "% of the time. You win if it lands heads.",
                       favourable ? 0.55 : 0.45, std::string("The chance is given: ") + (favourable ? "55" : "45") + "%.", tier);
    o.payout = 1;
    return o;
}

bool drawBetOutcome(const BetOffer& offer, Random& rng)
{
    switch (offer.kind) {
    case StatedChance: return rng.chance(offer.a / 100.0);
    case DieAtLeast: return rng.uniformInt(1, offer.b > 0 ? offer.b : 6) >= offer.a;
    case CardHeart: return drawCard(rng) / 13 == 0;
    case CardFace: { const int rank = drawCard(rng) % 13; return rank >= 9 && rank <= 11; }
    case CardTenOrHigher: return drawCard(rng) % 13 >= 8;
    case CardRed: return drawCard(rng) / 13 <= 1;
    case Urn: return rng.uniformInt(1, offer.a + offer.b) <= offer.a;
    case TwoDiceSum: return die(rng) + die(rng) >= offer.a;
    case SixInRolls:
        for (int i = 0; i < offer.a; ++i)
            if (die(rng) == 6)
                return true;
        return false;
    case TwoRedCards:
    case TwoCardsSuit: {
        const int first = drawCard(rng);
        int second = rng.uniformInt(0, 50);
        if (second >= first)
            ++second; // a different card
        if (offer.kind == TwoRedCards)
            return first / 13 <= 1 && second / 13 <= 1;
        return first / 13 == second / 13;
    }
    case MaxOfTwoDice: return std::max(die(rng), die(rng)) >= offer.a;
    case TwoDiceDouble: {
        const int x = die(rng);
        return die(rng) == x;
    }
    case HeadInFlips:
        for (int i = 0; i < offer.a; ++i)
            if (rng.chance(0.5))
                return true;
        return false;
    case CardSet: return inCardSet(drawCard(rng), offer.a, offer.b);
    case Urn3: return rng.uniformInt(1, offer.a + offer.b) <= offer.a;
    case CoinsMatch: {
        const bool first = rng.chance(0.5);
        return rng.chance(0.5) == first;
    }
    case ThreeDiceSum: {
        int sum = 0;
        for (int i = 0; i < 3; ++i)
            sum += die(rng);
        return sum >= offer.a;
    }
    case TwoDiceProduct: {
        const int x = die(rng);
        return x * die(rng) >= offer.a;
    }
    case PointBeforeSeven:
        for (;;) {
            const int x = die(rng);
            const int total = x + die(rng);
            if (total == offer.a)
                return true;
            if (total == 7)
                return false;
        }
    case UrnTwoRed: {
        const int n = offer.a + offer.b;
        const bool first = rng.uniformInt(1, n) <= offer.a;
        if (!first)
            return false;
        return rng.uniformInt(1, n - 1) <= offer.a - 1;
    }
    case ExactHeads: {
        int heads = 0;
        for (int i = 0; i < offer.b; ++i)
            heads += rng.chance(0.5) ? 1 : 0;
        return heads == offer.a;
    }
    case AceInCards: {
        std::vector<int> deck(52);
        for (int i = 0; i < 52; ++i)
            deck[static_cast<std::size_t>(i)] = i;
        for (int i = 0; i < offer.a; ++i) {
            const int at = rng.uniformInt(i, 51);
            std::swap(deck[static_cast<std::size_t>(i)], deck[static_cast<std::size_t>(at)]);
            if (deck[static_cast<std::size_t>(i)] % 13 == 12)
                return true;
        }
        return false;
    }
    default: return rng.chance(offer.p);
    }
}

void BettingGame::start(Random& rng)
{
    // 7 or 8 of the 20 offers are bad bets; the rest are good ones.
    const int bad = rng.uniformInt(7, 8);
    std::vector<bool> favourable(kRounds, true);
    std::fill(favourable.begin(), favourable.begin() + bad, false);
    rng.shuffle(favourable.begin(), favourable.end());
    offers_.clear();
    for (int i = 0; i < kRounds; ++i) {
        const int tier = i < 6 ? 1 : i < 13 ? 2 : 3;
        const bool good = favourable[static_cast<std::size_t>(i)];
        BetOffer o = generateBetOffer(rng, tier, good);
        // No offer twice in one game, no stated-chance wording twice, and no other kind of event more than twice.
        const auto repeated = [&](const BetOffer& x) {
            int sameKind = 0;
            for (const BetOffer& y : offers_) {
                if (y.text == x.text && y.payout == x.payout)
                    return true;
                if (x.kind == StatedChance && y.kind == StatedChance && x.b == y.b)
                    return true;
                sameKind += y.kind == x.kind ? 1 : 0;
            }
            return x.kind != StatedChance && sameKind >= 2;
        };
        for (int tries = 0; tries < 50 && repeated(o); ++tries)
            o = generateBetOffer(rng, tier, good);
        offers_.push_back(std::move(o));
    }
    history_.clear();
    round_ = 0;
    bankroll_ = kStartBankroll;
    kellyBankroll_ = kStartBankroll;
}

BetRecord BettingGame::bet(double fraction, Random& rng)
{
    if (!started() || finished())
        return {};
    const BetOffer& o = offer();
    BetRecord r;
    r.offer = o;
    r.fraction = std::clamp(fraction, 0.0, kMaxFraction);
    r.won = drawBetOutcome(o, rng);
    const double kelly = kellyFraction(o.p, o.payout);
    bankroll_ *= r.won ? 1 + r.fraction * o.payout : 1 - r.fraction;
    kellyBankroll_ *= r.won ? 1 + kelly * o.payout : 1 - kelly;
    r.bankrollAfter = bankroll_;
    r.kellyAfter = kellyBankroll_;
    history_.push_back(r);
    ++round_;
    return r;
}

double BettingGame::efficiency() const
{
    double yours = 0.0, best = 0.0;
    for (const BetRecord& r : history_) {
        yours += expectedLogGrowth(r.offer.p, r.offer.payout, r.fraction);
        best += expectedLogGrowth(r.offer.p, r.offer.payout, kellyFraction(r.offer.p, r.offer.payout));
    }
    return best > 1e-12 ? 100.0 * yours / best : 0.0;
}

int BettingGame::passedGood() const
{
    int n = 0;
    for (const BetRecord& r : history_)
        n += kellyFraction(r.offer.p, r.offer.payout) > 0 && r.fraction <= 0 ? 1 : 0;
    return n;
}

int BettingGame::tookBad() const
{
    int n = 0;
    for (const BetRecord& r : history_)
        n += kellyFraction(r.offer.p, r.offer.payout) <= 0 && r.fraction > 0 ? 1 : 0;
    return n;
}

int BettingGame::overbets() const
{
    int n = 0;
    for (const BetRecord& r : history_) {
        const double kelly = kellyFraction(r.offer.p, r.offer.payout);
        n += kelly > 0 && r.fraction > 2 * kelly + 1e-9 ? 1 : 0;
    }
    return n;
}

} // namespace qp
