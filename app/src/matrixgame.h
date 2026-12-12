#pragma once

#include "timedgame.h"

#include "quantcore/matrix.hpp"

#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include <vector>

// Pattern Matrix: 15 picture puzzles in ten minutes, five at each of three levels. Each is a 3 × 3 grid of
// figures with the last one missing; pick it from five, or skip.
class MatrixGame : public TimedGame {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int total READ total CONSTANT)
    Q_PROPERTY(int index READ index NOTIFY progressChanged)
    Q_PROPERTY(int correct READ correct NOTIFY progressChanged)
    Q_PROPERTY(int wrong READ wrong NOTIFY progressChanged)
    Q_PROPERTY(int skipped READ skipped NOTIFY progressChanged)
    Q_PROPERTY(int score READ score NOTIFY progressChanged)
    // The puzzle just answered, so the page can show the right answer after a mistake.
    Q_PROPERTY(int lastCorrectIndex READ lastCorrectIndex NOTIFY progressChanged)
    Q_PROPERTY(int lastGivenIndex READ lastGivenIndex NOTIFY progressChanged)
    Q_PROPERTY(QString lastExplanation READ lastExplanation NOTIFY progressChanged)
    // Per level: [{ name, correct, wrong, skipped, total }]
    Q_PROPERTY(QVariantList breakdown READ breakdown NOTIFY progressChanged)
    // Wrong and skipped puzzles: [{ index, given (-1 when skipped), explanation }]
    Q_PROPERTY(QVariantList mistakes READ mistakes NOTIFY progressChanged)

public:
    explicit MatrixGame(QObject* parent = nullptr);

    int total() const { return kQuestions; }
    int index() const { return static_cast<int>(results_.size()); }
    int correct() const { return count(Verdict::Correct); }
    int wrong() const { return count(Verdict::Wrong); }
    int skipped() const { return count(Verdict::Skipped); }
    int score() const { return correct(); }
    int lastCorrectIndex() const;
    int lastGivenIndex() const;
    QString lastExplanation() const;
    QVariantList breakdown() const;
    QVariantList mistakes() const;

    // Puzzle i of this game: { cells: [8 figures], answer, choices: [5 figures], correct, explanation, tier },
    // each figure { shape, count, fill, colour, orientation }; an empty map when out of range.
    Q_INVOKABLE QVariantMap puzzle(int i) const;
    Q_INVOKABLE void start();
    // Answers with choice 0-4.
    Q_INVOKABLE void choose(int index);
    Q_INVOKABLE void skip();

signals:
    void progressChanged();
    // "correct", "wrong" or "skipped"
    void answered(const QString& verdict);

private:
    static constexpr int kQuestions = 15;
    enum class Verdict { Correct, Wrong, Skipped };
    struct Result {
        Verdict verdict = Verdict::Skipped;
        int given = -1;
    };

    int count(Verdict v) const;
    void record(Verdict verdict, int given);
    void onGameOver() override { emit progressChanged(); }
    QString explanationOf(std::size_t i) const;

    std::vector<qp::MatrixPuzzle> paper_;
    std::vector<Result> results_;
};
