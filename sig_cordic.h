#pragma once

#include <cstdint>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace SIG {

// Signed Sat/Rnd datapath used by the SIG QR model. Unlike Cordic (QUAN),
// every intermediate product, shift coefficient and angle is quantized.
template<int Bits, int Fraction>
class FixedCordic {
    static_assert(Fraction >= 1 && Bits >= Fraction + 3 && Bits <= 26,
                  "Require room for pi and exact double products");
    static constexpr int scale = 1 << Fraction;
    static constexpr int limit = 1 << (Bits - 1);
    static constexpr double half_pi = 3.14159265358979323846 / 2.0;
    static constexpr int clip(int v) {
        return v < -limit ? -limit : v >= limit ? limit - 1 : v;
    }
    static int encode(double v) {
        if (std::isnan(v)) throw std::domain_error("FixedCordic requires numeric inputs");
        const double n = std::floor(v * scale + 0.5);
        return n >= limit ? limit - 1 : n <= -limit ? -limit : static_cast<int>(n);
    }
    static double decode(int v) { return v * (1.0 / scale); }

    // Arithmetic shift implements floor after the half-LSB bias, including
    // negative ties. The extra shift at Fraction+1 still rounds up to 1 LSB.
    static_assert((-1 >> 1) == -1, "Requires arithmetic signed right shift");
    static int shift(int v, int i) {
        const int bits = std::min(i, Fraction);
        return (v + ((1 << bits) >> 1)) >> bits;
    }

    struct State { int x, y, z; };
    template<bool Vectoring>
    State run(int x, int y, int z) const {
        for (int i = 0; i < static_cast<int>(angles_.size()); ++i) {
            const int sigma = (Vectoring ? y < 0 : z >= 0) ? 1 : -1;
            // Negating the most negative code saturates before the shift.
            const int dx = shift(clip(sigma * y), i);
            const int dy = shift(clip(sigma * x), i);
            x = clip(x - dx);
            y = clip(y + dy);
            z = clip(z - sigma * angles_[i]);
        }
        return {x, y, z};
    }

    int iterations_;
    int inverse_gain_;
    std::vector<int> angles_;

public:
    struct Vectoring { double magnitude, angle; };
    struct Trig { double cosine, sine; };

    explicit FixedCordic(int iterations) : iterations_(iterations) {
        if (iterations <= 0) throw std::invalid_argument("CORDIC requires positive iterations");
        double gain = 1.0;
        for (int i = 0; i < iterations; ++i) {
            const double factor = std::ldexp(1.0, -i);
            gain *= std::sqrt(1.0 + factor * factor);
            // Beyond this point both the angle and shift quantize to zero.
            if (i <= Fraction + 1) angles_.push_back(encode(std::atan(factor)));
        }
        inverse_gain_ = encode(1.0 / gain);
    }

    int iterations() const { return iterations_; }

    Vectoring vectoring(double x, double y) const {
        int z = 0;
        if (x < 0) {
            const double original_x = x;
            const bool upper = y >= 0;
            x = upper ? y : -y;
            y = upper ? -original_x : original_x;
            z = encode(upper ? half_pi : -half_pi);
        }
        auto s = run<true>(encode(x), encode(y), z);
        const auto mag = static_cast<int64_t>(clip(std::abs(s.x))) * inverse_gain_;
        return {decode(static_cast<int>((mag + scale / 2) >> Fraction)), decode(s.z)};
    }

    Trig trig(double angle) const {
        int x = inverse_gain_, y = 0, z = encode(angle);
        while (decode(z) > half_pi) {
            z = encode(decode(z) - half_pi);
            const int prev = x;
            x = -y;
            y = prev;
        }
        while (decode(z) < -half_pi) {
            z = encode(decode(z) + half_pi);
            const int prev = x;
            x = y;
            y = -prev;
        }
        auto s = run<false>(x, y, z);
        return {decode(s.x), decode(s.y)};
    }
};
} // namespace SIG
