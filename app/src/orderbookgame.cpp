#include "orderbookgame.h"

#include <QVariantMap>

#include <algorithm>

OrderBookGame::OrderBookGame(QObject* parent)
    : TimedGame(parent)
{
    setDurationSeconds(10 * 60);
}

QStringList OrderBookGame::toList(const std::vector<std::string>& items)
{
    QStringList list;
    for (const std::string& s : items)
        list << QString::fromStdString(s);
    return list;
}

QString OrderBookGame::question() const
{
    const std::size_t i = results_.size();
    return i < paper_.size() ? QString::fromStdString(paper_[i].text) : QString();
}

QString OrderBookGame::category() const
{
    const std::size_t i = results_.size();
    return i < paper_.size() ? QString::fromUtf8(qp::bookCategoryName(paper_[i].category)) : QString();
}

QStringList OrderBookGame::choices() const
{
    const std::size_t i = results_.size();
    return i < paper_.size() ? toList(paper_[i].choices) : QStringList();
}

QString OrderBookGame::lastQuestion() const
{
    return results_.empty() ? QString() : QString::fromStdString(paper_[results_.size() - 1].text);
}

QStringList OrderBookGame::lastChoices() const
{
    return results_.empty() ? QStringList() : toList(paper_[results_.size() - 1].choices);
}

int OrderBookGame::lastCorrectIndex() const
{
    return results_.empty() ? -1 : paper_[results_.size() - 1].correct;
}

int OrderBookGame::lastGivenIndex() const
{
    return results_.empty() ? -1 : results_.back().given;
}

QString OrderBookGame::lastExplanation() const
{
    return results_.empty() ? QString() : QString::fromStdString(paper_[results_.size() - 1].explanation);
}

int OrderBookGame::count(Verdict v) const
{
    int n = 0;
    for (const Result& r : results_)
        n += r.verdict == v ? 1 : 0;
    return n;
}

void OrderBookGame::start()
{
    paper_ = qp::generateBookPaper(rng_, kQuestions);
    results_.clear();
    emit progressChanged();
    beginClock();
}

void OrderBookGame::choose(int index)
{
    if (!running() || results_.size() >= paper_.size())
        return;
    const qp::BookQuestion& q = paper_[results_.size()];
    if (index < 0 || index >= static_cast<int>(q.choices.size()))
        return;
    record(index == q.correct ? Verdict::Correct : Verdict::Wrong, index);
}

void OrderBookGame::skip()
{
    if (!running() || results_.size() >= paper_.size())
        return;
    record(Verdict::Skipped, -1);
}

void OrderBookGame::record(Verdict verdict, int given)
{
    results_.push_back({verdict, given});
    emit progressChanged();
    emit answered(verdict == Verdict::Correct ? QStringLiteral("correct")
                  : verdict == Verdict::Wrong ? QStringLiteral("wrong")
                                              : QStringLiteral("skipped"));
    if (results_.size() >= paper_.size())
        endGame();
}

QVariantList OrderBookGame::breakdown() const
{
    QVariantList list;
    for (int c = 0; c < qp::kBookCategoryCount; ++c) {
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
            {QStringLiteral("name"), QString::fromUtf8(qp::bookCategoryName(static_cast<qp::BookCategory>(c)))},
            {QStringLiteral("correct"), right},
            {QStringLiteral("wrong"), wrongCount},
            {QStringLiteral("skipped"), skippedCount},
            {QStringLiteral("total"), total},
        };
    }
    return list;
}

QVariantList OrderBookGame::mistakes() const
{
    QVariantList list;
    for (std::size_t i = 0; i < results_.size(); ++i) {
        if (results_[i].verdict == Verdict::Correct)
            continue;
        const qp::BookQuestion& q = paper_[i];
        const int given = results_[i].given;
        list << QVariantMap{
            {QStringLiteral("text"), QString::fromStdString(q.text)},
            {QStringLiteral("answer"), QString::fromStdString(q.answer)},
            {QStringLiteral("given"), given >= 0 ? QString::fromStdString(q.choices[static_cast<std::size_t>(given)]) : QString()},
            {QStringLiteral("explanation"), QString::fromStdString(q.explanation)},
            {QStringLiteral("category"), QString::fromUtf8(qp::bookCategoryName(q.category))},
            {QStringLiteral("book"), QString::fromStdString(qp::describeBook(q.book))},
            {QStringLiteral("events"), toList(q.events).join(QLatin1Char('\n'))},
            {QStringLiteral("tape"), QString::fromStdString(qp::describeTape(q.tape))},
        };
    }
    return list;
}

QVariantMap OrderBookGame::snapshot(int i) const
{
    if (i < 0 || i >= static_cast<int>(paper_.size()))
        return {};
    const qp::BookQuestion& q = paper_[static_cast<std::size_t>(i)];
    int maxSize = 1;
    const auto levels = [&maxSize](const std::vector<qp::BookLevel>& side) {
        QVariantList list;
        for (const qp::BookLevel& l : side) {
            maxSize = std::max(maxSize, l.size);
            list << QVariantMap{
                {QStringLiteral("price"), QString::fromStdString(qp::formatCents(l.price))},
                {QStringLiteral("size"), l.size},
            };
        }
        return list;
    };
    QVariantList tape;
    for (const qp::TapePrint& t : q.tape)
        tape << QVariantMap{
            {QStringLiteral("price"), QString::fromStdString(qp::formatCents(t.price))},
            {QStringLiteral("size"), t.size},
            {QStringLiteral("side"), t.buyerInitiated ? QStringLiteral("B") : QStringLiteral("S")},
        };
    QVariantMap map;
    map[QStringLiteral("bids")] = levels(q.book.bids);
    map[QStringLiteral("asks")] = levels(q.book.asks);
    map[QStringLiteral("tape")] = tape;
    map[QStringLiteral("events")] = toList(q.events);
    map[QStringLiteral("maxSize")] = maxSize;
    return map;
}
