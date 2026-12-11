#pragma once

#include <cstddef>
#include <vector>

namespace qp {

// Leitner boxes for the mistake deck. A card starts in box 1 and comes back the next day; each right answer
// moves it up a box (back after 1, 3 and 7 days) and a right answer from box 3 retires it. A wrong answer sends
// it back to box 1. Days are calendar day numbers (see calendar.hpp).
constexpr int kLeitnerBoxes = 3;
constexpr int kLeitnerRetired = 4;

// Days until a card in `box` is due again: 1, 3 and 7; 0 for anything else.
int leitnerInterval(int box);

struct LeitnerState {
    int box = 1;      // 1-3, or kLeitnerRetired
    int due = 0;      // day number; unused once retired
    int created = 0;
    int lastSeen = 0;
    int lapses = 0;   // times it fell back to box 1 from a higher box
    int reviews = 0;
};

LeitnerState leitnerNew(int today);
// Missed again outside a review: back to box 1, due tomorrow (and out of retirement).
void leitnerRelapse(LeitnerState& state, int today);

enum class ReviewOutcome { Correct, Close, Wrong };
void leitnerReview(LeitnerState& state, ReviewOutcome outcome, int today);

bool leitnerDue(const LeitnerState& state, int today);
// Indices of the due cards, the most overdue first (then lower boxes, older cards), at most `limit`.
std::vector<std::size_t> leitnerQueue(const std::vector<LeitnerState>& cards, int today, int limit);
// Indices to drop to get down to `cap` cards: retired ones first (least recently seen first), then the
// oldest active ones.
std::vector<std::size_t> leitnerEvict(const std::vector<LeitnerState>& cards, std::size_t cap);

} // namespace qp
