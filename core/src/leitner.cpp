#include "quantcore/leitner.hpp"

#include <algorithm>
#include <numeric>

namespace qp {

int leitnerInterval(int box)
{
    switch (box) {
    case 1: return 1;
    case 2: return 3;
    case 3: return 7;
    default: return 0;
    }
}

LeitnerState leitnerNew(int today)
{
    LeitnerState s;
    s.box = 1;
    s.due = today + 1;
    s.created = today;
    s.lastSeen = today;
    return s;
}

void leitnerRelapse(LeitnerState& state, int today)
{
    if (state.box > 1)
        ++state.lapses;
    state.box = 1;
    state.due = today + 1;
}

void leitnerReview(LeitnerState& state, ReviewOutcome outcome, int today)
{
    ++state.reviews;
    state.lastSeen = today;
    switch (outcome) {
    case ReviewOutcome::Correct:
        if (state.box >= kLeitnerBoxes) {
            state.box = kLeitnerRetired;
            state.due = 0;
        } else {
            ++state.box;
            state.due = today + leitnerInterval(state.box);
        }
        break;
    case ReviewOutcome::Close:
        state.box = std::clamp(state.box, 1, kLeitnerBoxes);
        state.due = today + leitnerInterval(state.box);
        break;
    case ReviewOutcome::Wrong:
        ++state.lapses;
        state.box = 1;
        state.due = today + 1;
        break;
    }
}

bool leitnerDue(const LeitnerState& state, int today)
{
    return state.box <= kLeitnerBoxes && state.due <= today;
}

std::vector<std::size_t> leitnerQueue(const std::vector<LeitnerState>& cards, int today, int limit)
{
    std::vector<std::size_t> queue;
    for (std::size_t i = 0; i < cards.size(); ++i)
        if (leitnerDue(cards[i], today))
            queue.push_back(i);
    std::stable_sort(queue.begin(), queue.end(), [&cards](std::size_t a, std::size_t b) {
        const LeitnerState& x = cards[a];
        const LeitnerState& y = cards[b];
        if (x.due != y.due)
            return x.due < y.due;
        if (x.box != y.box)
            return x.box < y.box;
        if (x.created != y.created)
            return x.created < y.created;
        return a < b;
    });
    if (limit >= 0 && queue.size() > static_cast<std::size_t>(limit))
        queue.resize(static_cast<std::size_t>(limit));
    return queue;
}

std::vector<std::size_t> leitnerEvict(const std::vector<LeitnerState>& cards, std::size_t cap)
{
    if (cards.size() <= cap)
        return {};
    std::vector<std::size_t> order(cards.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&cards](std::size_t a, std::size_t b) {
        const LeitnerState& x = cards[a];
        const LeitnerState& y = cards[b];
        const bool rx = x.box > kLeitnerBoxes, ry = y.box > kLeitnerBoxes;
        if (rx != ry)
            return rx;
        if (rx)
            return x.lastSeen != y.lastSeen ? x.lastSeen < y.lastSeen : a < b;
        return x.created != y.created ? x.created < y.created : a < b;
    });
    order.resize(cards.size() - cap);
    return order;
}

} // namespace qp
