#include "multitaskgame.h"

#include <algorithm>
#include <cmath>

MultitaskGame::MultitaskGame(QObject* parent)
    : TimedGame(parent)
{
    setDurationSeconds(180);
    frame_.setInterval(33);
    frame_.setTimerType(Qt::PreciseTimer);
    connect(&frame_, &QTimer::timeout, this, &MultitaskGame::frame);
    // Leaving mid-game (reset) stops the simulation too.
    connect(this, &TimedGame::runningChanged, this, [this] {
        if (!running())
            frame_.stop();
    });
}

QString MultitaskGame::equation() const
{
    return sim_.started() ? QString::fromStdString(sim_.equation().text) : QString();
}

double MultitaskGame::equationAge() const
{
    if (!sim_.started())
        return 0.0;
    return std::clamp((sim_.time() - sim_.equation().shownAt) / qp::kMtEquationSeconds, 0.0, 1.0);
}

QVariantList MultitaskGame::gauges() const
{
    QVariantList list;
    for (const qp::MtGauge& g : sim_.gauges())
        list << QVariantMap{
            {QStringLiteral("value"), g.value},
            {QStringLiteral("low"), g.low},
            {QStringLiteral("high"), g.high},
            {QStringLiteral("out"), g.outOfBand},
        };
    return list;
}

int MultitaskGame::score() const
{
    return static_cast<int>(std::lround(sim_.score()));
}

QVariantMap MultitaskGame::results() const
{
    return {
        {QStringLiteral("mathCorrect"), sim_.mathCorrect()},
        {QStringLiteral("mathWrong"), sim_.mathWrong()},
        {QStringLiteral("mathMissed"), sim_.mathMissed()},
        {QStringLiteral("mathSeconds"), sim_.mathAverageSeconds()},
        {QStringLiteral("inBandPct"), sim_.inBandPercent()},
        {QStringLiteral("reactionSeconds"), sim_.gaugeReactionSeconds()},
        {QStringLiteral("gaugeFixes"), sim_.gaugeFixes()},
        {QStringLiteral("wastedTaps"), sim_.wastedTaps()},
        {QStringLiteral("alertHits"), sim_.alertHits()},
        {QStringLiteral("alertFalse"), sim_.alertFalse()},
        {QStringLiteral("alertMiss"), sim_.alertMiss()},
    };
}

QVariantList MultitaskGame::buckets() const
{
    QVariantList list;
    // Only the stretches played so far.
    const auto played = static_cast<std::size_t>(std::ceil(sim_.time() / qp::kMtBucketSeconds));
    const auto& all = sim_.buckets();
    for (std::size_t i = 0; i < std::min(played, all.size()); ++i)
        list << QVariantMap{
            {QStringLiteral("mathPoints"), all[i].mathPoints},
            {QStringLiteral("gaugePenalty"), all[i].gaugePenalty},
            {QStringLiteral("alertPoints"), all[i].alertPoints},
        };
    return list;
}

void MultitaskGame::start()
{
    sim_.start(rng_, durationSeconds());
    emit frameChanged();
    beginClock();
    sinceFrame_.start();
    frame_.start();
}

void MultitaskGame::answer(bool saysTrue)
{
    if (!running())
        return;
    const bool right = sim_.answer(saysTrue, rng_);
    emit frameChanged();
    emit mathAnswered(right);
}

void MultitaskGame::tapGauge(int index)
{
    if (!running())
        return;
    const bool useful = sim_.tapGauge(index);
    emit frameChanged();
    emit gaugeTapped(index, useful);
}

void MultitaskGame::tapAlert()
{
    if (!running() || !sim_.alertVisible())
        return;
    const bool hit = sim_.tapAlert();
    emit frameChanged();
    emit alertAnswered(hit);
}

void MultitaskGame::frame()
{
    // Steps by the real time since the last frame, but never more than 0.1 s at once (after a stall).
    const double dt = std::min(0.1, sinceFrame_.restart() / 1000.0);
    sim_.step(dt, rng_);
    emit frameChanged();
    if (sim_.finished())
        endGame();
}

void MultitaskGame::onGameOver()
{
    frame_.stop();
    emit frameChanged();
}
