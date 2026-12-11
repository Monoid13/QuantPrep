#pragma once

#include "timedgame.h"

#include "quantcore/eighty.hpp"

#include <QString>
#include <QVariantList>

#include <vector>

// "80 in 8": 80 hard mental-maths questions against an eight-minute clock. Type the answer and submit,
// or skip. With negative marking on, a wrong answer costs a point.
class EightyGame : public TimedGame {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool negativeMarking READ negativeMarking WRITE setNegativeMarking NOTIFY negativeMarkingChanged)
    Q_PROPERTY(int total READ total CONSTANT)
    Q_PROPERTY(int index READ index NOTIFY progressChanged)
    Q_PROPERTY(QString question READ question NOTIFY progressChanged)
    Q_PROPERTY(QString input READ input NOTIFY inputChanged)
    Q_PROPERTY(int correct READ correct NOTIFY progressChanged)
    Q_PROPERTY(int wrong READ wrong NOTIFY progressChanged)
    Q_PROPERTY(int skipped READ skipped NOTIFY progressChanged)
    Q_PROPERTY(int score READ score NOTIFY progressChanged)
    // Per category: [{ name, correct, wrong, skipped, total }]
    Q_PROPERTY(QVariantList breakdown READ breakdown NOTIFY progressChanged)
    // Wrong and skipped questions: [{ text, answer, given }] (given is empty when skipped)
    Q_PROPERTY(QVariantList mistakes READ mistakes NOTIFY progressChanged)

public:
    explicit EightyGame(QObject* parent = nullptr);

    bool negativeMarking() const { return negativeMarking_; }
    void setNegativeMarking(bool on);
    int total() const { return kQuestions; }
    int index() const { return static_cast<int>(results_.size()); }
    QString question() const;
    QString input() const { return input_; }
    int correct() const { return count(Verdict::Correct); }
    int wrong() const { return count(Verdict::Wrong); }
    int skipped() const { return count(Verdict::Skipped); }
    int score() const { return correct() - (negativeMarking_ ? wrong() : 0); }
    QVariantList breakdown() const;
    QVariantList mistakes() const;

    Q_INVOKABLE void start();
    // Digits, ".", "-" (toggles the sign), "back" and "clear".
    Q_INVOKABLE void pressKey(const QString& key);
    Q_INVOKABLE void submit();
    Q_INVOKABLE void skip();

signals:
    void negativeMarkingChanged();
    void progressChanged();
    void inputChanged();
    // "correct", "wrong" or "skipped"
    void answered(const QString& verdict);

private:
    static constexpr int kQuestions = 80;
    enum class Verdict { Correct, Wrong, Skipped };
    struct Result {
        Verdict verdict = Verdict::Skipped;
        QString given;
    };

    int count(Verdict v) const;
    void record(Verdict verdict, const QString& given);
    void onGameOver() override { emit progressChanged(); }

    std::vector<qp::EightyQuestion> paper_;
    std::vector<Result> results_;
    QString input_;
    bool negativeMarking_ = true;
};
