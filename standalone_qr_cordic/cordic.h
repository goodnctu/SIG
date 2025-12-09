/**
 * @file cordic.h
 * @brief Standalone CORDIC (COordinate Rotation DIgital Computer) implementation
 * 
 * This is a self-contained implementation that does not depend on external
 * quantization libraries. It includes a built-in fixed-point quantizer.
 * 
 * Features:
 * - Vectoring mode: Convert (x,y) to polar coordinates (magnitude, angle)
 * - Rotation mode: Rotate a vector by a given angle
 * - Trigonometric functions: Compute cos/sin using CORDIC
 * - Optional fixed-point quantization support
 * 
 * Usage:
 *   CordicConfig cfg;
 *   cfg.iterations = 16;
 *   cfg.enable_fixed_point = false;  // Use floating-point
 *   Cordic cordic(cfg);
 *   
 *   auto result = cordic.vectoring(3.0, 4.0);
 *   // result.magnitude ≈ 5.0, result.angle ≈ 0.927 rad
 */

#ifndef STANDALONE_CORDIC_H_
#define STANDALONE_CORDIC_H_

#include <cmath>
#include <utility>
#include <vector>

// ============================================================================
// Built-in Fixed-Point Quantizer (replaces quan_fxp.h dependency)
// ============================================================================

enum SignType {
    SIGNED_TYPE = 0,
    UNSIGNED_TYPE
};

enum SatType {
    SYMMETRIC_SAT = 0,  // Symmetric saturation: [-max, +max]
    ASYMMETRIC_SAT,     // Asymmetric saturation: [-max-1, +max]
    WRAP_AROUND         // Wrap around (overflow)
};

enum RoundType {
    ROUND_NEAREST = 0,  // Round to nearest
    TRUNCATE            // Truncate (floor)
};

struct QuantizerConfig {
    bool enabled = false;
    SignType sign_type = SIGNED_TYPE;
    int integer_bits = 4;      // Number of integer bits (excluding sign bit)
    int fractional_bits = 14;  // Number of fractional bits
    SatType saturation = SYMMETRIC_SAT;
    RoundType rounding = ROUND_NEAREST;
};

/**
 * @brief Simple fixed-point quantizer
 */
class Quantizer {
public:
    Quantizer() = default;
    
    void configure(const QuantizerConfig& cfg) {
        config_ = cfg;
        if (cfg.enabled) {
            // Use ldexp instead of pow for 2^n - much faster (bit manipulation vs general computation)
            scale_ = std::ldexp(1.0, cfg.fractional_bits);  // 2^fractional_bits
            inv_scale_ = std::ldexp(1.0, -cfg.fractional_bits);  // 2^(-fractional_bits)
            
            int total_bits = cfg.integer_bits + cfg.fractional_bits;
            if (cfg.sign_type == SIGNED_TYPE) {
                total_bits += 1;  // Add sign bit
                max_int_ = (1LL << (total_bits - 1)) - 1;
                if (cfg.saturation == ASYMMETRIC_SAT) {
                    min_int_ = -(1LL << (total_bits - 1));
                } else {
                    min_int_ = -max_int_;
                }
            } else {
                max_int_ = (1LL << total_bits) - 1;
                min_int_ = 0;
            }
        }
    }
    
    double quantize(double value) const {
        if (!config_.enabled) {
            return value;
        }
        
        double scaled = value * scale_;
        
        // Rounding
        double rounded;
        if (config_.rounding == ROUND_NEAREST) {
            rounded = std::floor(scaled + 0.5);
        } else {
            rounded = std::floor(scaled);
        }
        
        long long quant_int = static_cast<long long>(rounded);
        
        // Saturation
        if (config_.saturation != WRAP_AROUND) {
            if (quant_int > max_int_) {
                quant_int = max_int_;
            } else if (quant_int < min_int_) {
                quant_int = min_int_;
            }
        } else {
            // Wrap around - mask to total bits
            int total_bits = config_.integer_bits + config_.fractional_bits;
            if (config_.sign_type == SIGNED_TYPE) {
                total_bits += 1;
            }
            long long mask = (1LL << total_bits) - 1;
            quant_int &= mask;
            // Sign extend if needed
            if (config_.sign_type == SIGNED_TYPE && (quant_int & (1LL << (total_bits - 1)))) {
                quant_int |= ~mask;
            }
        }
        
        return static_cast<double>(quant_int) * inv_scale_;
    }
    
private:
    QuantizerConfig config_;
    double scale_ = 1.0;
    double inv_scale_ = 1.0;
    long long max_int_ = 0;
    long long min_int_ = 0;
};

// ============================================================================
// CORDIC Configuration and Result Types
// ============================================================================

struct CordicConfig {
    int iterations = 16;
    bool enable_fixed_point = false;
    SignType sign_type = SIGNED_TYPE;
    int integer_bits = 4;       // Excludes sign bit
    int fractional_bits = 14;
    SatType saturation = SYMMETRIC_SAT;
    RoundType rounding = ROUND_NEAREST;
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

// ============================================================================
// CORDIC Class
// ============================================================================

class Cordic {
public:
    explicit Cordic(const CordicConfig& config = CordicConfig());

    /**
     * @brief Vectoring mode: Convert (x,y) to polar coordinates
     * @param x X coordinate
     * @param y Y coordinate
     * @return Magnitude and angle (in radians)
     */
    CordicVectoringResult vectoring(double x, double y) const;
    
    /**
     * @brief Rotation mode: Rotate vector (x,y) by angle
     * @param x X coordinate
     * @param y Y coordinate
     * @param angle Rotation angle in radians
     * @return Rotated vector coordinates
     */
    CordicRotationResult rotation(double x, double y, double angle) const;
    
    /**
     * @brief Compute cos and sin of an angle
     * @param angle Angle in radians
     * @return Pair of (cos(angle), sin(angle))
     */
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
    mutable Quantizer quantizer_;
    std::vector<double> atan_table_;
    double gain_;
    double inverse_gain_;
};

// ============================================================================
// Test Function
// ============================================================================

void run_cordic_tests(bool verbose = false);

#endif  // STANDALONE_CORDIC_H_

