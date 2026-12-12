#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Number-sequence puzzles: find the next term. Medium to hard rules such as second differences,
// interleaved sequences, recurrences and alternating operations. Every term is a whole number.
struct SequencePuzzle {
    std::vector<long long> shown;
    long long answer = 0;
    std::string rule; // explanation shown after answering
    int difficulty = 1; // 1 medium, 2 hard
    int kind = 0; // which rule (0 .. sequenceKindCount() - 1)
};

// The number of different rules.
int sequenceKindCount();
// A puzzle with a random rule, or with the given one.
SequencePuzzle generateSequence(Random& rng);
SequencePuzzle generateSequence(Random& rng, int kind);
// A set of puzzles with no repeated sequence; each rule at most once while count <= sequenceKindCount().
std::vector<SequencePuzzle> generateSequenceSet(Random& rng, int count);

} // namespace qp
