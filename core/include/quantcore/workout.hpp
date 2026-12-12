#pragma once

#include "quantcore/drill.hpp"
#include "quantcore/random.hpp"

#include <cstdint>
#include <vector>

namespace qp {

// The Daily Workout: 30 questions in seven fixed sections. A day's workout comes from seeds made from the date
// alone, one per section, so everyone gets the same questions on the same date (with the same app version).
struct WorkoutSection {
    const char* name;
    const char* game;
    int count;
};

const std::vector<WorkoutSection>& workoutSections();
int workoutLength(); // 30

std::uint64_t workoutSeed(int day, int section);

std::vector<DrillItem> generateWorkoutSection(Random& rng, int section);
// The workout for a calendar day number.
std::vector<DrillItem> generateWorkout(int day);
// A random practice workout.
std::vector<DrillItem> generateWorkout(Random& rng);

} // namespace qp
