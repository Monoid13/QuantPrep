#include "eightygame.h"

#include "mistakedeck.h"

#include "quantcore/drill.hpp"

#include <QSettings>
#include <QVariantMap>

EightyGame::EightyGame(QObject* parent)
    : TimedGame(parent)
{
    setDurationSeconds(8 * 60);
    negativeMarking_ = QSettings().value(QStringLiteral("eighty/negativeMarking"), true).toBool();
}

void EightyGame::setNegativeMarking(bool on)
{
    if (on == negativeMarking_ || running())
        return;
    negativeMarking_ = on;
    QSettings().setValue(QStringLiteral("eighty/negativeMarking"), on);
    emit negativeMarkingChanged();
    emit progressChanged();
}

QString EightyGame::question() const
{
    const std::size_t i = results_.size();
    return i < paper_.size() ? QString::fromStdString(paper_[i].text) : QString();
}

int EightyGame::count(Verdict v) const
{
    int n = 0;
    for (const Result& r : results_)
        n += r.verdict == v ? 1 : 0;
    return n;
}

void EightyGame::start()
{
    paper_ = qp::generateEightyPaper(rng_, kQuestions);
    results_.clear();
    emit progressChanged();
    beginClock();
}

QStringList EightyGame::choices() const
{
    QStringList list;
    if (results_.size() < paper_.size())
        for (const qp::Rational& r : paper_[results_.size()].choices)
            list << QString::fromStdString(qp::formatEightyNumber(r));
    return list;
}

void EightyGame::choose(int index)
{
    if (!running() || results_.size() >= paper_.size())
        return;
    const qp::EightyQuestion& q = paper_[results_.size()];
    if (index < 0 || index >= static_cast<int>(q.choices.size()))
        return;
    const QString given = QString::fromStdString(qp::formatEightyNumber(q.choices[static_cast<std::size_t>(index)]));
    if (index == q.correct) {
        record(Verdict::Correct, given);
    } else {
        MistakeDeck::instance()->add(qp::drillFromEighty(q), given, QStringLiteral("game"));
        record(Verdict::Wrong, given);
    }
}

void EightyGame::skip()
{
    if (!running() || results_.size() >= paper_.size())
        return;
    record(Verdict::Skipped, QString());
}

void EightyGame::record(Verdict verdict, const QString& given)
{
    results_.push_back({verdict, given});
    emit progressChanged();
    emit answered(verdict == Verdict::Correct ? QStringLiteral("correct")
                  : verdict == Verdict::Wrong ? QStringLiteral("wrong")
                                              : QStringLiteral("skipped"));
    if (results_.size() >= paper_.size())
        endGame();
}

QVariantList EightyGame::breakdown() const
{
    QVariantList list;
    for (int c = 0; c < qp::kEightyCategoryCount; ++c) {
        int right = 0, wrongCount = 0, skippedCount = 0, total = 0;
        for (std::size_t i = 0; i < paper_.size(); ++i) {
            if (static_cast<int>(paper_[i].category) != c)
                continue;
            ++total;
            if (i >= results_.size())
                continue;
            switch (results_[i].verdict) {
            case Verdict::Correct: ++right; break;
            case Verdict::Wrong: ++wrongCount; break;
            case Verdict::Skipped: ++skippedCount; break;
            }
        }
        if (total == 0)
            continue;
        list << QVariantMap{
            {QStringLiteral("name"), QString::fromLatin1(qp::eightyCategoryName(static_cast<qp::EightyCategory>(c)))},
            {QStringLiteral("correct"), right},
            {QStringLiteral("wrong"), wrongCount},
            {QStringLiteral("skipped"), skippedCount},
            {QStringLiteral("total"), total},
        };
    }
    return list;
}

QVariantList EightyGame::mistakes() const
{
    QVariantList list;
    for (std::size_t i = 0; i < results_.size(); ++i) {
        if (results_[i].verdict == Verdict::Correct)
            continue;
        list << QVariantMap{
            {QStringLiteral("text"), QString::fromStdString(paper_[i].text)},
            {QStringLiteral("answer"), QString::fromStdString(qp::formatEightyNumber(paper_[i].answer))},
            {QStringLiteral("given"), results_[i].given},
        };
    }
    return list;
}
