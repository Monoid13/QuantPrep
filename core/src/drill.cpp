#include "quantcore/drill.hpp"

#include "quantcore/answer_check.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>

namespace qp {

namespace {

const std::string kMinus = "\xE2\x88\x92";

std::string integerText(long long v)
{
    return v < 0 ? kMinus + std::to_string(-v) : std::to_string(v);
}

void fnv(std::uint64_t& hash, const std::string& text)
{
    for (unsigned char c : text) {
        hash ^= c;
        hash *= 1099511628211ULL;
    }
}

} // namespace

DrillGrade gradeChoice(const DrillItem& item, int choice)
{
    if (item.kind != DrillKind::Choice || choice < 0 || choice >= static_cast<int>(item.choices.size()))
        return DrillGrade::Wrong;
    return choice == item.correct ? DrillGrade::Correct : DrillGrade::Wrong;
}

DrillGrade gradeTyped(const DrillItem& item, const std::string& text)
{
    if (item.kind == DrillKind::Choice)
        return DrillGrade::Wrong;
    std::optional<Rational> value = parseNumber(text);
    if (!value)
        return DrillGrade::Wrong;
    // Percentage answers are in percent: "25%" means 25 here, not the 0.25 parseNumber makes of it.
    if (item.percent && text.find('%') != std::string::npos)
        *value = *value * Rational(100);
    if (item.kind == DrillKind::Integer)
        return value->isInteger() && static_cast<double>(value->num()) == item.value ? DrillGrade::Correct : DrillGrade::Wrong;
    ProbabilityQuestion q;
    q.answer = item.value;
    q.tight = item.tight;
    q.loose = item.loose;
    switch (gradeEstimate(q, value->toDouble())) {
    case EstimateGrade::Exact: return DrillGrade::Correct;
    case EstimateGrade::Close: return DrillGrade::Close;
    case EstimateGrade::Wrong: break;
    }
    return DrillGrade::Wrong;
}

double drillPoints(DrillGrade grade)
{
    return grade == DrillGrade::Correct ? 1.0 : grade == DrillGrade::Close ? 0.5 : 0.0;
}

std::string formatDrillNumber(double value)
{
    const double a = std::abs(value);
    const int decimals = a >= 100 ? 1 : a >= 10 ? 2 : 3;
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.*f", decimals, a);
    std::string s = buf;
    if (s.find('.') != std::string::npos) {
        while (s.back() == '0')
            s.pop_back();
        if (s.back() == '.')
            s.pop_back();
    }
    return value < 0 && s != "0" ? kMinus + s : s;
}

std::string drillKey(const DrillItem& item)
{
    std::uint64_t hash = 14695981039346656037ULL;
    fnv(hash, item.game);
    fnv(hash, "\x1f");
    fnv(hash, item.prompt);
    fnv(hash, "\x1f");
    if (item.hasBook) {
        fnv(hash, describeBook(item.book));
        fnv(hash, "\x1f");
        fnv(hash, describeTape(item.tape));
        for (const std::string& e : item.events) {
            fnv(hash, "\x1f");
            fnv(hash, e);
        }
    }
    char buf[17];
    std::snprintf(buf, sizeof buf, "%016llx", static_cast<unsigned long long>(hash));
    return buf;
}

DrillItem drillFromArithmetic(const ArithmeticProblem& problem)
{
    DrillItem d;
    d.game = "zetamac";
    d.section = "Arithmetic";
    d.topic = problem.operation == '+' ? "Addition"
              : problem.operation == '-' ? "Subtraction"
              : problem.operation == '*' ? "Multiplication"
                                         : "Division";
    d.prompt = problem.text;
    d.kind = DrillKind::Integer;
    d.value = static_cast<double>(problem.answer);
    d.answer = integerText(problem.answer);
    return d;
}

DrillItem drillFromEighty(const EightyQuestion& question)
{
    DrillItem d;
    d.game = "eighty";
    d.section = "80 in 8";
    d.topic = eightyCategoryName(question.category);
    d.prompt = question.text;
    d.kind = DrillKind::Choice;
    for (const Rational& r : question.choices)
        d.choices.push_back(formatEightyNumber(r));
    d.correct = question.correct;
    d.answer = formatEightyNumber(question.answer);
    return d;
}

DrillItem drillFromSequence(const SequencePuzzle& puzzle)
{
    DrillItem d;
    d.game = "sequences";
    d.section = "Sequences";
    d.topic = puzzle.difficulty > 1 ? "Hard" : "Medium";
    for (long long v : puzzle.shown)
        d.prompt += integerText(v) + ",  ";
    d.prompt += "?";
    d.kind = DrillKind::Integer;
    d.value = static_cast<double>(puzzle.answer);
    d.answer = integerText(puzzle.answer);
    d.explanation = puzzle.rule;
    return d;
}

DrillItem drillFromEstimation(const EstimationProblem& problem)
{
    DrillItem d;
    d.game = "estimates";
    d.section = "Quick Estimates";
    d.topic = estimationKindName(problem.kind);
    d.prompt = "Estimate to within 5%: " + problem.text + (problem.percent ? " (answer in %)" : "");
    d.kind = DrillKind::Estimate;
    d.value = problem.answer;
    d.tight = kEstimationTight * std::abs(problem.answer);
    d.loose = kEstimationLoose * std::abs(problem.answer);
    d.percent = problem.percent;
    const std::string unit = problem.percent ? "%" : "";
    d.answer = formatEstimationNumber(problem.answer) + unit;
    d.explanation = problem.tip + " Exact: " + d.answer + "; the 5% band is "
                    + formatEstimationNumber(problem.answer - d.tight) + unit + " to "
                    + formatEstimationNumber(problem.answer + d.tight) + unit + ".";
    return d;
}

DrillItem drillFromProbability(const ProbabilityQuestion& question)
{
    DrillItem d;
    d.game = "probability";
    d.section = "Probability & EV";
    d.topic = question.topic;
    d.prompt = question.text;
    d.kind = DrillKind::Estimate;
    d.value = question.answer;
    d.tight = question.tight;
    d.loose = question.loose;
    d.percent = question.percent;
    d.answer = formatDrillNumber(question.answer) + (question.percent ? "%" : "");
    d.explanation = question.explanation;
    return d;
}

DrillItem drillFromStats(const StatsQuestion& question)
{
    DrillItem d;
    d.game = "stats";
    d.section = "Stats Sprint";
    d.topic = statsCategoryName(question.category);
    d.prompt = question.text;
    d.kind = DrillKind::Choice;
    d.choices = question.choices;
    d.correct = question.correct;
    d.answer = question.answer;
    d.explanation = question.explanation;
    return d;
}

DrillItem drillFromOptions(const OptionsQuestion& question)
{
    DrillItem d;
    d.game = "options";
    d.section = "Options";
    d.topic = optionsCategoryName(question.category);
    d.prompt = question.text;
    d.kind = DrillKind::Choice;
    d.choices = question.choices;
    d.correct = question.correct;
    d.answer = question.answer;
    d.explanation = question.explanation;
    return d;
}

DrillItem drillFromBook(const BookQuestion& question)
{
    DrillItem d;
    d.game = "orderbook";
    d.section = "Order book";
    d.topic = bookCategoryName(question.category);
    d.prompt = question.text;
    d.kind = DrillKind::Choice;
    d.choices = question.choices;
    d.correct = question.correct;
    d.answer = question.answer;
    d.explanation = question.explanation;
    d.hasBook = true;
    d.book = question.book;
    d.tape = question.tape;
    d.events = question.events;
    return d;
}

DrillItem drillFromFermi(Random& rng, const FermiQuestion& question)
{
    DrillItem d;
    d.game = "fermi";
    d.section = "Fermi";
    d.topic = question.category;
    d.prompt = "Closest to the truth: " + question.prompt + (question.unit.empty() ? "" : " (" + question.unit + ")");
    d.kind = DrillKind::Choice;
    const int place = rng.uniformInt(0, 4);
    for (int i = 0; i < 5; ++i)
        d.choices.push_back(formatQuantity(question.truth * std::pow(10.0, i - place)));
    d.correct = place;
    d.answer = d.choices[static_cast<std::size_t>(place)];
    const std::string unit = question.unit.empty() ? ""
                             : question.unit[0] == '%' ? question.unit
                                                       : " " + question.unit;
    d.explanation = question.explanation;
    if (!d.explanation.empty() && d.explanation.back() != '.')
        d.explanation += ".";
    d.explanation += (d.explanation.empty() ? "" : " ") + std::string("Truth: ") + formatFull(question.truth) + unit + ".";
    return d;
}

} // namespace qp
