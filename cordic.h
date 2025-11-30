#ifndef SIG_CORDIC_H_
#define SIG_CORDIC_H_

#include "quan_fxp/header/quan_fxp.h"

#include <utility>
#include <vector>

struct CordicConfig {
    int iterations = 16;
    bool enable_fixed_point = true;
    Sign_type sign_type = SIGNED;
    int integer_bits = 4;  // excludes sign bit
    int fractional_bits = 14;
    Sat_type saturation = SYMSAT;
    Rnd_type rounding = ROUND;
};

struct CordicVectoringResult {
    double magnitude{};
    double angle{};
    double final_x{};
    double final_y{};
};

struct CordicRotationResult {
    double final_x{};
    double final_y{};
    double residual_angle{};
};

class Cordic {
public:
    explicit Cordic(const CordicConfig& config = CordicConfig());

    CordicVectoringResult vectoring(double x, double y) const;
    CordicRotationResult rotation(double x, double y, double angle) const;
    std::pair<double, double> trig(double angle) const;

    double gain() const { return gain_; }
    double inverse_gain() const { return inverse_gain_; }
    const CordicConfig& config() const { return config_; }

private:
    enum class Mode { kVectoring, kRotation };
    struct State {
        double x;
        double y;
        double z;
    };

    State run(double x, double y, double z, Mode mode) const;
    double quantize(double value) const;

    CordicConfig config_;
    mutable QUAN quantizer_;
    QZ_OBJ qz_;
    std::vector<double> atan_table_;
    double gain_;
    double inverse_gain_;
};

void run_cordic_tests(bool verbose = false);

#endif  // SIG_CORDIC_H_

