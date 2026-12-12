#pragma once

#include "drillrunner.h"

#include "quantcore/random.hpp"

// A review of the mistake deck: up to 20 due cards, each moved up a box when answered right and back to
// box 1 when missed (a skip counts as a miss). Early practice plays cards that are not due yet and leaves
// the schedule alone.
class ReviewSession : public DrillRunner {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool early READ early NOTIFY progressChanged)
    // Cards moved up a box, mastered (right from box 3) and sent back to box 1 in this session.
    Q_PROPERTY(int promoted READ promoted NOTIFY progressChanged)
    Q_PROPERTY(int mastered READ mastered NOTIFY progressChanged)
    Q_PROPERTY(int relapsed READ relapsed NOTIFY progressChanged)

public:
    explicit ReviewSession(QObject* parent = nullptr);

    bool early() const { return early_; }
    int promoted() const { return promoted_; }
    int mastered() const { return mastered_; }
    int relapsed() const { return relapsed_; }

    // False (and nothing starts) when there is nothing to review.
    Q_INVOKABLE bool start(bool early);

protected:
    void onGraded(std::size_t i, qp::DrillGrade grade, const QString& given) override;

private:
    qp::Random rng_;
    bool early_ = false;
    int promoted_ = 0;
    int mastered_ = 0;
    int relapsed_ = 0;
};
