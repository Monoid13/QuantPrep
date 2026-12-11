#pragma once

#include "quantcore/drill.hpp"

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <vector>

// One question as the runner plays it: the drill, its order-book snapshot (empty when it has none) and, for
// the mistake review, the card it came from.
struct RunnerItem {
    qp::DrillItem drill;
    QVariantMap book;
    QString cardId;
};

// Plays a list of drill questions, untimed: multiple choice or typed answers, one at a time, with a
// record of every answer. Shared by the Daily Workout and the mistake review (see DrillPlay.qml).
class DrillRunner : public QObject {
    Q_OBJECT
    QML_ANONYMOUS

    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(bool finished READ finished NOTIFY finishedChanged)
    Q_PROPERTY(int total READ total NOTIFY progressChanged)
    Q_PROPERTY(int index READ index NOTIFY progressChanged)
    Q_PROPERTY(QString section READ section NOTIFY progressChanged)
    Q_PROPERTY(QString topic READ topic NOTIFY progressChanged)
    Q_PROPERTY(QString prompt READ prompt NOTIFY progressChanged)
    // "choice", "integer" or "estimate"
    Q_PROPERTY(QString kind READ kind NOTIFY progressChanged)
    Q_PROPERTY(QStringList choices READ choices NOTIFY progressChanged)
    Q_PROPERTY(bool percent READ percent NOTIFY progressChanged)
    Q_PROPERTY(QVariantMap book READ book NOTIFY progressChanged)
    Q_PROPERTY(double score READ score NOTIFY progressChanged)
    Q_PROPERTY(int maxScore READ maxScore NOTIFY progressChanged)
    Q_PROPERTY(int correct READ correct NOTIFY progressChanged)
    Q_PROPERTY(int close READ close NOTIFY progressChanged)
    Q_PROPERTY(int wrong READ wrong NOTIFY progressChanged)
    Q_PROPERTY(int skipped READ skipped NOTIFY progressChanged)
    Q_PROPERTY(double elapsedSeconds READ elapsedSeconds NOTIFY progressChanged)
    // The question just answered: { prompt, section, topic, kind, choices, correctIndex, givenIndex (-1 when
    // typed or skipped), answer, given, grade ("correct", "close", "wrong", "skipped"), explanation, book, cardId }
    Q_PROPERTY(QVariantMap last READ last NOTIFY progressChanged)
    // Every answered question, in order, as for `last`.
    Q_PROPERTY(QVariantList review READ review NOTIFY progressChanged)
    Q_PROPERTY(QString input READ input NOTIFY inputChanged)

public:
    explicit DrillRunner(QObject* parent = nullptr);

    bool running() const { return running_; }
    bool finished() const { return finished_; }
    int total() const { return static_cast<int>(items_.size()); }
    int index() const { return answered_; }
    QString section() const;
    QString topic() const;
    QString prompt() const;
    QString kind() const;
    QStringList choices() const;
    bool percent() const;
    QVariantMap book() const;
    double score() const;
    int maxScore() const { return total(); }
    int correct() const { return count(qp::DrillGrade::Correct); }
    int close() const { return count(qp::DrillGrade::Close); }
    int wrong() const { return count(qp::DrillGrade::Wrong); }
    // Unanswered questions count as skipped once the run has ended.
    int skipped() const;
    double elapsedSeconds() const;
    QVariantMap last() const;
    QVariantList review() const;
    QString input() const { return input_; }

    static QStringList toList(const std::vector<std::string>& items);

    // Answers a multiple-choice question with choice 0-4.
    Q_INVOKABLE void choose(int choice);
    // Edits the typed answer: digits, ".", "-" (toggles the sign), "back" and "clear".
    Q_INVOKABLE void pressKey(const QString& key);
    // Submits the typed answer (ignored while it is empty).
    Q_INVOKABLE void submit();
    Q_INVOKABLE void skip();
    // Ends the run early; the questions left count as skipped.
    Q_INVOKABLE void stop();
    // Back to the set-up screen without producing results.
    Q_INVOKABLE void reset();

signals:
    void runningChanged();
    void finishedChanged();
    void progressChanged();
    void inputChanged();
    void answered(const QString& grade);
    void gameOver();

protected:
    struct Result {
        qp::DrillGrade grade = qp::DrillGrade::Skipped;
        int givenIndex = -1;
        QString given;
    };

    // Starts a run of these questions.
    void load(std::vector<RunnerItem> items);
    virtual void onGraded(std::size_t /*i*/, qp::DrillGrade /*grade*/, const QString& /*given*/) {}
    virtual void onGameOver() {}

    const std::vector<RunnerItem>& items() const { return items_; }
    const std::vector<Result>& results() const { return results_; }
    // The question on screen, or nullptr when none is.
    const RunnerItem* current() const;
    static QString gradeName(qp::DrillGrade grade);

private:
    int count(qp::DrillGrade grade) const;
    void record(qp::DrillGrade grade, int givenIndex, const QString& given);
    void finish();
    QVariantMap describe(std::size_t i) const;
    void setRunning(bool value);
    void setFinished(bool value);

    std::vector<RunnerItem> items_;
    std::vector<Result> results_;
    int answered_ = 0; // results_ past this are questions left unanswered at the end
    QString input_;
    QElapsedTimer clock_;
    double frozenElapsed_ = 0.0;
    bool running_ = false;
    bool finished_ = false;
};
