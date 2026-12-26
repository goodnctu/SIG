#include "cordic.h"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <sstream>
#include <string>

namespace {

constexpr double kPi = 3.14159265358979323846;

struct VectorCase {
    double x;
    double y;
};

constexpr VectorCase kVectorCases[] = {
    {3.0, 4.0},
    {-2.75, 1.25},
    {0.0, 1.0},
    {1.0, 0.0},
    {-1.0, -1.0},
    {7.5, -2.25},
};

constexpr double kTrigCases[] = {
    0.0,
    kPi / 6.0,
    kPi / 3.0,
    -kPi / 4.0,
    kPi / 2.0,
    -2.0 * kPi / 3.0,
};

void verify_vector_cases(const Cordic& cordic,
                         double magnitude_tol,
                         double angle_tol,
                         double residual_tol,
                         const std::string& label,
                         bool verbose) {
    for (const auto& c : kVectorCases) {
        auto result = cordic.vectoring(c.x, c.y);
        double expected_mag = std::hypot(c.x, c.y);
        double expected_angle = std::atan2(c.y, c.x);
        double magnitude_error = std::abs(result.magnitude - expected_mag);
        double angle_error = std::abs(result.angle - expected_angle);
        double residual = std::abs(result.final_y);

        if (verbose) {
            std::cout << label << " vec(" << c.x << ", " << c.y << ") -> "
                      << "mag=" << result.magnitude << " (ref " << expected_mag
                      << ", err " << magnitude_error << "), angle=" << result.angle
                      << " (ref " << expected_angle << ", err " << angle_error
                      << "), residual_y=" << residual << '\n';
        }

        if (magnitude_error > magnitude_tol) {
            std::ostringstream oss;
            oss << label << " magnitude test failed for (" << c.x << ", " << c.y
                << ") expected " << expected_mag << " got " << result.magnitude
                << " (error " << magnitude_error << ", final_x " << result.final_x << ")";
            throw std::runtime_error(oss.str());
        }

        if (angle_error > angle_tol) {
            std::ostringstream oss;
            oss << label << " angle test failed for (" << c.x << ", " << c.y
                << ") expected " << expected_angle << " got " << result.angle
                << " (error " << angle_error << ")";
            throw std::runtime_error(oss.str());
        }

        if (residual > residual_tol) {
            std::ostringstream oss;
            oss << label << " residual y too large for (" << c.x << ", " << c.y
                << ") residual " << result.final_y;
            throw std::runtime_error(oss.str());
        }
    }
}

void verify_trig_cases(const Cordic& cordic,
                       double trig_tol,
                       const std::string& label,
                       bool verbose) {
    for (double angle : kTrigCases) {
        auto trig = cordic.trig(angle);
        double expected_cos = std::cos(angle);
        double expected_sin = std::sin(angle);
        double cos_error = std::abs(trig.first - expected_cos);
        double sin_error = std::abs(trig.second - expected_sin);

        if (verbose) {
            std::cout << label << " trig(angle=" << angle << ") -> "
                      << "cos=" << trig.first << " (ref " << expected_cos
                      << ", err " << cos_error << "), "
                      << "sin=" << trig.second << " (ref " << expected_sin
                      << ", err " << sin_error << ")\n";
        }

        if (cos_error > trig_tol) {
            std::ostringstream oss;
            oss << label << " cosine test failed for angle " << angle << " expected "
                << expected_cos << " got " << trig.first << " (error " << cos_error << ")";
            throw std::runtime_error(oss.str());
        }

        if (sin_error > trig_tol) {
            std::ostringstream oss;
            oss << label << " sine test failed for angle " << angle << " expected "
                << expected_sin << " got " << trig.second << " (error " << sin_error << ")";
            throw std::runtime_error(oss.str());
        }
    }
}

}  // namespace

Cordic::Cordic(const CordicConfig& config) : config_(config) {
    if (config_.iterations <= 0) {
        throw std::invalid_argument("CORDIC requires at least one iteration");
    }

    qz_ = quantizer_.set_qz(config_.sign_type,
                            config_.integer_bits,
                            config_.fractional_bits,
                            config_.saturation,
                            config_.rounding,
                            config_.enable_fixed_point);

    atan_table_.reserve(config_.iterations);
    gain_ = 1.0;
    for (int i = 0; i < config_.iterations; ++i) {
        double pow2_neg_i = std::ldexp(1.0, -i);
        atan_table_.push_back(std::atan(pow2_neg_i));
        pow2_table_.push_back(pow2_neg_i);
        gain_ *= std::sqrt(1.0 + pow2_neg_i * pow2_neg_i);
    }
    inverse_gain_ = 1.0 / gain_;
    build_int_steps();
}

// In fixed point every x, y, z is an integer number of LSBs, and so is the rounded
// result of each step. run_int() works on those integers directly. That matches the
// double arithmetic of run_double() exactly as long as the latter is itself exact:
// x +/- y * 2^-i has to fit a double, and z +/- atan(2^-i) must not land so close to
// a rounding boundary that the double rounding error could matter. Any format that
// does not meet this keeps using run_double().
void Cordic::build_int_steps() {
    const int bits = config_.integer_bits + config_.fractional_bits + 1;
    if (!config_.enable_fixed_point || !QUAN::is_supported(qz_) || config_.sign_type != SIGNED ||
        config_.integer_bits < 0 || bits < 2 || bits > 40 || bits + config_.iterations > 50) {
        return;
    }

    // |z| < 2^(bits-1) LSBs, so the double result of z +/- atan is off by at most
    // 2^(bits-54) LSBs.
    const double margin = std::ldexp(1.0, bits - 53);

    std::vector<IntStep> steps;
    for (double atan_value : atan_table_) {
        const double lsbs = std::ldexp(atan_value, config_.fractional_bits);
        const double offset = config_.rounding == ROUND ? 0.5 : 0.0;
        const double boundary_distance = std::abs(lsbs + offset - std::round(lsbs + offset));
        if (boundary_distance <= margin) {
            return;
        }
        steps.push_back({static_cast<int64_t>(std::floor(-lsbs + offset)),
                         static_cast<int64_t>(std::floor(lsbs + offset))});
    }
    lsb_ = std::ldexp(1.0, -config_.fractional_bits);
    int_steps_ = std::move(steps);
}

template <Cordic::Mode kMode, Sat_type kSat, Rnd_type kRnd>
Cordic::State Cordic::run_int(double x_in, double y_in, double z_in) const {
    int64_t x = QUAN::quan_to_int(x_in, qz_);
    int64_t y = QUAN::quan_to_int(y_in, qz_);
    int64_t z = QUAN::quan_to_int(z_in, qz_);

    const int bits = config_.integer_bits + config_.fractional_bits + 1;
    const int64_t ub = (int64_t{1} << (bits - 1)) - 1;
    const int64_t lb = kSat == SYMSAT ? -ub : -ub - 1;

    auto limit = [=](int64_t v) -> int64_t {
        if (kSat == WRAP) {
            v &= (int64_t{1} << bits) - 1;
            return v > ub ? v - (int64_t{1} << bits) : v;
        }
        v = v > ub ? ub : v;
        return v < lb ? lb : v;
    };

    const int iterations = config_.iterations;
    const IntStep* const steps = int_steps_.data();
    for (int i = 0; i < iterations; ++i) {
        // neg = -1 if sigma is -1, else 0; (v ^ neg) - neg is sigma * v
        const int64_t neg = kMode == Mode::kVectoring ? ~(y >> 63) : (z >> 63);
        // a + b * 2^-i, rounded
        auto step = [=](int64_t a, int64_t b) -> int64_t {
            const int64_t sum = a * (int64_t{1} << i) + b;
            if (kRnd == TRUNC || i == 0) {
                return sum >> i;
            }
            return (sum + (int64_t{1} << (i - 1)) + (sum >> 63)) >> i;  // half away from zero
        };
        const int64_t x_next = limit(step(x, -((y ^ neg) - neg)));
        const int64_t y_next = limit(step(y, (x ^ neg) - neg));
        z = limit(z + (neg ? steps[i].neg : steps[i].pos));
        x = x_next;
        y = y_next;
    }

    return {static_cast<double>(x) * lsb_, static_cast<double>(y) * lsb_, static_cast<double>(z) * lsb_};
}

template <Cordic::Mode kMode>
Cordic::State Cordic::run_int(double x, double y, double z) const {
    if (config_.rounding == ROUND) {
        switch (config_.saturation) {
            case SYMSAT:  return run_int<kMode, SYMSAT, ROUND>(x, y, z);
            case ASYMSAT: return run_int<kMode, ASYMSAT, ROUND>(x, y, z);
            default:      return run_int<kMode, WRAP, ROUND>(x, y, z);
        }
    }
    switch (config_.saturation) {
        case SYMSAT:  return run_int<kMode, SYMSAT, TRUNC>(x, y, z);
        case ASYMSAT: return run_int<kMode, ASYMSAT, TRUNC>(x, y, z);
        default:      return run_int<kMode, WRAP, TRUNC>(x, y, z);
    }
}

Cordic::State Cordic::run(double x, double y, double z, Mode mode) const {
    if (!int_steps_.empty()) {
        return mode == Mode::kVectoring ? run_int<Mode::kVectoring>(x, y, z)
                                        : run_int<Mode::kRotation>(x, y, z);
    }
    return config_.enable_fixed_point ? run_double<true>(x, y, z, mode)
                                      : run_double<false>(x, y, z, mode);
}

template <bool kFixed>
Cordic::State Cordic::run_double(double x, double y, double z, Mode mode) const {
    auto q = [this](double v) { return kFixed ? quantize(v) : v; };

    x = q(x);
    y = q(y);
    z = q(z);

    const int iterations = config_.iterations;
    const double* const pow2 = pow2_table_.data();
    const double* const atan_values = atan_table_.data();
    for (int i = 0; i < iterations; ++i) {
        const double shift_x = x * pow2[i];
        const double shift_y = y * pow2[i];

        double sigma = 0.0;
        if (mode == Mode::kVectoring) {
            sigma = (y >= 0.0) ? -1.0 : 1.0;
        } else {
            sigma = (z >= 0.0) ? 1.0 : -1.0;
        }

        x = q(x - sigma * shift_y);
        y = q(y + sigma * shift_x);
        z = q(z - sigma * atan_values[i]);
    }

    return {x, y, z};
}

CordicVectoringResult Cordic::vectoring(double x, double y) const {
    double angle = 0.0;
    if (x < 0.0) {
        if (y >= 0.0) {
            double tmp = x;
            x = y;
            y = -tmp;
            angle = kPi / 2.0;
        } else {
            double tmp = x;
            x = -y;
            y = tmp;
            angle = -kPi / 2.0;
        }
    }

    State state = run(x, y, angle, Mode::kVectoring);
    double magnitude = std::abs(state.x) * inverse_gain_;
    return {magnitude, state.z, state.x, state.y};
}

CordicRotationResult Cordic::rotation(double x, double y, double angle) const {
    double adjusted_angle = angle;
    const double half_pi = kPi / 2.0;

    while (adjusted_angle > half_pi) {
        double tmp = x;
        x = -y;
        y = tmp;
        adjusted_angle -= half_pi;
    }
    while (adjusted_angle < -half_pi) {
        double tmp = x;
        x = y;
        y = -tmp;
        adjusted_angle += half_pi;
    }

    State state = run(x, y, adjusted_angle, Mode::kRotation);
    return {state.x, state.y, state.z};
}

std::pair<double, double> Cordic::trig(double angle) const {
    auto state = rotation(inverse_gain_, 0.0, angle);
    return {state.final_x, state.final_y};
}

double Cordic::quantize(double value) const {
    if (!config_.enable_fixed_point) {
        return value;
    }
    return quantizer_.quan(value, qz_);
}

void run_cordic_tests(bool verbose) {
    CordicConfig float_config;
    float_config.iterations = 24;
    float_config.enable_fixed_point = false;
    Cordic float_cordic(float_config);
    verify_vector_cases(float_cordic, 1e-7, 1e-7, 1e-6, "[CORDIC float]", verbose);
    verify_trig_cases(float_cordic, 1e-7, "[CORDIC float]", verbose);

    CordicConfig fixed_config;
    fixed_config.iterations = 18;
    fixed_config.enable_fixed_point = true;
    fixed_config.integer_bits = 8;
    fixed_config.fractional_bits = 12;
    fixed_config.saturation = SYMSAT;
    fixed_config.rounding = ROUND;
    Cordic fixed_cordic(fixed_config);
    verify_vector_cases(fixed_cordic, 1e-2, 2e-2, 5e-3, "[CORDIC fixed]", verbose);
    verify_trig_cases(fixed_cordic, 2e-2, "[CORDIC fixed]", verbose);

    std::cout << "CORDIC tests passed (float + fixed)\n";
}

