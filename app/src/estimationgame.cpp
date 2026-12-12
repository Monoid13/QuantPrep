#include "estimationgame.h"

#include "mistakedeck.h"

#include "quantcore/answer_check.hpp"
#include "quantcore/drill.hpp"

#include <algorithm>
#include <cmath>

namespace {
const QString kMinus = QStringLiteral("−");

QString number(double v)
{
    return QString::fromStdString(qp::formatEstimationNumber(v));
}

const char* gradeName(int grade)
{
    static const char* names[] = {"right", "close", "wrong", "skipped"};
    return names[grade];
}
} // namespace

EstimationGame::EstimationGame(QObject* parent)
    : TimedGame(parent)
{
    setDurationSeconds(180);
}

QString EstimationGame::problem() const
{
    return hasProblem_ ? QString::fromStdString(current_.text) : QString();
}

QString EstimationGame::kindName() const
{
    return hasProblem_ ? QString::fromLatin1(qp::estimationKindName(current_.kind)) : QString();
}

int EstimationGame::count(Grade g) const
{
    int n = 0;
    for (const Result& r : results_)
        n += r.grade == g ? 1 : 0;
    return n;
}

double EstimationGame::score() const
{
    return right() + 0.5 * close();
}

double EstimationGame::avgError() const
{
    double sum = 0.0;
    int n = 0;
    for (const Result& r : results_) {
        if (r.grade == Grade::Skipped)
            continue;
        // Capped, so one stray keypress doesn't swamp the average.
        sum += std::min(1.0, std::abs(r.error));
        ++n;
    }
    return n > 0 ? 100.0 * sum / n : 0.0;
}

void EstimationGame::start()
{
    run_ = qp::EstimationRun();
    results_.clear();
    input_.clear();
    nextProblem();
    emit inputChanged();
    emit progressChanged();
    beginClock();
}

void EstimationGame::nextProblem()
{
    current_ = run_.next(rng_);
    hasProblem_ = true;
}

void EstimationGame::pressKey(const QString& key)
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
        if (input_.contains(QLatin1Char('.')) || input_.size() >= 12)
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

void EstimationGame::submit()
{
    if (!running() || !hasProblem_ || input_.isEmpty() || input_ == kMinus)
        return;
    const auto value = qp::parseNumber(input_.toStdString());
    if (!value)
        return;
    const double attempt = value->toDouble();
    const double error = qp::estimationError(current_.answer, attempt);
    Grade grade = Grade::Wrong;
    switch (qp::gradeEstimation(current_.answer, attempt)) {
    case qp::EstimationGrade::Right: grade = Grade::Right; break;
    case qp::EstimationGrade::Close: grade = Grade::Close; break;
    case qp::EstimationGrade::Wrong: grade = Grade::Wrong; break;
    }
    QString shown = input_;
    if (shown.endsWith(QLatin1Char('.')))
        shown.chop(1);
    const QString given = shown + (current_.percent ? QStringLiteral("%") : QString());
    if (grade == Grade::Wrong)
        MistakeDeck::instance()->add(qp::drillFromEstimation(current_), given, QStringLiteral("game"));
    record(grade, given, error);
}

void EstimationGame::skip()
{
    if (!running() || !hasProblem_)
        return;
    record(Grade::Skipped, QString(), 0.0);
}

void EstimationGame::record(Grade grade, const QString& given, double error)
{
    results_.push_back({current_, grade, given, error});
    input_.clear();
    nextProblem();
    emit inputChanged();
    emit progressChanged();
    emit answered(QString::fromLatin1(gradeName(static_cast<int>(grade))));
}

QVariantMap EstimationGame::describe(const Result& r) const
{
    const qp::EstimationProblem& p = r.problem;
    const QString unit = p.percent ? QStringLiteral("%") : QString();
    const double band = qp::kEstimationTight * std::abs(p.answer);
    return {
        {QStringLiteral("text"), QString::fromStdString(p.text)},
        {QStringLiteral("answer"), number(p.answer) + unit},
        {QStringLiteral("given"), r.given},
        {QStringLiteral("error"), 100.0 * r.error},
        {QStringLiteral("grade"), QString::fromLatin1(gradeName(static_cast<int>(r.grade)))},
        {QStringLiteral("tip"), QString::fromStdString(p.tip)},
        {QStringLiteral("kind"), QString::fromLatin1(qp::estimationKindName(p.kind))},
        {QStringLiteral("band"), number(p.answer - band) + unit + QStringLiteral("–") + number(p.answer + band) + unit},
    };
}

QVariantMap EstimationGame::last() const
{
    return results_.empty() ? QVariantMap() : describe(results_.back());
}

QVariantList EstimationGame::breakdown() const
{
    QVariantList list;
    for (int k = 0; k < qp::kEstimationKindCount; ++k) {
        int r = 0, c = 0, w = 0, total = 0;
        for (const Result& res : results_) {
            if (static_cast<int>(res.problem.kind) != k)
                continue;
            ++total;
            r += res.grade == Grade::Right ? 1 : 0;
            c += res.grade == Grade::Close ? 1 : 0;
            w += res.grade == Grade::Wrong ? 1 : 0;
        }
        if (total == 0)
            continue;
        list << QVariantMap{
            {QStringLiteral("name"), QString::fromLatin1(qp::estimationKindName(static_cast<qp::EstimationKind>(k)))},
            {QStringLiteral("right"), r},
            {QStringLiteral("close"), c},
            {QStringLiteral("wrong"), w},
            {QStringLiteral("total"), total},
        };
    }
    return list;
}

QVariantList EstimationGame::review() const
{
    QVariantList list;
    for (const Result& r : results_)
        if (r.grade != Grade::Right)
            list << describe(r);
    return list;
}
