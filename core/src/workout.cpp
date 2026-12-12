#include "quantcore/workout.hpp"

#include <numeric>
#include <set>

namespace qp {

namespace {

std::uint64_t splitmix64(std::uint64_t x)
{
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

// "QPDAILY1" as eight bytes.
constexpr std::uint64_t kSalt = 0x51504441494C5931ULL;

std::vector<DrillItem> arithmetic(Random& rng, int count)
{
    ArithmeticGenerator gen;
    std::vector<DrillItem> items;
    for (int i = 0; i < count; ++i)
        items.push_back(drillFromArithmetic(gen.next(rng)));
    return items;
}

std::vector<DrillItem> eighty(Random& rng, int count)
{
    std::vector<int> categories(kEightyCategoryCount);
    std::iota(categories.begin(), categories.end(), 0);
    rng.shuffle(categories.begin(), categories.end());
    std::vector<DrillItem> items;
    for (int i = 0; i < count; ++i)
        items.push_back(drillFromEighty(generateEightyQuestion(
            rng, static_cast<EightyCategory>(categories[static_cast<std::size_t>(i % kEightyCategoryCount)]))));
    return items;
}

std::vector<DrillItem> sequences(Random& rng, int count)
{
    std::vector<DrillItem> items;
    std::set<std::vector<long long>> seen;
    std::set<int> kinds;
    for (int i = 0; i < count; ++i) {
        SequencePuzzle p = generateSequence(rng);
        // A different rule each time, as well as a different sequence.
        for (int tries = 0; tries < 50 && (seen.count(p.shown) > 0 || kinds.count(p.kind) > 0); ++tries)
            p = generateSequence(rng);
        seen.insert(p.shown);
        kinds.insert(p.kind);
        items.push_back(drillFromSequence(p));
    }
    return items;
}

std::vector<DrillItem> probability(Random& rng, int count)
{
    std::vector<DrillItem> items;
    for (const ProbabilityQuestion& q : generateProbabilitySet(rng, count))
        items.push_back(drillFromProbability(q));
    return items;
}

std::vector<DrillItem> options(Random& rng, int count)
{
    std::vector<DrillItem> items;
    for (int i = 0; i < count; ++i) {
        const int tier = 1 + i % 3;
        std::vector<int> pool;
        for (int c = 0; c < kOptionsCategoryCount; ++c)
            if (optionsCategoryTier(static_cast<OptionsCategory>(c)) == tier)
                pool.push_back(c);
        items.push_back(drillFromOptions(generateOptionsQuestion(rng, static_cast<OptionsCategory>(rng.pick(pool)))));
    }
    return items;
}

std::vector<DrillItem> book(Random& rng, int count)
{
    std::vector<DrillItem> items;
    for (int i = 0; i < count; ++i) {
        const int tier = 1 + i % 3;
        std::vector<int> pool;
        for (int c = 0; c < kBookCategoryCount; ++c)
            if (bookCategoryTier(static_cast<BookCategory>(c)) == tier)
                pool.push_back(c);
        items.push_back(drillFromBook(generateBookQuestion(rng, static_cast<BookCategory>(rng.pick(pool)))));
    }
    return items;
}

std::vector<DrillItem> fermi(Random& rng, int count)
{
    const std::vector<FermiQuestion>& facts = fermiFacts();
    std::vector<bool> used(facts.size(), false);
    std::vector<DrillItem> items;
    for (int k = 0; k < count; ++k) {
        if (rng.chance(0.4)) {
            std::vector<std::size_t> unused;
            for (std::size_t i = 0; i < facts.size(); ++i)
                if (!used[i])
                    unused.push_back(i);
            const std::size_t pick = rng.pick(unused);
            used[pick] = true;
            items.push_back(drillFromFermi(rng, facts[pick]));
        } else {
            items.push_back(drillFromFermi(rng, generateFermiComputed(rng, 1 + k % 3)));
        }
    }
    return items;
}

} // namespace

const std::vector<WorkoutSection>& workoutSections()
{
    static const std::vector<WorkoutSection> sections = {
        {"Arithmetic", "zetamac", 10},
        {"80 in 8", "eighty", 4},
        {"Sequences", "sequences", 4},
        {"Probability & EV", "probability", 3},
        {"Options", "options", 3},
        {"Order book", "orderbook", 3},
        {"Fermi", "fermi", 3},
    };
    return sections;
}

int workoutLength()
{
    int n = 0;
    for (const WorkoutSection& s : workoutSections())
        n += s.count;
    return n;
}

std::uint64_t workoutSeed(int day, int section)
{
    const std::uint64_t d = static_cast<std::uint64_t>(static_cast<std::int64_t>(day));
    const std::uint64_t s = static_cast<std::uint64_t>(section + 1);
    return splitmix64((d * 0x9E3779B97F4A7C15ULL) ^ (s * 0xBF58476D1CE4E5B9ULL) ^ kSalt);
}

std::vector<DrillItem> generateWorkoutSection(Random& rng, int section)
{
    const std::vector<WorkoutSection>& sections = workoutSections();
    if (section < 0 || section >= static_cast<int>(sections.size()))
        return {};
    const int count = sections[static_cast<std::size_t>(section)].count;
    switch (section) {
    case 0: return arithmetic(rng, count);
    case 1: return eighty(rng, count);
    case 2: return sequences(rng, count);
    case 3: return probability(rng, count);
    case 4: return options(rng, count);
    case 5: return book(rng, count);
    default: return fermi(rng, count);
    }
}

std::vector<DrillItem> generateWorkout(int day)
{
    std::vector<DrillItem> items;
    for (int s = 0; s < static_cast<int>(workoutSections().size()); ++s) {
        Random rng(workoutSeed(day, s));
        for (DrillItem& d : generateWorkoutSection(rng, s))
            items.push_back(std::move(d));
    }
    return items;
}

std::vector<DrillItem> generateWorkout(Random& rng)
{
    std::vector<DrillItem> items;
    for (int s = 0; s < static_cast<int>(workoutSections().size()); ++s) {
        Random sectionRng(rng.next());
        for (DrillItem& d : generateWorkoutSection(sectionRng, s))
            items.push_back(std::move(d));
    }
    return items;
}

} // namespace qp
