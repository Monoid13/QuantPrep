#include "balloongame.h"

#include <QString>
#include <QVariantMap>

BalloonGame::BalloonGame(QObject* parent)
    : QObject(parent)
{
}

void BalloonGame::setHiddenOdds(bool hidden)
{
    if (hidden == hiddenOdds_)
        return;
    hiddenOdds_ = hidden;
    emit hiddenOddsChanged();
}

QVariantList BalloonGame::types() const
{
    const std::vector<qp::BalloonType>& types = round_.started() ? round_.types() : qp::standardBalloonTypes();
    const bool reveal = !hiddenOdds_ || round_.finished();
    std::vector<int> seenPumps(types.size(), 0);
    std::vector<int> seenPops(types.size(), 0);
    for (const qp::BalloonRecord& r : round_.history()) {
        seenPumps[static_cast<std::size_t>(r.type)] += r.pumps;
        seenPops[static_cast<std::size_t>(r.type)] += r.popped ? 1 : 0;
    }
    if (running()) // pumps on the current balloon so far all survived
        seenPumps[static_cast<std::size_t>(round_.currentType())] += round_.pumps();

    QVariantList list;
    for (std::size_t i = 0; i < types.size(); ++i) {
        const qp::BalloonType& t = types[i];
        QVariantMap m;
        m[QStringLiteral("name")] = QString::fromStdString(t.name);
        m[QStringLiteral("points")] = t.pointsPerPump;
        m[QStringLiteral("seenPumps")] = seenPumps[i];
        m[QStringLiteral("seenPops")] = seenPops[i];
        m[QStringLiteral("revealed")] = reveal;
        if (reveal) {
            const int best = qp::balloonOptimalPumps(t.popChance);
            m[QStringLiteral("popChance")] = t.popChance;
            m[QStringLiteral("optimalPumps")] = best;
            m[QStringLiteral("optimalValue")] = qp::balloonExpectedValue(t.popChance, t.pointsPerPump, best);
        }
        list << m;
    }
    return list;
}

QVariantList BalloonGame::history() const
{
    QVariantList list;
    for (const qp::BalloonRecord& r : round_.history()) {
        const qp::BalloonType& t = round_.types()[static_cast<std::size_t>(r.type)];
        const int best = qp::balloonOptimalPumps(t.popChance);
        QVariantMap m;
        m[QStringLiteral("type")] = r.type;
        m[QStringLiteral("pumps")] = r.pumps;
        m[QStringLiteral("popped")] = r.popped;
        m[QStringLiteral("points")] = r.points;
        m[QStringLiteral("optimalPumps")] = best;
        m[QStringLiteral("expected")] = qp::balloonExpectedValue(t.popChance, t.pointsPerPump, r.pumps);
        m[QStringLiteral("optimalExpected")] = qp::balloonExpectedValue(t.popChance, t.pointsPerPump, best);
        list << m;
    }
    return list;
}

void BalloonGame::start()
{
    round_.start(rng_, hiddenOdds_);
    emit stateChanged();
}

void BalloonGame::pump()
{
    switch (round_.pump(rng_)) {
    case qp::PumpResult::Inflated:
        emit stateChanged();
        emit inflated();
        break;
    case qp::PumpResult::Popped: {
        const qp::BalloonRecord& r = round_.history().back();
        const int lost = (r.pumps - 1) * round_.types()[static_cast<std::size_t>(r.type)].pointsPerPump;
        emit stateChanged();
        emit popped(lost);
        afterBalloon();
        break;
    }
    case qp::PumpResult::Ignored:
        break;
    }
}

void BalloonGame::bank()
{
    if (!running() || round_.pumps() == 0)
        return;
    const int points = round_.bank();
    emit stateChanged();
    emit banked(points);
    afterBalloon();
}

void BalloonGame::reset()
{
    round_ = qp::BalloonRound();
    emit stateChanged();
}

void BalloonGame::afterBalloon()
{
    if (round_.finished())
        emit gameOver();
}
