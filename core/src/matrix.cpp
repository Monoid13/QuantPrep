#include "quantcore/matrix.hpp"

#include <algorithm>
#include <set>

namespace qp {

namespace {

constexpr int kShape = 0, kCount = 1, kFill = 2, kColour = 3, kOrientation = 4;
constexpr int kTriangle = 2;

int lowest(int attribute)
{
    return attribute == kCount ? 1 : 0;
}

int& attributeRef(MatrixFigure& figure, int attribute)
{
    switch (attribute) {
    case kShape: return figure.shape;
    case kCount: return figure.count;
    case kFill: return figure.fill;
    case kColour: return figure.colour;
    default: return figure.orientation;
    }
}

int mod(int v, int m)
{
    return ((v % m) + m) % m;
}

// The values of one attribute over the nine cells, row by row.
using Grid = std::array<int, 9>;

std::vector<int> domainValues(int attribute)
{
    std::vector<int> values;
    for (int v = 0; v < matrixAttributeDomain(attribute); ++v)
        values.push_back(lowest(attribute) + v);
    return values;
}

Grid fillGrid(Random& rng, int attribute, MatrixRule rule)
{
    Grid g{};
    switch (rule) {
    case MatrixRule::Constant: {
        const int v = lowest(attribute) + rng.uniformInt(0, matrixAttributeDomain(attribute) - 1);
        g.fill(v);
        break;
    }
    case MatrixRule::RowConstant:
    case MatrixRule::ColConstant: {
        std::vector<int> pool = domainValues(attribute);
        rng.shuffle(pool.begin(), pool.end());
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                g[static_cast<std::size_t>(r * 3 + c)] = pool[static_cast<std::size_t>(rule == MatrixRule::RowConstant ? r : c)];
        break;
    }
    case MatrixRule::Latin: {
        std::vector<int> pool = domainValues(attribute);
        rng.shuffle(pool.begin(), pool.end());
        const int s = rng.chance(0.5) ? 1 : -1;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                g[static_cast<std::size_t>(r * 3 + c)] = pool[static_cast<std::size_t>(mod(r + s * c, 3))];
        break;
    }
    case MatrixRule::RowStep:
    case MatrixRule::ColStep: {
        const bool rows = rule == MatrixRule::RowStep;
        const bool turning = attribute == kOrientation;
        const bool up = rng.chance(0.5);
        const int step = turning ? (up ? 1 : 3) : (up ? 1 : -1);
        for (int line = 0; line < 3; ++line) {
            // Counts run 1-4, so three steps of one start at 1 or 2 going up, 3 or 4 going down.
            const int start = turning ? rng.uniformInt(0, 3) : up ? rng.uniformInt(1, 2) : rng.uniformInt(3, 4);
            for (int k = 0; k < 3; ++k) {
                const int v = turning ? mod(start + step * k, 4) : start + step * k;
                const int r = rows ? line : k, c = rows ? k : line;
                g[static_cast<std::size_t>(r * 3 + c)] = v;
            }
        }
        break;
    }
    case MatrixRule::RowSum: {
        static const int pairs[6][2] = {{1, 1}, {1, 2}, {2, 1}, {1, 3}, {3, 1}, {2, 2}};
        for (int r = 0; r < 3; ++r) {
            const int p = rng.uniformInt(0, 5);
            g[static_cast<std::size_t>(r * 3)] = pairs[p][0];
            g[static_cast<std::size_t>(r * 3 + 1)] = pairs[p][1];
            g[static_cast<std::size_t>(r * 3 + 2)] = pairs[p][0] + pairs[p][1];
        }
        break;
    }
    }
    return g;
}

const char* attributeNoun(int attribute)
{
    switch (attribute) {
    case kShape: return "Shape";
    case kCount: return "Count";
    case kFill: return "Fill";
    case kColour: return "Colour";
    default: return "Direction";
    }
}

// "a circle", "an outline", "an orange", "3"
std::string valueName(int attribute, int value)
{
    static const char* const fills[3] = {"a solid", "an outline", "a striped"};
    static const char* const colours[4] = {"a green", "a blue", "an orange", "a red"};
    switch (attribute) {
    case kShape: return "a " + std::string(matrixShapeName(value));
    case kCount: return std::to_string(value);
    case kFill: return fills[mod(value, 3)];
    case kColour: return colours[mod(value, 4)];
    default: return std::to_string(90 * value) + "\xC2\xB0";
    }
}

std::string explain(int attribute, MatrixRule rule, const Grid& g)
{
    const std::string noun = std::string(attributeNoun(attribute)) + ": ";
    switch (rule) {
    case MatrixRule::RowConstant: return noun + "the same along each row, different from row to row.";
    case MatrixRule::ColConstant: return noun + "the same down each column, different from column to column.";
    case MatrixRule::Latin: {
        const std::string a = valueName(attribute, g[0]), b = valueName(attribute, g[1]), c = valueName(attribute, g[2]);
        const std::string items = a + ", " + b + " and " + c;
        switch (attribute) {
        case kShape: return noun + "each row and each column has " + items + ".";
        case kCount: return noun + "each row and each column has " + items + " of them.";
        default: return noun + "each row and each column has " + items + " figure.";
        }
    }
    case MatrixRule::RowStep:
    case MatrixRule::ColStep: {
        const bool rows = rule == MatrixRule::RowStep;
        const int step = rows ? g[1] - g[0] : g[3] - g[0];
        const std::string where = rows ? " along each row." : " down each column.";
        if (attribute == kOrientation)
            return noun + "the triangle turns 90\xC2\xB0 " + (mod(step, 4) == 1 ? "clockwise" : "anticlockwise") + where;
        return noun + (step > 0 ? "goes up by one" : "goes down by one") + where;
    }
    case MatrixRule::RowSum: return noun + "in each row the third is the sum of the first two.";
    case MatrixRule::Constant: break;
    }
    return noun + "stays the same.";
}

std::string gridKey(const std::array<MatrixFigure, 9>& cells)
{
    std::string key;
    for (const MatrixFigure& f : cells)
        for (int a = 0; a < kMatrixAttributeCount; ++a)
            key += static_cast<char>('0' + matrixAttribute(f, a));
    return key;
}

bool fair(const std::array<MatrixFigure, 9>& cells)
{
    for (int a = 0; a < kMatrixAttributeCount; ++a) {
        std::array<int, 8> known{};
        for (std::size_t i = 0; i < 8; ++i)
            known[i] = matrixAttribute(cells[i], a);
        const std::vector<int> p = predictAttribute(known, matrixAttributeDomain(a), a);
        if (p.size() != 1 || p[0] != matrixAttribute(cells[8], a))
            return false;
    }
    return true;
}

bool rowsIdentical(const std::array<MatrixFigure, 9>& cells)
{
    for (std::size_t c = 0; c < 3; ++c)
        if (cells[c] != cells[3 + c] || cells[c] != cells[6 + c])
            return false;
    return true;
}

// Four wrong figures: each the answer with one attribute changed, the changing attributes first, values seen in
// the grid before others. Sometimes the figure to the left of the gap is one of them.
std::vector<MatrixFigure> distractors(Random& rng, const MatrixPuzzle& p, const std::vector<int>& varying)
{
    const MatrixFigure& answer = p.cells[8];
    std::vector<int> constants;
    for (int a = 0; a < kMatrixAttributeCount; ++a)
        if (std::find(varying.begin(), varying.end(), a) == varying.end())
            constants.push_back(a);
    rng.shuffle(constants.begin(), constants.end());
    std::vector<int> order = varying;
    order.insert(order.end(), constants.begin(), constants.end());

    std::vector<std::vector<int>> alternatives;
    for (int a : order) {
        std::vector<int> seen, unseen;
        // Turning only shows on a triangle.
        if (a != kOrientation || answer.shape == kTriangle) {
            for (int v : domainValues(a)) {
                if (v == matrixAttribute(answer, a))
                    continue;
                bool inGrid = false;
                for (std::size_t i = 0; i < 8; ++i)
                    inGrid = inGrid || matrixAttribute(p.cells[i], a) == v;
                (inGrid ? seen : unseen).push_back(v);
            }
        }
        rng.shuffle(seen.begin(), seen.end());
        rng.shuffle(unseen.begin(), unseen.end());
        seen.insert(seen.end(), unseen.begin(), unseen.end());
        alternatives.push_back(seen);
    }

    std::vector<MatrixFigure> wrong;
    const auto tryAdd = [&](const MatrixFigure& f) {
        if (wrong.size() < 4 && f != answer && std::find(wrong.begin(), wrong.end(), f) == wrong.end())
            wrong.push_back(f);
    };
    const bool useLeft = rng.chance(0.5);
    if (useLeft)
        tryAdd(p.cells[7]);
    for (std::size_t round = 0; wrong.size() < 4 && round < 6; ++round) {
        for (std::size_t i = 0; i < order.size(); ++i) {
            if (round >= alternatives[i].size())
                continue;
            MatrixFigure f = answer;
            attributeRef(f, order[i]) = alternatives[i][round];
            tryAdd(f);
        }
    }
    return wrong;
}

} // namespace

int matrixAttribute(const MatrixFigure& figure, int attribute)
{
    switch (attribute) {
    case kShape: return figure.shape;
    case kCount: return figure.count;
    case kFill: return figure.fill;
    case kColour: return figure.colour;
    default: return figure.orientation;
    }
}

int matrixAttributeDomain(int attribute)
{
    switch (attribute) {
    case kShape: return 5;
    case kCount: return 4;
    case kFill: return 3;
    default: return 4;
    }
}

const char* matrixShapeName(int shape)
{
    switch (shape) {
    case 0: return "circle";
    case 1: return "square";
    case 2: return "triangle";
    case 3: return "diamond";
    case 4: return "hexagon";
    default: return "";
    }
}

std::vector<int> predictAttribute(const std::array<int, 8>& known, int domain, int attribute)
{
    const int lo = lowest(attribute), hi = lo + domain - 1;
    const auto g = [&](int r, int c) { return known[static_cast<std::size_t>(r * 3 + c)]; };
    std::set<int> out;
    const auto add = [&](int v) {
        if (v >= lo && v <= hi)
            out.insert(v);
    };

    bool constant = true;
    for (int v : known)
        constant = constant && v == known[0];
    if (constant)
        add(known[0]);

    if (g(0, 0) == g(0, 1) && g(0, 1) == g(0, 2) && g(1, 0) == g(1, 1) && g(1, 1) == g(1, 2) && g(2, 0) == g(2, 1))
        add(g(2, 0));
    if (g(0, 0) == g(1, 0) && g(1, 0) == g(2, 0) && g(0, 1) == g(1, 1) && g(1, 1) == g(2, 1) && g(0, 2) == g(1, 2))
        add(g(0, 2));

    if (attribute != kOrientation) {
        // Latin squares: value(r, c) = values[(r + s·c) mod 3] for s = ±1.
        for (int s = -1; s <= 1; s += 2) {
            std::array<int, 3> cls = {-1, -1, -1};
            bool fits = true;
            for (int i = 0; i < 8 && fits; ++i) {
                const int k = mod(i / 3 + s * (i % 3), 3);
                if (cls[static_cast<std::size_t>(k)] < 0)
                    cls[static_cast<std::size_t>(k)] = known[static_cast<std::size_t>(i)];
                else
                    fits = cls[static_cast<std::size_t>(k)] == known[static_cast<std::size_t>(i)];
            }
            fits = fits && cls[0] >= 0 && cls[1] >= 0 && cls[2] >= 0 && cls[0] != cls[1] && cls[1] != cls[2] && cls[0] != cls[2];
            if (fits)
                add(cls[static_cast<std::size_t>(mod(2 + s * 2, 3))]);
        }
    }

    if (attribute == kCount || attribute == kOrientation) {
        const bool turning = attribute == kOrientation;
        const auto diff = [&](int a, int b) { return turning ? mod(b - a, 4) : b - a; };
        const auto next = [&](int v, int step) { return turning ? mod(v + step, 4) : v + step; };
        // Along the rows.
        const int rs = diff(g(0, 0), g(0, 1));
        if (rs != 0 && diff(g(0, 1), g(0, 2)) == rs && diff(g(1, 0), g(1, 1)) == rs && diff(g(1, 1), g(1, 2)) == rs
            && diff(g(2, 0), g(2, 1)) == rs)
            add(next(g(2, 1), rs));
        // Down the columns.
        const int cs = diff(g(0, 0), g(1, 0));
        if (cs != 0 && diff(g(1, 0), g(2, 0)) == cs && diff(g(0, 1), g(1, 1)) == cs && diff(g(1, 1), g(2, 1)) == cs
            && diff(g(0, 2), g(1, 2)) == cs)
            add(next(g(1, 2), cs));
    }

    if (attribute == kCount && g(0, 2) == g(0, 0) + g(0, 1) && g(1, 2) == g(1, 0) + g(1, 1))
        add(g(2, 0) + g(2, 1));

    return std::vector<int>(out.begin(), out.end());
}

MatrixPuzzle generateMatrixPuzzle(Random& rng, int tier)
{
    tier = std::max(1, std::min(3, tier));
    MatrixPuzzle p;
    for (int attempt = 0; attempt < 200; ++attempt) {
        // Which attributes follow a rule.
        std::vector<int> attributes = {kShape, kCount, kFill, kColour};
        rng.shuffle(attributes.begin(), attributes.end());
        std::vector<int> varying(attributes.begin(), attributes.begin() + tier);
        bool triangles = false;
        if (tier == 3 && std::find(varying.begin(), varying.end(), kShape) == varying.end() && rng.chance(0.5)) {
            // All triangles, turning as one of the three rules.
            const int replaced = rng.uniformInt(0, 2);
            varying[static_cast<std::size_t>(replaced)] = kOrientation;
            triangles = true;
        }

        std::array<MatrixRule, 5> rules{};
        rules.fill(MatrixRule::Constant);
        for (int a : varying) {
            if (a == kOrientation) {
                rules[static_cast<std::size_t>(a)] = rng.chance(0.5) ? MatrixRule::RowStep : MatrixRule::ColStep;
            } else if (a == kCount) {
                static const MatrixRule counts[6] = {MatrixRule::RowConstant, MatrixRule::ColConstant, MatrixRule::Latin,
                                                     MatrixRule::RowStep, MatrixRule::ColStep, MatrixRule::RowSum};
                rules[static_cast<std::size_t>(a)] = counts[rng.uniformInt(0, tier == 3 ? 5 : 4)];
            } else {
                static const MatrixRule categorical[3] = {MatrixRule::RowConstant, MatrixRule::ColConstant, MatrixRule::Latin};
                rules[static_cast<std::size_t>(a)] = categorical[rng.uniformInt(0, 2)];
            }
        }

        std::array<Grid, 5> grids{};
        for (int a = 0; a < kMatrixAttributeCount; ++a) {
            const std::size_t i = static_cast<std::size_t>(a);
            if (a == kShape && triangles) {
                grids[i].fill(kTriangle);
            } else if (a == kOrientation && rules[i] == MatrixRule::Constant) {
                // Only a triangle shows which way it points; keep the rest upright.
                const bool allTriangles = rules[kShape] == MatrixRule::Constant && grids[kShape][0] == kTriangle;
                grids[i].fill(allTriangles ? rng.uniformInt(0, 3) : 0);
            } else {
                grids[i] = fillGrid(rng, a, rules[i]);
            }
        }

        for (std::size_t c = 0; c < 9; ++c)
            for (int a = 0; a < kMatrixAttributeCount; ++a)
                attributeRef(p.cells[c], a) = grids[static_cast<std::size_t>(a)][c];
        if (!fair(p.cells) || (tier > 1 && rowsIdentical(p.cells)))
            continue;

        p.tier = tier;
        p.rules = rules;
        p.explanation.clear();
        for (int a : varying)
            p.explanation.push_back(explain(a, rules[static_cast<std::size_t>(a)], grids[static_cast<std::size_t>(a)]));
        p.explanation.push_back("Everything else stays the same.");
        p.choices = distractors(rng, p, varying);
        p.correct = rng.uniformInt(0, 4);
        p.choices.insert(p.choices.begin() + p.correct, p.cells[8]);
        return p;
    }
    return p;
}

std::vector<MatrixPuzzle> generateMatrixPaper(Random& rng, int count)
{
    count = std::max(0, count);
    const int sizes[3] = {count / 3, count / 3, count - 2 * (count / 3)};
    std::vector<MatrixPuzzle> paper;
    std::set<std::string> keys;
    for (int t = 0; t < 3; ++t) {
        for (int i = 0; i < sizes[t]; ++i) {
            MatrixPuzzle p = generateMatrixPuzzle(rng, t + 1);
            for (int tries = 0; tries < 20 && keys.count(gridKey(p.cells)) > 0; ++tries)
                p = generateMatrixPuzzle(rng, t + 1);
            keys.insert(gridKey(p.cells));
            paper.push_back(std::move(p));
        }
    }
    return paper;
}

} // namespace qp
