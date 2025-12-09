/**
 * @file cordic.cpp
 * @brief Standalone CORDIC implementation
 */

#include "cordic.h"

#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>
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

    // Configure quantizer
    QuantizerConfig qcfg;
    qcfg.enabled = config_.enable_fixed_point;
    qcfg.sign_type = config_.sign_type;
    qcfg.integer_bits = config_.integer_bits;
    qcfg.fractional_bits = config_.fractional_bits;
    qcfg.saturation = config_.saturation;
    qcfg.rounding = config_.rounding;
    quantizer_.configure(qcfg);

    // Build atan lookup table and compute gain
    atan_table_.reserve(config_.iterations);
    gain_ = 1.0;
    for (int i = 0; i < config_.iterations; ++i) {
        double pow2_neg_i = std::ldexp(1.0, -i);
        atan_table_.push_back(std::atan(pow2_neg_i));
        gain_ *= std::sqrt(1.0 + pow2_neg_i * pow2_neg_i);
    }
    inverse_gain_ = 1.0 / gain_;
}

Cordic::State Cordic::run(double x, double y, double z, Mode mode) const {
    x = quantize(x);
    y = quantize(y);
    z = quantize(z);

    for (int i = 0; i < config_.iterations; ++i) {
        double x_prev = x;
        double y_prev = y;
        double shift_x = std::ldexp(x_prev, -i);
        double shift_y = std::ldexp(y_prev, -i);

        double sigma = 0.0;
        if (mode == Mode::kVectoring) {
            sigma = (y_prev >= 0.0) ? -1.0 : 1.0;
        } else {
            sigma = (z >= 0.0) ? 1.0 : -1.0;
        }

        x = quantize(x_prev - sigma * shift_y);
        y = quantize(y_prev + sigma * shift_x);
        z = quantize(z - sigma * atan_table_[i]);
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
    return quantizer_.quantize(value);
}

void run_cordic_tests(bool verbose) {
    // Float mode test
    CordicConfig float_config;
    float_config.iterations = 24;
    float_config.enable_fixed_point = false;
    Cordic float_cordic(float_config);
    verify_vector_cases(float_cordic, 1e-7, 1e-7, 1e-6, "[CORDIC float]", verbose);
    verify_trig_cases(float_cordic, 1e-7, "[CORDIC float]", verbose);

    // Fixed-point mode test
    CordicConfig fixed_config;
    fixed_config.iterations = 18;
    fixed_config.enable_fixed_point = true;
    fixed_config.integer_bits = 8;
    fixed_config.fractional_bits = 12;
    fixed_config.saturation = SYMMETRIC_SAT;
    fixed_config.rounding = ROUND_NEAREST;
    Cordic fixed_cordic(fixed_config);
    verify_vector_cases(fixed_cordic, 1e-2, 2e-2, 5e-3, "[CORDIC fixed]", verbose);
    verify_trig_cases(fixed_cordic, 2e-2, "[CORDIC fixed]", verbose);

    std::cout << "CORDIC tests passed (float + fixed)\n";
}

