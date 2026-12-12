#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <random>
#include <stdexcept>
#include <vector>

namespace qp {

// Random numbers that come out the same on every platform for the same seed. The engine is std::mt19937_64,
// whose output the standard fixes; the standard distributions and std::shuffle are not fixed (libstdc++,
// libc++ and MSVC differ), so every draw below is done by hand.
class Random {
public:
    Random() : engine_(std::random_device{}()) {}
    explicit Random(std::uint64_t seed) : engine_(seed) {}

    void seed(std::uint64_t value) { engine_.seed(value); }

    // The next raw 64-bit output of the engine.
    std::uint64_t next() { return engine_(); }

    int uniformInt(int lo, int hi)
    {
        return static_cast<int>(uniformLong(lo, hi));
    }

    long long uniformLong(long long lo, long long hi)
    {
        if (lo > hi)
            std::swap(lo, hi);
        const std::uint64_t base = static_cast<std::uint64_t>(lo);
        const std::uint64_t range = static_cast<std::uint64_t>(hi) - base;
        std::uint64_t offset = 0;
        if (range == UINT64_MAX) {
            offset = engine_();
        } else {
            // Rejection sampling: drop the few raw values that would make some results more likely.
            const std::uint64_t bound = range + 1;
            const std::uint64_t threshold = (0 - bound) % bound;
            std::uint64_t r = engine_();
            while (r < threshold)
                r = engine_();
            offset = r % bound;
        }
        return toSigned(base + offset);
    }

    // Uniform in [lo, hi), from the top 53 bits of one output.
    double uniformReal(double lo = 0.0, double hi = 1.0)
    {
        const double u = static_cast<double>(engine_() >> 11) * (1.0 / 9007199254740992.0);
        return lo + (hi - lo) * u;
    }

    // Marsaglia's polar method, one value per call.
    double normal(double mean, double stddev)
    {
        if (stddev <= 0.0)
            return mean;
        double u = 0.0, v = 0.0, s = 0.0;
        do {
            u = uniformReal(-1.0, 1.0);
            v = uniformReal(-1.0, 1.0);
            s = u * u + v * v;
        } while (s >= 1.0 || s == 0.0);
        return mean + stddev * u * std::sqrt(-2.0 * std::log(s) / s);
    }

    bool chance(double probability) { return uniformReal() < probability; }

    template <typename T>
    const T& pick(const std::vector<T>& items)
    {
        if (items.empty())
            throw std::invalid_argument("Random::pick on empty vector");
        return items[static_cast<std::size_t>(uniformInt(0, static_cast<int>(items.size()) - 1))];
    }

    // Fisher-Yates, from the back.
    template <typename It>
    void shuffle(It first, It last)
    {
        const auto n = std::distance(first, last);
        for (auto i = n - 1; i > 0; --i) {
            const auto j = uniformLong(0, static_cast<long long>(i));
            std::iter_swap(first + i, first + j);
        }
    }

private:
    static long long toSigned(std::uint64_t value)
    {
        // Two's complement without relying on an implementation-defined conversion.
        if (value <= static_cast<std::uint64_t>(INT64_MAX))
            return static_cast<long long>(value);
        return -static_cast<long long>(~value) - 1;
    }

    std::mt19937_64 engine_;
};

} // namespace qp
