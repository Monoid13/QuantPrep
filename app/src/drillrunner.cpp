#include "drillrunner.h"

namespace {
const QString kMinus = QStringLiteral("−");

QString kindName(qp::DrillKind kind)
{
    switch (kind) {
    case qp::DrillKind::Choice: return QStringLiteral("choice");
    case qp::DrillKind::Integer: return QStringLiteral("integer");
    case qp::DrillKind::Estimate: break;
    }
    return QStringLiteral("estimate");
}
} // namespace

DrillRunner::DrillRunner(QObject* parent)
    : QObject(parent)
{
}

QStringList DrillRunner::toList(const std::vector<std::string>& items)
{
    QStringList list;
    for (const std::string& s : items)
        list << QString::fromStdString(s);
    return list;
}

QString DrillRunner::gradeName(qp::DrillGrade grade)
{
    switch (grade) {
    case qp::DrillGrade::Correct: return QStringLiteral("correct");
    case qp::DrillGrade::Close: return QStringLiteral("close");
    case qp::DrillGrade::Wrong: return QStringLiteral("wrong");
    case qp::DrillGrade::Skipped: break;
    }
    return QStringLiteral("skipped");
}

const RunnerItem* DrillRunner::current() const
{
    if (!running_ || answered_ >= total())
        return nullptr;
    return &items_[static_cast<std::size_t>(answered_)];
}

QString DrillRunner::section() const
{
    const RunnerItem* it = current();
    return it ? QString::fromStdString(it->drill.section) : QString();
}

QString DrillRunner::topic() const
{
    const RunnerItem* it = current();
    return it ? QString::fromStdString(it->drill.topic) : QString();
}

QString DrillRunner::prompt() const
{
    const RunnerItem* it = current();
    return it ? QString::fromStdString(it->drill.prompt) : QString();
}

QString DrillRunner::kind() const
{
    const RunnerItem* it = current();
    return it ? kindName(it->drill.kind) : QString();
}

QStringList DrillRunner::choices() const
{
    const RunnerItem* it = current();
    return it ? toList(it->drill.choices) : QStringList();
}

bool DrillRunner::percent() const
{
    const RunnerItem* it = current();
    return it && it->drill.percent;
}

QVariantMap DrillRunner::book() const
{
    const RunnerItem* it = current();
    return it ? it->book : QVariantMap();
}

int DrillRunner::count(qp::DrillGrade grade) const
{
    int n = 0;
    for (const Result& r : results_)
        n += r.grade == grade ? 1 : 0;
    return n;
}

int DrillRunner::skipped() const
{
    return count(qp::DrillGrade::Skipped);
}

double DrillRunner::score() const
{
    double points = 0.0;
    for (const Result& r : results_)
        points += qp::drillPoints(r.grade);
    return points;
}

double DrillRunner::elapsedSeconds() const
{
    return running_ ? clock_.elapsed() / 1000.0 : frozenElapsed_;
}

void DrillRunner::load(std::vector<RunnerItem> items)
{
    items_ = std::move(items);
    results_.clear();
    answered_ = 0;
    input_.clear();
    frozenElapsed_ = 0.0;
    clock_.start();
    setFinished(false);
    setRunning(!items_.empty());
    emit inputChanged();
    emit progressChanged();
}

void DrillRunner::choose(int choice)
{
    const RunnerItem* it = current();
    if (!it || it->drill.kind != qp::DrillKind::Choice)
        return;
    if (choice < 0 || choice >= static_cast<int>(it->drill.choices.size()))
        return;
    record(qp::gradeChoice(it->drill, choice), choice,
           QString::fromStdString(it->drill.choices[static_cast<std::size_t>(choice)]));
}

void DrillRunner::pressKey(const QString& key)
{
    const RunnerItem* it = current();
    if (!it || it->drill.kind == qp::DrillKind::Choice)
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

void DrillRunner::submit()
{
    const RunnerItem* it = current();
    if (!it || it->drill.kind == qp::DrillKind::Choice || input_.isEmpty() || input_ == kMinus)
        return;
    // Percentages are typed without the sign; it is only added to what is shown.
    const qp::DrillGrade grade = qp::gradeTyped(it->drill, input_.toStdString());
    record(grade, -1, input_ + (it->drill.percent ? QStringLiteral("%") : QString()));
}

void DrillRunner::skip()
{
    if (!current())
        return;
    record(qp::DrillGrade::Skipped, -1, QString());
}

void DrillRunner::record(qp::DrillGrade grade, int givenIndex, const QString& given)
{
    const std::size_t i = results_.size();
    results_.push_back({grade, givenIndex, given});
    answered_ = static_cast<int>(results_.size());
    input_.clear();
    onGraded(i, grade, given);
    emit inputChanged();
    emit progressChanged();
    emit answered(gradeName(grade));
    if (results_.size() >= items_.size())
        finish();
}

void DrillRunner::stop()
{
    if (!running_)
        return;
    // The rest count as skipped; they are not part of the review.
    while (results_.size() < items_.size())
        results_.push_back({qp::DrillGrade::Skipped, -1, QString()});
    finish();
}

void DrillRunner::finish()
{
    if (!running_)
        return;
    frozenElapsed_ = clock_.elapsed() / 1000.0;
    input_.clear();
    setRunning(false);
    setFinished(true);
    emit inputChanged();
    emit progressChanged();
    onGameOver();
    emit gameOver();
}

void DrillRunner::reset()
{
    items_.clear();
    results_.clear();
    answered_ = 0;
    input_.clear();
    frozenElapsed_ = 0.0;
    setRunning(false);
    setFinished(false);
    emit inputChanged();
    emit progressChanged();
}

QVariantMap DrillRunner::describe(std::size_t i) const
{
    const RunnerItem& it = items_[i];
    const Result& r = results_[i];
    const qp::DrillItem& d = it.drill;
    return {
        {QStringLiteral("prompt"), QString::fromStdString(d.prompt)},
        {QStringLiteral("section"), QString::fromStdString(d.section)},
        {QStringLiteral("topic"), QString::fromStdString(d.topic)},
        {QStringLiteral("kind"), kindName(d.kind)},
        {QStringLiteral("choices"), toList(d.choices)},
        {QStringLiteral("correctIndex"), d.kind == qp::DrillKind::Choice ? d.correct : -1},
        {QStringLiteral("givenIndex"), r.givenIndex},
        {QStringLiteral("answer"), QString::fromStdString(d.answer)},
        {QStringLiteral("given"), r.given},
        {QStringLiteral("grade"), gradeName(r.grade)},
        {QStringLiteral("explanation"), QString::fromStdString(d.explanation)},
        {QStringLiteral("book"), it.book},
        {QStringLiteral("cardId"), it.cardId},
    };
}

QVariantMap DrillRunner::last() const
{
    return answered_ > 0 ? describe(static_cast<std::size_t>(answered_ - 1)) : QVariantMap();
}

QVariantList DrillRunner::review() const
{
    QVariantList list;
    for (std::size_t i = 0; i < static_cast<std::size_t>(answered_); ++i)
        list << describe(i);
    return list;
}

void DrillRunner::setRunning(bool value)
{
    if (running_ == value)
        return;
    running_ = value;
    emit runningChanged();
}

void DrillRunner::setFinished(bool value)
{
    if (finished_ == value)
        return;
    finished_ = value;
    emit finishedChanged();
}
