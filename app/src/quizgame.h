#pragma once

#include "timedgame.h"

#include "quantcore/drill.hpp"

#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include <vector>

// A timed set of typed-answer questions: number sequences ("sequences") or probability and expected-value
// estimates ("probability"). Sequences need the exact next term; probability answers score 2 when
// close and 1 when roughly right.
class QuizGame : public TimedGame {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString kind READ kind WRITE setKind NOTIFY kindChanged)
    Q_PROPERTY(int total READ total NOTIFY kindChanged)
    Q_PROPERTY(int maxScore READ maxScore NOTIFY kindChanged)
    Q_PROPERTY(int index READ index NOTIFY progressChanged)
    Q_PROPERTY(QString question READ question NOTIFY progressChanged)
    Q_PROPERTY(QString topic READ topic NOTIFY progressChanged)
    Q_PROPERTY(bool percent READ percent NOTIFY progressChanged)
    Q_PROPERTY(QString input READ input NOTIFY inputChanged)
    Q_PROPERTY(int score READ score NOTIFY progressChanged)
    Q_PROPERTY(int correct READ correct NOTIFY progressChanged)
    Q_PROPERTY(int close READ close NOTIFY progressChanged)
    Q_PROPERTY(int wrong READ wrong NOTIFY progressChanged)
    Q_PROPERTY(int skipped READ skipped NOTIFY progressChanged)
    // The answered questions: [{ text, answer, given, grade ("correct", "close", "wrong", "skipped"), explanation }]
    Q_PROPERTY(QVariantList review READ review NOTIFY progressChanged)
    // The last answered question, for feedback during play: same fields as review.
    Q_PROPERTY(QVariantMap last READ last NOTIFY progressChanged)

public:
    explicit QuizGame(QObject* parent = nullptr);

    QString kind() const { return kind_; }
    void setKind(const QString& kind);
    int total() const;
    int maxScore() const { return isProbability() ? 2 * total() : total(); }
    int index() const { return static_cast<int>(results_.size()); }
    QString question() const;
    QString topic() const;
    bool percent() const;
    QString input() const { return input_; }
    int score() const;
    int correct() const { return count(Grade::Correct); }
    int close() const { return count(Grade::Close); }
    int wrong() const { return count(Grade::Wrong); }
    int skipped() const { return count(Grade::Skipped); }
    QVariantList review() const;
    QVariantMap last() const;

    Q_INVOKABLE void start();
    Q_INVOKABLE void pressKey(const QString& key);
    Q_INVOKABLE void submit();
    Q_INVOKABLE void skip();

signals:
    void kindChanged();
    void progressChanged();
    void inputChanged();
    void answered(const QString& grade);

private:
    enum class Grade { Correct, Close, Wrong, Skipped };
    struct Item {
        QString text;
        QString topic;
        QString answerText;
        double answer = 0.0;
        bool percent = false;
        double tight = 0.0;
        double loose = 0.0;
        QString explanation;
        qp::DrillItem drill; // for the mistake deck
    };
    struct Result {
        Grade grade = Grade::Skipped;
        QString given;
    };

    bool isProbability() const { return kind_ == QLatin1String("probability"); }
    int count(Grade g) const;
    void record(Grade grade, const QString& given);
    QVariantMap describe(std::size_t i) const;
    void onGameOver() override { emit progressChanged(); }

    QString kind_ = QStringLiteral("sequences");
    std::vector<Item> items_;
    std::vector<Result> results_;
    QString input_;
};
