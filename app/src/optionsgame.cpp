#include "optionsgame.h"

#include "mistakedeck.h"

#include "quantcore/drill.hpp"

#include <QVariantMap>

OptionsGame::OptionsGame(QObject* parent)
    : TimedGame(parent)
{
    setDurationSeconds(10 * 60);
}

QStringList OptionsGame::toList(const std::vector<std::string>& items)
{
    QStringList list;
    for (const std::string& s : items)
        list << QString::fromStdString(s);
    return list;
}

QString OptionsGame::question() const
{
    const std::size_t i = results_.size();
    return i < paper_.size() ? QString::fromStdString(paper_[i].text) : QString();
}

QString OptionsGame::category() const
{
    const std::size_t i = results_.size();
    return i < paper_.size() ? QString::fromLatin1(qp::optionsCategoryName(paper_[i].category)) : QString();
}

QStringList OptionsGame::choices() const
{
    const std::size_t i = results_.size();
    return i < paper_.size() ? toList(paper_[i].choices) : QStringList();
}

QString OptionsGame::lastQuestion() const
{
    return results_.empty() ? QString() : QString::fromStdString(paper_[results_.size() - 1].text);
}

QStringList OptionsGame::lastChoices() const
{
    return results_.empty() ? QStringList() : toList(paper_[results_.size() - 1].choices);
}

int OptionsGame::lastCorrectIndex() const
{
    return results_.empty() ? -1 : paper_[results_.size() - 1].correct;
}

int OptionsGame::lastGivenIndex() const
{
    return results_.empty() ? -1 : results_.back().given;
}

QString OptionsGame::lastExplanation() const
{
    return results_.empty() ? QString() : QString::fromStdString(paper_[results_.size() - 1].explanation);
}

int OptionsGame::count(Verdict v) const
{
    int n = 0;
    for (const Result& r : results_)
        n += r.verdict == v ? 1 : 0;
    return n;
}

void OptionsGame::start()
{
    paper_ = qp::generateOptionsPaper(rng_, kQuestions);
    results_.clear();
    emit progressChanged();
    beginClock();
}

void OptionsGame::choose(int index)
{
    if (!running() || results_.size() >= paper_.size())
        return;
    const qp::OptionsQuestion& q = paper_[results_.size()];
    if (index < 0 || index >= static_cast<int>(q.choices.size()))
        return;
    if (index == q.correct) {
        record(Verdict::Correct, index);
    } else {
        MistakeDeck::instance()->add(qp::drillFromOptions(q), QString::fromStdString(q.choices[static_cast<std::size_t>(index)]),
                                     QStringLiteral("game"));
        record(Verdict::Wrong, index);
    }
}

void OptionsGame::skip()
{
    if (!running() || results_.size() >= paper_.size())
        return;
    record(Verdict::Skipped, -1);
}

void OptionsGame::record(Verdict verdict, int given)
{
    results_.push_back({verdict, given});
    emit progressChanged();
    emit answered(verdict == Verdict::Correct ? QStringLiteral("correct")
                  : verdict == Verdict::Wrong ? QStringLiteral("wrong")
                                              : QStringLiteral("skipped"));
    if (results_.size() >= paper_.size())
        endGame();
}

QVariantList OptionsGame::breakdown() const
{
    QVariantList list;
    for (int c = 0; c < qp::kOptionsCategoryCount; ++c) {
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
            {QStringLiteral("name"), QString::fromLatin1(qp::optionsCategoryName(static_cast<qp::OptionsCategory>(c)))},
            {QStringLiteral("correct"), right},
            {QStringLiteral("wrong"), wrongCount},
            {QStringLiteral("skipped"), skippedCount},
            {QStringLiteral("total"), total},
        };
    }
    return list;
}

QVariantList OptionsGame::mistakes() const
{
    QVariantList list;
    for (std::size_t i = 0; i < results_.size(); ++i) {
        if (results_[i].verdict == Verdict::Correct)
            continue;
        const qp::OptionsQuestion& q = paper_[i];
        const int given = results_[i].given;
        list << QVariantMap{
            {QStringLiteral("text"), QString::fromStdString(q.text)},
            {QStringLiteral("answer"), QString::fromStdString(q.answer)},
            {QStringLiteral("given"), given >= 0 ? QString::fromStdString(q.choices[static_cast<std::size_t>(given)]) : QString()},
            {QStringLiteral("explanation"), QString::fromStdString(q.explanation)},
            {QStringLiteral("category"), QString::fromLatin1(qp::optionsCategoryName(q.category))},
        };
    }
    return list;
}
