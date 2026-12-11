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
};

SequencePuzzle generateSequence(Random& rng);
// A set of puzzles with no repeated sequence.
std::vector<SequencePuzzle> generateSequenceSet(Random& rng, int count);

} // namespace qp
