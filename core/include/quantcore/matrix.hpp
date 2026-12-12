#pragma once

#include "quantcore/random.hpp"

#include <array>
#include <string>
#include <vector>

namespace qp {

// Pattern Matrix: abstract-reasoning puzzles of the kind in online assessments. A 3 × 3 grid of figures with
// the bottom-right one missing; each attribute of the figures (shape, how many, fill, colour, and for
// triangles which way they point) follows a rule along the rows or down the columns. Pick the missing figure
// from five.
struct MatrixFigure {
    int shape = 0;       // 0 circle, 1 square, 2 triangle, 3 diamond, 4 hexagon
    int count = 1;       // 1 to 4 copies
    int fill = 0;        // 0 solid, 1 outline, 2 striped
    int colour = 0;      // 0 to 3, an index into the app's palette (green, blue, orange, red)
    int orientation = 0; // quarter turns clockwise, 0 to 3 (only shows on triangles)

    bool operator==(const MatrixFigure& other) const
    {
        return shape == other.shape && count == other.count && fill == other.fill && colour == other.colour
               && orientation == other.orientation;
    }
    bool operator!=(const MatrixFigure& other) const { return !(*this == other); }
};

// The attributes, in this order: shape, count, fill, colour, orientation.
constexpr int kMatrixAttributeCount = 5;
// The value of attribute 0-4 of a figure.
int matrixAttribute(const MatrixFigure& figure, int attribute);
// How many values the attribute has (counts run from 1, the others from 0).
int matrixAttributeDomain(int attribute);
const char* matrixShapeName(int shape);

enum class MatrixRule {
    Constant,    // the same everywhere
    RowConstant, // the same along each row, different rows differ
    ColConstant, // the same down each column
    Latin,       // each row and column holds each of three values once
    RowStep,     // goes up (or down) by the same step along each row
    ColStep,     // goes up (or down) by the same step down each column
    RowSum,      // counts only: the third in each row is the sum of the first two
};

struct MatrixPuzzle {
    std::array<MatrixFigure, 9> cells; // row by row; cells[8] is the answer, hidden in play
    std::vector<MatrixFigure> choices; // five, distinct
    int correct = 0;                   // choices[correct] == cells[8]
    int tier = 1;                      // how many attributes change across the grid
    std::array<MatrixRule, 5> rules{}; // per attribute
    std::vector<std::string> explanation; // one line per rule, then "Everything else stays the same."
};

// Every value the eight known cells (row by row, the last cell missing) could continue to, over all the rules
// that fit them for this attribute; sorted, without repeats. A puzzle is fair when each attribute has exactly
// one prediction.
std::vector<int> predictAttribute(const std::array<int, 8>& known, int domain, int attribute);

// A puzzle in which `tier` (1-3) attributes follow a rule and the rest stay the same.
MatrixPuzzle generateMatrixPuzzle(Random& rng, int tier);
// `count` puzzles, a third at each tier in order, without the same grid twice.
std::vector<MatrixPuzzle> generateMatrixPaper(Random& rng, int count = 15);

} // namespace qp
