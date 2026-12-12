#pragma once

#include "drillrunner.h"

#include "quantcore/random.hpp"

// The Daily Workout: 30 untimed questions in seven sections, the same for everyone on a given date
// (see quantcore/workout.hpp). "daily" plays today's workout; "practice" plays a random one.
class DailyWorkout : public DrillRunner {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString mode READ mode NOTIFY progressChanged)
    // The workout's date (ISO), fixed when it starts.
    Q_PROPERTY(QString date READ date NOTIFY progressChanged)
    // [{ name, count }]
    Q_PROPERTY(QVariantList sections READ sections CONSTANT)
    Q_PROPERTY(int sectionIndex READ sectionIndex NOTIFY progressChanged)
    // Place within the section, "3 / 4".
    Q_PROPERTY(QString sectionPosition READ sectionPosition NOTIFY progressChanged)
    // [{ name, points, max, correct, close, wrong, skipped }]
    Q_PROPERTY(QVariantList breakdown READ breakdown NOTIFY progressChanged)

public:
    explicit DailyWorkout(QObject* parent = nullptr);

    QString mode() const { return mode_; }
    QString date() const { return date_; }
    QVariantList sections() const;
    int sectionIndex() const;
    QString sectionPosition() const;
    QVariantList breakdown() const;

    Q_INVOKABLE void startDaily();
    Q_INVOKABLE void startPractice();
    // Points per section by game key, for the stats: { zetamac: 8, eighty: 3, ... }
    Q_INVOKABLE QVariantMap sectionScores() const;

protected:
    void onGraded(std::size_t i, qp::DrillGrade grade, const QString& given) override;

private:
    void begin(const std::vector<qp::DrillItem>& drills);
    // Section of question i, from the fixed section sizes.
    static int sectionOf(int i, int* position = nullptr);

    qp::Random rng_;
    QString mode_ = QStringLiteral("daily");
    QString date_;
};
