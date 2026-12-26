#pragma once

#include "sig_com.h"
#include <cstdint>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <array>
#include <utility>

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
    static SIG_HOT_INLINE void step(State& s, int i, int angle) {
        const int sigma = (Vectoring ? s.y < 0 : s.z >= 0) ? 1 : -1;
        int x = sigma * s.x;
        int y = sigma * s.y;
        // Negating -limit is the only possible intermediate overflow.
        // For shift >= 1, limit and limit-1 round to the same code.
        if (i == 0) {
            x = std::min(x, limit - 1);
            y = std::min(y, limit - 1);
        }
        s.x = clip(s.x - shift(y, i));
        s.y = clip(s.y + shift(x, i));
        s.z = clip(s.z - sigma * angle);
    }

    template<bool Vectoring, std::size_t... I>
    State full(State s, std::index_sequence<I...>) const {
        (step<Vectoring>(s, I, angles_[I]), ...);
        return s;
    }

    template<bool Vectoring>
    State run(int x, int y, int z) const {
        State s{x, y, z};
        // All later coefficients round to zero. Expose the active shift
        // counts as constants when the caller runs the full pipeline.
        if (iterations_ >= Fraction + 2)
            return full<Vectoring>(s, std::make_index_sequence<Fraction + 2>{});
        for (int i = 0; i < iterations_; ++i)
            step<Vectoring>(s, i, angles_[i]);
        return s;
    }

    int iterations_;
    int inverse_gain_;
    std::array<int, Fraction + 2> angles_{};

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
            if (i <= Fraction + 1) angles_[i] = encode(std::atan(factor));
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
