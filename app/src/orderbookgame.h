#pragma once

#include "timedgame.h"

#include "quantcore/orderbook.hpp"

#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

#include <vector>

// Order Book: 20 multiple-choice questions on reading a depth ladder and a trade tape against a ten-minute
// clock: spread and mid, the book after each order, sweeps, microprice, queue position, slippage and the tape.
// Pick one of five answers, or skip. The questions get harder in three steps.
class OrderBookGame : public TimedGame {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int total READ total CONSTANT)
    Q_PROPERTY(int index READ index NOTIFY progressChanged)
    Q_PROPERTY(QString question READ question NOTIFY progressChanged)
    Q_PROPERTY(QString category READ category NOTIFY progressChanged)
    Q_PROPERTY(QStringList choices READ choices NOTIFY progressChanged)
    Q_PROPERTY(int correct READ correct NOTIFY progressChanged)
    Q_PROPERTY(int wrong READ wrong NOTIFY progressChanged)
    Q_PROPERTY(int skipped READ skipped NOTIFY progressChanged)
    Q_PROPERTY(int score READ score NOTIFY progressChanged)
    // The question just answered, so the page can show the right answer after a mistake.
    Q_PROPERTY(QString lastQuestion READ lastQuestion NOTIFY progressChanged)
    Q_PROPERTY(QStringList lastChoices READ lastChoices NOTIFY progressChanged)
    Q_PROPERTY(int lastCorrectIndex READ lastCorrectIndex NOTIFY progressChanged)
    Q_PROPERTY(int lastGivenIndex READ lastGivenIndex NOTIFY progressChanged)
    Q_PROPERTY(QString lastExplanation READ lastExplanation NOTIFY progressChanged)
    // Per topic: [{ name, correct, wrong, skipped, total }]
    Q_PROPERTY(QVariantList breakdown READ breakdown NOTIFY progressChanged)
    // Wrong and skipped questions: [{ text, answer, given, explanation, category, book, events, tape }]
    // (given is empty when skipped; book, events and tape are plain text, events one per line)
    Q_PROPERTY(QVariantList mistakes READ mistakes NOTIFY progressChanged)

public:
    explicit OrderBookGame(QObject* parent = nullptr);

    int total() const { return kQuestions; }
    int index() const { return static_cast<int>(results_.size()); }
    QString question() const;
    QString category() const;
    QStringList choices() const;
    int correct() const { return count(Verdict::Correct); }
    int wrong() const { return count(Verdict::Wrong); }
    int skipped() const { return count(Verdict::Skipped); }
    int score() const { return correct(); }
    QString lastQuestion() const;
    QStringList lastChoices() const;
    int lastCorrectIndex() const;
    int lastGivenIndex() const;
    QString lastExplanation() const;
    QVariantList breakdown() const;
    QVariantList mistakes() const;

    Q_INVOKABLE void start();
    // Answers with choice 0-4.
    Q_INVOKABLE void choose(int index);
    Q_INVOKABLE void skip();
    // What question i shows besides its text: { bids: [{ price, size }], asks: [...] (best first),
    // tape: [{ price, size, side: "B"/"S" }], events: [...], maxSize }. Empty when i is out of range.
    Q_INVOKABLE QVariantMap snapshot(int i) const;

signals:
    void progressChanged();
    // "correct", "wrong" or "skipped"
    void answered(const QString& verdict);

private:
    static constexpr int kQuestions = 20;
    enum class Verdict { Correct, Wrong, Skipped };
    struct Result {
        Verdict verdict = Verdict::Skipped;
        int given = -1;
    };

    int count(Verdict v) const;
    void record(Verdict verdict, int given);
    void onGameOver() override { emit progressChanged(); }
    static QStringList toList(const std::vector<std::string>& items);

    std::vector<qp::BookQuestion> paper_;
    std::vector<Result> results_;
};
