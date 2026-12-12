#include "matrixgame.h"

#include <QStringList>

namespace {
QVariantMap figure(const qp::MatrixFigure& f)
{
    return {
        {QStringLiteral("shape"), f.shape},
        {QStringLiteral("count"), f.count},
        {QStringLiteral("fill"), f.fill},
        {QStringLiteral("colour"), f.colour},
        {QStringLiteral("orientation"), f.orientation},
    };
}
} // namespace

MatrixGame::MatrixGame(QObject* parent)
    : TimedGame(parent)
{
    setDurationSeconds(10 * 60);
}

int MatrixGame::count(Verdict v) const
{
    int n = 0;
    for (const Result& r : results_)
        n += r.verdict == v ? 1 : 0;
    return n;
}

int MatrixGame::lastCorrectIndex() const
{
    return results_.empty() ? -1 : paper_[results_.size() - 1].correct;
}

int MatrixGame::lastGivenIndex() const
{
    return results_.empty() ? -1 : results_.back().given;
}

QString MatrixGame::explanationOf(std::size_t i) const
{
    QStringList lines;
    for (const std::string& line : paper_[i].explanation)
        lines << QString::fromStdString(line);
    return lines.join(QLatin1Char('\n'));
}

QString MatrixGame::lastExplanation() const
{
    return results_.empty() ? QString() : explanationOf(results_.size() - 1);
}

QVariantMap MatrixGame::puzzle(int i) const
{
    if (i < 0 || i >= static_cast<int>(paper_.size()))
        return {};
    const qp::MatrixPuzzle& p = paper_[static_cast<std::size_t>(i)];
    QVariantList cells, choices;
    for (std::size_t c = 0; c < 8; ++c)
        cells << figure(p.cells[c]);
    for (const qp::MatrixFigure& f : p.choices)
        choices << figure(f);
    return {
        {QStringLiteral("cells"), cells},
        {QStringLiteral("answer"), figure(p.cells[8])},
        {QStringLiteral("choices"), choices},
        {QStringLiteral("correct"), p.correct},
        {QStringLiteral("explanation"), explanationOf(static_cast<std::size_t>(i))},
        {QStringLiteral("tier"), p.tier},
    };
}

void MatrixGame::start()
{
    paper_ = qp::generateMatrixPaper(rng_, kQuestions);
    results_.clear();
    emit progressChanged();
    beginClock();
}

void MatrixGame::choose(int index)
{
    if (!running() || results_.size() >= paper_.size())
        return;
    const qp::MatrixPuzzle& p = paper_[results_.size()];
    if (index < 0 || index >= static_cast<int>(p.choices.size()))
        return;
    record(index == p.correct ? Verdict::Correct : Verdict::Wrong, index);
}

void MatrixGame::skip()
{
    if (!running() || results_.size() >= paper_.size())
        return;
    record(Verdict::Skipped, -1);
}

void MatrixGame::record(Verdict verdict, int given)
{
    results_.push_back({verdict, given});
    emit progressChanged();
    emit answered(verdict == Verdict::Correct ? QStringLiteral("correct")
                  : verdict == Verdict::Wrong ? QStringLiteral("wrong")
                                              : QStringLiteral("skipped"));
    if (results_.size() >= paper_.size())
        endGame();
}

QVariantList MatrixGame::breakdown() const
{
    QVariantList list;
    for (int tier = 1; tier <= 3; ++tier) {
        int right = 0, wrongCount = 0, skippedCount = 0, total = 0;
        for (std::size_t i = 0; i < paper_.size(); ++i) {
            if (paper_[i].tier != tier)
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
            {QStringLiteral("name"), QStringLiteral("Level %1").arg(tier)},
            {QStringLiteral("correct"), right},
            {QStringLiteral("wrong"), wrongCount},
            {QStringLiteral("skipped"), skippedCount},
            {QStringLiteral("total"), total},
        };
    }
    return list;
}

QVariantList MatrixGame::mistakes() const
{
    QVariantList list;
    for (std::size_t i = 0; i < results_.size(); ++i) {
        if (results_[i].verdict == Verdict::Correct)
            continue;
        list << QVariantMap{
            {QStringLiteral("index"), static_cast<int>(i)},
            {QStringLiteral("given"), results_[i].given},
            {QStringLiteral("explanation"), explanationOf(i)},
        };
    }
    return list;
}
