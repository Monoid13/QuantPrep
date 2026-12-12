#include "reviewsession.h"

#include "mistakedeck.h"

#include <algorithm>
#include <numeric>

ReviewSession::ReviewSession(QObject* parent)
    : DrillRunner(parent)
{
}

bool ReviewSession::start(bool early)
{
    std::vector<RunnerItem> items = MistakeDeck::instance()->session(early);
    if (items.empty())
        return false;
    // New order for the choices each time, so the answer is not remembered by its place.
    for (RunnerItem& it : items) {
        qp::DrillItem& d = it.drill;
        if (d.kind != qp::DrillKind::Choice || d.choices.size() < 2)
            continue;
        std::vector<std::size_t> order(d.choices.size());
        std::iota(order.begin(), order.end(), std::size_t{0});
        rng_.shuffle(order.begin(), order.end());
        std::vector<std::string> shuffled;
        int correct = 0;
        for (std::size_t k = 0; k < order.size(); ++k) {
            shuffled.push_back(d.choices[order[k]]);
            if (static_cast<int>(order[k]) == d.correct)
                correct = static_cast<int>(k);
        }
        d.choices = shuffled;
        d.correct = correct;
    }
    early_ = early;
    promoted_ = mastered_ = relapsed_ = 0;
    load(std::move(items));
    return true;
}

void ReviewSession::onGraded(std::size_t i, qp::DrillGrade grade, const QString& /*given*/)
{
    // Review never adds cards, and early practice leaves the schedule alone.
    if (early_)
        return;
    const qp::ReviewOutcome outcome = grade == qp::DrillGrade::Correct ? qp::ReviewOutcome::Correct
                                      : grade == qp::DrillGrade::Close  ? qp::ReviewOutcome::Close
                                                                        : qp::ReviewOutcome::Wrong;
    const int box = MistakeDeck::instance()->review(items()[i].cardId, outcome);
    if (box == 0)
        return;
    if (outcome == qp::ReviewOutcome::Correct)
        ++(box > qp::kLeitnerBoxes ? mastered_ : promoted_);
    else if (outcome == qp::ReviewOutcome::Wrong)
        ++relapsed_;
}
