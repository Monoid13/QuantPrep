#pragma once

#include "timedgame.h"

#include "quantcore/estimation.hpp"

#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include <vector>

// Quick Estimates: three minutes of rough mental maths. Type an estimate and press OK; within 5% of the exact
// answer scores a point, within 15% half a point. Every answer (or skip) moves on to the next problem, and
// the problems get harder as the game goes on.
class EstimationGame : public TimedGame {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString problem READ problem NOTIFY progressChanged)
    Q_PROPERTY(QString kindName READ kindName NOTIFY progressChanged)
    Q_PROPERTY(bool percent READ percent NOTIFY progressChanged)
    Q_PROPERTY(QString input READ input NOTIFY inputChanged)
    Q_PROPERTY(double score READ score NOTIFY progressChanged)
    Q_PROPERTY(int right READ right NOTIFY progressChanged)
    Q_PROPERTY(int close READ close NOTIFY progressChanged)
    Q_PROPERTY(int wrong READ wrong NOTIFY progressChanged)
    Q_PROPERTY(int skipped READ skipped NOTIFY progressChanged)
    // Problems answered or skipped so far.
    Q_PROPERTY(int attempts READ attempts NOTIFY progressChanged)
    // Mean absolute error, in percent, over the submitted answers (not skips); each capped at 100%.
    Q_PROPERTY(double avgError READ avgError NOTIFY progressChanged)
    // The last problem: { text, answer, given, error (signed %), grade ("right", "close", "wrong", "skipped") }
    Q_PROPERTY(QVariantMap last READ last NOTIFY progressChanged)
    // Per kind: [{ name, right, close, wrong, total }]
    Q_PROPERTY(QVariantList breakdown READ breakdown NOTIFY progressChanged)
    // Every problem not answered right: [{ text, answer, given, error, grade, tip, kind, band }]
    Q_PROPERTY(QVariantList review READ review NOTIFY progressChanged)

public:
    explicit EstimationGame(QObject* parent = nullptr);

    QString problem() const;
    QString kindName() const;
    bool percent() const { return current_.percent; }
    QString input() const { return input_; }
    double score() const;
    int right() const { return count(Grade::Right); }
    int close() const { return count(Grade::Close); }
    int wrong() const { return count(Grade::Wrong); }
    int skipped() const { return count(Grade::Skipped); }
    int attempts() const { return static_cast<int>(results_.size()); }
    double avgError() const;
    QVariantMap last() const;
    QVariantList breakdown() const;
    QVariantList review() const;

    Q_INVOKABLE void start();
    // Digits, ".", "-", "back" and "clear".
    Q_INVOKABLE void pressKey(const QString& key);
    Q_INVOKABLE void submit();
    Q_INVOKABLE void skip();

signals:
    void progressChanged();
    void inputChanged();
    // "right", "close", "wrong" or "skipped"
    void answered(const QString& grade);

private:
    enum class Grade { Right, Close, Wrong, Skipped };
    struct Result {
        qp::EstimationProblem problem;
        Grade grade = Grade::Skipped;
        QString given;
        double error = 0.0; // signed relative error
    };

    int count(Grade g) const;
    void record(Grade grade, const QString& given, double error);
    void nextProblem();
    QVariantMap describe(const Result& r) const;
    void onGameOver() override { emit progressChanged(); }

    qp::EstimationRun run_;
    qp::EstimationProblem current_;
    bool hasProblem_ = false;
    std::vector<Result> results_;
    QString input_;
};
