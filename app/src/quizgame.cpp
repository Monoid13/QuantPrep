#include "quizgame.h"

#include "mistakedeck.h"

#include "quantcore/answer_check.hpp"
#include "quantcore/probability.hpp"
#include "quantcore/sequences.hpp"

#include <QVariantMap>

#include <cmath>

namespace {
const QString kMinus = QStringLiteral("−");

QString number(long long v)
{
    return v < 0 ? kMinus + QString::number(-v) : QString::number(v);
}

QString decimal(double v)
{
    QString s = QString::number(std::abs(v), 'f', std::abs(v) >= 100 ? 1 : std::abs(v) >= 10 ? 2 : 3);
    if (s.contains(QLatin1Char('.'))) {
        while (s.endsWith(QLatin1Char('0')))
            s.chop(1);
        if (s.endsWith(QLatin1Char('.')))
            s.chop(1);
    }
    return v < 0 ? kMinus + s : s;
}

constexpr int kSequenceCount = 20;
constexpr int kProbabilityCount = 12;
} // namespace

QuizGame::QuizGame(QObject* parent)
    : TimedGame(parent)
{
    setDurationSeconds(10 * 60);
}

void QuizGame::setKind(const QString& kind)
{
    if (kind == kind_ || running())
        return;
    kind_ = kind;
    setDurationSeconds(isProbability() ? 8 * 60 : 10 * 60);
    emit kindChanged();
}

int QuizGame::total() const
{
    return isProbability() ? kProbabilityCount : kSequenceCount;
}

QString QuizGame::question() const
{
    return results_.size() < items_.size() ? items_[results_.size()].text : QString();
}

QString QuizGame::topic() const
{
    return results_.size() < items_.size() ? items_[results_.size()].topic : QString();
}

bool QuizGame::percent() const
{
    return results_.size() < items_.size() && items_[results_.size()].percent;
}

int QuizGame::count(Grade g) const
{
    int n = 0;
    for (const Result& r : results_)
        n += r.grade == g ? 1 : 0;
    return n;
}

int QuizGame::score() const
{
    return isProbability() ? 2 * correct() + close() : correct();
}

void QuizGame::start()
{
    items_.clear();
    if (isProbability()) {
        for (const qp::ProbabilityQuestion& q : qp::generateProbabilitySet(rng_, kProbabilityCount)) {
            Item it;
            it.text = QString::fromStdString(q.text);
            it.topic = QString::fromStdString(q.topic);
            it.answer = q.answer;
            it.percent = q.percent;
            it.tight = q.tight;
            it.loose = q.loose;
            it.answerText = decimal(q.answer) + (q.percent ? QStringLiteral("%") : QString());
            it.explanation = QString::fromStdString(q.explanation);
            it.drill = qp::drillFromProbability(q);
            items_.push_back(it);
        }
    } else {
        for (const qp::SequencePuzzle& p : qp::generateSequenceSet(rng_, kSequenceCount)) {
            Item it;
            QStringList terms;
            for (long long v : p.shown)
                terms << number(v);
            it.text = terms.join(QStringLiteral(",  ")) + QStringLiteral(",  ?");
            it.topic = p.difficulty > 1 ? QStringLiteral("Hard") : QStringLiteral("Medium");
            it.answer = static_cast<double>(p.answer);
            it.answerText = number(p.answer);
            it.explanation = QString::fromStdString(p.rule);
            it.drill = qp::drillFromSequence(p);
            items_.push_back(it);
        }
    }
    results_.clear();
    input_.clear();
    emit inputChanged();
    emit progressChanged();
    beginClock();
}

void QuizGame::pressKey(const QString& key)
{
    if (!running())
        return;
    if (key == QLatin1String("back")) {
        input_.chop(1);
    } else if (key == QLatin1String("clear")) {
        input_.clear();
    } else if (key == QLatin1String("-")) {
        input_ = input_.startsWith(kMinus) ? input_.mid(1) : kMinus + input_;
    } else if (key == QLatin1String(".")) {
        if (input_.contains(QLatin1Char('.')))
            return;
        input_ += (input_.isEmpty() || input_ == kMinus) ? QStringLiteral("0.") : QStringLiteral(".");
    } else if (key.size() == 1 && key.at(0).isDigit()) {
        if (input_.size() >= 12)
            return;
        input_ += key;
    } else {
        return;
    }
    emit inputChanged();
}

void QuizGame::submit()
{
    if (!running() || input_.isEmpty() || input_ == kMinus || results_.size() >= items_.size())
        return;
    const Item& it = items_[results_.size()];
    const auto value = qp::parseNumber(input_.toStdString());
    Grade grade = Grade::Wrong;
    if (value) {
        if (isProbability()) {
            qp::ProbabilityQuestion q;
            q.answer = it.answer;
            q.tight = it.tight;
            q.loose = it.loose;
            switch (qp::gradeEstimate(q, value->toDouble())) {
            case qp::EstimateGrade::Exact: grade = Grade::Correct; break;
            case qp::EstimateGrade::Close: grade = Grade::Close; break;
            case qp::EstimateGrade::Wrong: grade = Grade::Wrong; break;
            }
        } else if (value->isInteger() && static_cast<double>(value->num()) == it.answer) {
            grade = Grade::Correct;
        }
    }
    const QString given = input_ + (it.percent ? QStringLiteral("%") : QString());
    if (grade == Grade::Wrong)
        MistakeDeck::instance()->add(it.drill, given, QStringLiteral("game"));
    record(grade, given);
}

void QuizGame::skip()
{
    if (!running() || results_.size() >= items_.size())
        return;
    record(Grade::Skipped, QString());
}

void QuizGame::record(Grade grade, const QString& given)
{
    results_.push_back({grade, given});
    input_.clear();
    emit inputChanged();
    emit progressChanged();
    emit answered(describe(results_.size() - 1).value(QStringLiteral("grade")).toString());
    if (results_.size() >= items_.size())
        endGame();
}

QVariantMap QuizGame::describe(std::size_t i) const
{
    static const char* names[] = {"correct", "close", "wrong", "skipped"};
    const Item& it = items_[i];
    const Result& r = results_[i];
    return {
        {QStringLiteral("text"), it.text},
        {QStringLiteral("topic"), it.topic},
        {QStringLiteral("answer"), it.answerText},
        {QStringLiteral("given"), r.given},
        {QStringLiteral("grade"), QString::fromLatin1(names[static_cast<int>(r.grade)])},
        {QStringLiteral("explanation"), it.explanation},
    };
}

QVariantList QuizGame::review() const
{
    QVariantList list;
    for (std::size_t i = 0; i < results_.size(); ++i)
        list << describe(i);
    return list;
}

QVariantMap QuizGame::last() const
{
    return results_.empty() ? QVariantMap() : describe(results_.size() - 1);
}
