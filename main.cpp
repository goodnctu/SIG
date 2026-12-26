#include "sig_vec.h"
#include "sig_cordic.h"
#include "sig_itpp_cov.h"
#include "quan_fxp/header/quan_fxp.h"
#include "cordic.h"
#include "qr2x2.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdlib>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

void sig_test_size();
void sig_test_op();
void sig_test_list();
void sig_test_json();
void sig_file_test();
void sig_perf();
void sig_test_hd();

namespace {

QUAN g_quan;

QZ_OBJ make_default_qz() {
    const int total_bits = 9;   // matches SIG's fx_ settings (s9.4)
    const int frac_bits = 4;
    const int integer_bits = total_bits - frac_bits - 1; // exclude sign bit
    return g_quan.set_qz(SIGNED, integer_bits, frac_bits, SYMSAT, ROUND, false);
}

struct QuantizationParams {
    double scale{};
    double inv_scale{};
    long long max_int{};
    long long min_int{};
};

QuantizationParams make_quant_params(const QZ_OBJ& qz) {
    QuantizationParams params;
    params.scale = std::pow(2.0, qz.fbw);
    params.inv_scale = 1.0 / params.scale;
    const int total_bits = qz.ibw + qz.fbw + (qz.sign_type == SIGNED ? 1 : 0);

    if (qz.sign_type == SIGNED) {
        params.max_int = (1LL << (total_bits - 1)) - 1;
        if (qz.sat_type == ASYMSAT) {
            params.min_int = -(1LL << (total_bits - 1));
        } else {
            params.min_int = -params.max_int;
        }
    } else {
        params.max_int = (1LL << total_bits) - 1;
        params.min_int = 0;
    }

    return params;
}

const QZ_OBJ g_scalar_qz = make_default_qz();
const QuantizationParams g_quant_params = make_quant_params(g_scalar_qz);

double apply_stl_quantization(double value) {
    if (!g_scalar_qz.fxp_enb) {
        return value;
    }

    double scaled = value * g_quant_params.scale;

    double rounded = std::floor(scaled + 0.5);
    long long quant_int = static_cast<long long>(rounded);

    if (quant_int > g_quant_params.max_int) {
        quant_int = g_quant_params.max_int;
    } else if (quant_int < g_quant_params.min_int) {
        quant_int = g_quant_params.min_int;
    }

    return static_cast<double>(quant_int) * g_quant_params.inv_scale;
}

std::complex<double> apply_stl_complex_quantization(const std::complex<double>& value) {
    return {apply_stl_quantization(value.real()), apply_stl_quantization(value.imag())};
}

volatile double g_sink = 0.0;

inline void do_not_optimize(double value) {
    g_sink += value;
}

inline void do_not_optimize_complex(const std::complex<double>& value) {
    do_not_optimize(value.real() + value.imag());
}

template <typename Func>
double measure(size_t iterations, Func&& func) {
    auto start = std::chrono::steady_clock::now();
    for (size_t i = 0; i < iterations; ++i) {
        func(i);
    }
    auto end = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(end - start).count();
}

struct OperationTimings {
    double assign_ms{};
    double add_ms{};
    double sub_ms{};
    double mul_ms{};
    double reset_ms{};
};

struct ComparisonResult {
    OperationTimings sig;
    OperationTimings stl;
    std::string details;
};

bool env_flag_enabled(const char* name, bool default_value = false) {
    const char* value = std::getenv(name);
    if (!value) {
        return default_value;
    }
    std::string normalized(value);
    std::transform(normalized.begin(), normalized.end(), normalized.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    if (normalized.empty()) {
        return true;
    }
    if (normalized == "0" || normalized == "false" || normalized == "off" || normalized == "no") {
        return false;
    }
    return true;
}

constexpr double kPiApprox = 3.14159265358979323846;
constexpr int kSigCordicIterations = 18;
constexpr int kSigCordicTotalBits = 21;
constexpr int kSigCordicFracBits = 12;

SIG::par_t make_sig_precise_scalar_par(const std::string& module, const std::string& node) {
    SIG::par_t par = SIG::par_();
    par.name = SIG::name_(module, node);
    par.dim = SIG::dim_();
    par.fx = SIG::fx_(true, SIG::Signed, kSigCordicTotalBits, kSigCordicFracBits, SIG::Sat, SIG::Rnd);
    par.file = SIG::fi_(SIG::ff_off);
    return par;
}

#if SIG_USE_ITPP_SIG_FX_DOUBLE || defined(FX_OVERFLOW_CHECK_REPORT) || defined(SIG_REFERENCE_CORDIC)
std::vector<double> build_cordic_atan_table(int iterations) {
    std::vector<double> table(iterations);
    for (int i = 0; i < iterations; ++i) {
        table[i] = std::atan(std::ldexp(1.0, -i));
    }
    return table;
}

double build_cordic_inverse_gain(int iterations) {
    double gain = 1.0;
    for (int i = 0; i < iterations; ++i) {
        double value = std::ldexp(1.0, -i);
        gain *= std::sqrt(1.0 + value * value);
    }
    return 1.0 / gain;
}

struct SigCordicVectoringResult {
    double magnitude{};
    double angle{};
};

struct SigCordicTrigResult {
    double cosine{};
    double sine{};
};

class SigCordicEngine {
public:
    explicit SigCordicEngine(int iterations)
        : iterations_(iterations),
          atan_table_(build_cordic_atan_table(iterations)),
          inverse_gain_double_(build_cordic_inverse_gain(iterations)) {
        x_.set(make_sig_precise_scalar_par("sigcordic", "x"));
        y_.set(make_sig_precise_scalar_par("sigcordic", "y"));
        z_.set(make_sig_precise_scalar_par("sigcordic", "z"));
        sigma_.set(make_sig_precise_scalar_par("sigcordic", "sigma"));
        shift_.set(make_sig_precise_scalar_par("sigcordic", "shift"));
        temp1_.set(make_sig_precise_scalar_par("sigcordic", "temp1"));
        temp2_.set(make_sig_precise_scalar_par("sigcordic", "temp2"));
        temp3_.set(make_sig_precise_scalar_par("sigcordic", "temp3"));
        angle_temp_.set(make_sig_precise_scalar_par("sigcordic", "angle_tmp"));
        magnitude_.set(make_sig_precise_scalar_par("sigcordic", "magnitude"));
        inverse_gain_.set(make_sig_precise_scalar_par("sigcordic", "inverse_gain"));
        x_prev_.set(make_sig_precise_scalar_par("sigcordic", "x_prev"));
        y_prev_.set(make_sig_precise_scalar_par("sigcordic", "y_prev"));
        atan_value_.set(make_sig_precise_scalar_par("sigcordic", "atan_val"));
        inverse_gain_ = inverse_gain_double_;
    }

    SigCordicVectoringResult vectoring(double x_in, double y_in) {
        x_ = x_in;
        y_ = y_in;
        angle_temp_ = 0.0;
        if (x_in < 0.0) {
            if (y_in >= 0.0) {
                temp1_ = y_in;
                temp2_ = -x_in;
                x_ = temp1_.v.v;
                y_ = temp2_.v.v;
                angle_temp_ = kPiApprox / 2.0;
            } else {
                temp1_ = -y_in;
                temp2_ = x_in;
                x_ = temp1_.v.v;
                y_ = temp2_.v.v;
                angle_temp_ = -kPiApprox / 2.0;
            }
        }
        z_ = angle_temp_.v.v;

        for (int i = 0; i < iterations_; ++i) {
            sigma_ = (y_.v.v >= 0.0) ? -1.0 : 1.0;
            x_prev_ = x_.v.v;
            y_prev_ = y_.v.v;
            shift_ = std::ldexp(1.0, -i);

            temp1_ = sigma_.v * y_prev_.v;
            temp1_ = temp1_.v * shift_.v;
            temp2_ = x_prev_.v - temp1_.v;
            x_ = temp2_.v.v;

            temp1_ = sigma_.v * x_prev_.v;
            temp1_ = temp1_.v * shift_.v;
            temp2_ = y_prev_.v + temp1_.v;
            y_ = temp2_.v.v;

            atan_value_ = atan_table_[i];
            temp1_ = sigma_.v * atan_value_.v;
            temp2_ = z_.v - temp1_.v;
            z_ = temp2_.v.v;
        }

        magnitude_ = x_.v.v;
        if (magnitude_.v.v < 0.0) {
            magnitude_ = -magnitude_.v.v;
        }
        temp1_ = magnitude_.v * inverse_gain_.v;
        magnitude_ = temp1_.v.v;
        return {magnitude_.v.v, z_.v.v};
    }

    SigCordicTrigResult trig(double angle) {
        const double half_pi = kPiApprox / 2.0;
        angle_temp_ = angle;
        x_ = inverse_gain_.v.v;
        y_ = 0.0;
        while (angle_temp_.v.v > half_pi) {
            angle_temp_ = angle_temp_.v.v - half_pi;
            temp1_ = -y_.v.v;
            temp2_ = x_.v.v;
            x_ = temp1_.v.v;
            y_ = temp2_.v.v;
        }
        while (angle_temp_.v.v < -half_pi) {
            angle_temp_ = angle_temp_.v.v + half_pi;
            temp1_ = y_.v.v;
            temp2_ = -x_.v.v;
            x_ = temp1_.v.v;
            y_ = temp2_.v.v;
        }
        z_ = angle_temp_.v.v;

        for (int i = 0; i < iterations_; ++i) {
            sigma_ = (z_.v.v >= 0.0) ? 1.0 : -1.0;
            x_prev_ = x_.v.v;
            y_prev_ = y_.v.v;
            shift_ = std::ldexp(1.0, -i);

            temp1_ = sigma_.v * y_prev_.v;
            temp1_ = temp1_.v * shift_.v;
            temp2_ = x_prev_.v - temp1_.v;
            x_ = temp2_.v.v;

            temp1_ = sigma_.v * x_prev_.v;
            temp1_ = temp1_.v * shift_.v;
            temp2_ = y_prev_.v + temp1_.v;
            y_ = temp2_.v.v;

            atan_value_ = atan_table_[i];
            temp1_ = sigma_.v * atan_value_.v;
            temp2_ = z_.v - temp1_.v;
            z_ = temp2_.v.v;
        }

        return {x_.v.v, y_.v.v};
    }

    int iterations() const { return iterations_; }

private:
    int iterations_;
    std::vector<double> atan_table_;
    double inverse_gain_double_;
    SIG::sig_f x_;
    SIG::sig_f y_;
    SIG::sig_f z_;
    SIG::sig_f sigma_;
    SIG::sig_f shift_;
    SIG::sig_f temp1_;
    SIG::sig_f temp2_;
    SIG::sig_f temp3_;
    SIG::sig_f angle_temp_;
    SIG::sig_f magnitude_;
    SIG::sig_f inverse_gain_;
    SIG::sig_f x_prev_;
    SIG::sig_f y_prev_;
    SIG::sig_f atan_value_;
};

#else
using SigCordicEngine = SIG::FixedCordic<kSigCordicTotalBits, kSigCordicFracBits>;
#endif

class SigQRProcessor {
public:
    explicit SigQRProcessor(int iterations) : cordic_(iterations) {
        c_.set(make_sig_precise_scalar_par("sigqr", "c"));
        s_.set(make_sig_precise_scalar_par("sigqr", "s"));
        tmp_.set(make_sig_precise_scalar_par("sigqr", "tmp"));
    }

    QR2x2Result decompose(const Matrix2x2& A) {
        auto vec = cordic_.vectoring(A.a00, A.a10);
        auto cs = cordic_.trig(vec.angle);
        c_ = cs.cosine;
        s_ = cs.sine;
        tmp_ = vec.magnitude;

        Matrix2x2 Q{c_.v.v, -s_.v.v, s_.v.v, c_.v.v};
        Matrix2x2 R{};
        R.a00 = tmp_.v.v;

        tmp_ = c_.v.v * A.a01 - s_.v.v * A.a11;
        R.a01 = tmp_.v.v;
        R.a10 = 0.0;
        tmp_ = s_.v.v * A.a01 + c_.v.v * A.a11;
        R.a11 = tmp_.v.v;
        return {Q, R};
    }

    QR4x4Result decompose4(const Matrix4x4& A) {
        Matrix4x4 R = A;
        Matrix4x4 Qt{};
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                Qt(r, c) = (r == c) ? 1.0 : 0.0;
            }
        }

        auto apply_rows = [](Matrix4x4& M, int i, int j, double c, double s, int col_start) {
            for (int col = col_start; col < 4; ++col) {
                double row_i = M(i, col);
                double row_j = M(j, col);
                M(i, col) = c * row_i + s * row_j;
                M(j, col) = -s * row_i + c * row_j;
            }
        };

        for (int col = 0; col < 4; ++col) {
            for (int row = 3; row > col; --row) {
                double x = R(col, col);
                double y = R(row, col);
                if (std::abs(x) < 1e-12 && std::abs(y) < 1e-12) {
                    continue;
                }
                auto vec = cordic_.vectoring(x, y);
                auto cs = cordic_.trig(vec.angle);
                double c = cs.cosine;
                double s = cs.sine;
                double norm = std::hypot(c, s);
                if (norm > 0.0) {
                    c /= norm;
                    s /= norm;
                }
                apply_rows(R, col, row, c, s, col);
                apply_rows(Qt, col, row, c, s, 0);
            }
        }

        Matrix4x4 Q{};
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                Q(r, c) = Qt(c, r);
            }
        }

        for (int i = 0; i < 4; ++i) {
            if (R(i, i) < 0.0) {
                for (int col = i; col < 4; ++col) {
                    R(i, col) = -R(i, col);
                }
                for (int row = 0; row < 4; ++row) {
                    Q(row, i) = -Q(row, i);
                }
            }
        }

        return {Q, R};
    }

private:
    SigCordicEngine cordic_;
    SIG::sig_f c_;
    SIG::sig_f s_;
    SIG::sig_f tmp_;
};

void complex_fir_sig(SIG::sa_c& output, const SIG::sa_c& input, const SIG::sa_c& taps) {
    int length = static_cast<int>(input.v.size());
    int tap_len = static_cast<int>(taps.v.size());
    for (int n = 0; n < length; ++n) {
        std::complex<double> acc{0.0, 0.0};
        for (int k = 0; k < tap_len && n - k >= 0; ++k) {
            acc += input.v[n - k].v * taps.v[k].v;
        }
        output.v[n] = acc;
    }
}

void complex_fir_stl(std::vector<std::complex<double>>& output,
                     const std::vector<std::complex<double>>& input,
                     const std::vector<std::complex<double>>& taps) {
    int length = static_cast<int>(input.size());
    int tap_len = static_cast<int>(taps.size());
    for (int n = 0; n < length; ++n) {
        std::complex<double> acc{0.0, 0.0};
        for (int k = 0; k < tap_len && n - k >= 0; ++k) {
            acc += input[n - k] * taps[k];
        }
        output[n] = apply_stl_complex_quantization(acc);
    }
}

SIG::par_t make_scalar_par(const std::string& node_name) {
    SIG::par_t par = SIG::par_();
    par.name = SIG::name_("bench", node_name);
    par.dim = SIG::dim_();
    par.fx = SIG::fx_(true, SIG::Signed, 9, 4, SIG::Sat, SIG::Rnd);  // 開啟定點模擬: s9.4
    par.file = SIG::fi_(SIG::ff_off);
    return par;
}

SIG::par_t make_vector_par(const std::string& node_name, int length) {
    SIG::par_t par = SIG::par_();
    par.name = SIG::name_("bench", node_name);
    par.dim = SIG::dim_(length);
    par.fx = SIG::fx_(true, SIG::Signed, 9, 4, SIG::Sat, SIG::Rnd);  // 開啟定點模擬: s9.4
    par.file = SIG::fi_(SIG::ff_off);
    return par;
}

SIG::par_t make_matrix_par(const std::string& node_name, int rows, int cols) {
    SIG::par_t par = SIG::par_();
    par.name = SIG::name_("bench", node_name);
    par.dim = SIG::dim_(rows, cols);
    par.fx = SIG::fx_(true, SIG::Signed, 9, 4, SIG::Sat, SIG::Rnd);  // 開啟定點模擬: s9.4
    par.file = SIG::fi_(SIG::ff_off);
    return par;
}

ComparisonResult benchmark_scalar() {
    using Complex = std::complex<double>;
    const size_t iterations = 5'000'000;
    std::vector<Complex> values_a(iterations);
    std::vector<Complex> values_b(iterations);
    for (size_t i = 0; i < iterations; ++i) {
        double base = static_cast<double>(i % 1000);
        values_a[i] = Complex{base * 0.5, base * 0.125};
        values_b[i] = Complex{base * 0.25, -base * 0.0625};
    }

    SIG::sig_c sig_scalar;
    sig_scalar.set(make_scalar_par("sig_scalar"));
    SIG::sig_c sig_a;
    sig_a.set(make_scalar_par("sig_a"));
    SIG::sig_c sig_b;
    sig_b.set(make_scalar_par("sig_b"));

    OperationTimings sig_times;
    sig_times.assign_ms = measure(iterations, [&](size_t idx) {
        sig_scalar.v = values_a[idx];
        do_not_optimize_complex(sig_scalar.v.v);
    });
    sig_times.add_ms = measure(iterations, [&](size_t idx) {
        sig_a = values_a[idx];
        sig_b = values_b[idx];
        sig_scalar.v = sig_a.v + sig_b.v;
        do_not_optimize_complex(sig_scalar.v.v);
    });
    sig_times.sub_ms = measure(iterations, [&](size_t idx) {
        sig_a = values_a[idx];
        sig_b = values_b[idx];
        sig_scalar.v = sig_a.v - sig_b.v;
        do_not_optimize_complex(sig_scalar.v.v);
    });
    sig_times.mul_ms = measure(iterations, [&](size_t idx) {
        sig_a = values_a[idx];
        sig_b = values_b[idx];
        sig_scalar.v = sig_a.v * sig_b.v;
        do_not_optimize_complex(sig_scalar.v.v);
    });
    sig_times.reset_ms = measure(iterations, [&](size_t) {
        sig_scalar.reset();
        do_not_optimize_complex(sig_scalar.v.v);
    });

    Complex std_scalar{0.0, 0.0};
    Complex std_a{0.0, 0.0};
    Complex std_b{0.0, 0.0};
    OperationTimings std_times;
    std_times.assign_ms = measure(iterations, [&](size_t idx) {
        std_scalar = apply_stl_complex_quantization(values_a[idx]);
        do_not_optimize_complex(std_scalar);
    });
    std_times.add_ms = measure(iterations, [&](size_t idx) {
        std_a = apply_stl_complex_quantization(values_a[idx]);
        std_b = apply_stl_complex_quantization(values_b[idx]);
        auto res = apply_stl_complex_quantization(std_a + std_b);
        do_not_optimize_complex(res);
    });
    std_times.sub_ms = measure(iterations, [&](size_t idx) {
        std_a = apply_stl_complex_quantization(values_a[idx]);
        std_b = apply_stl_complex_quantization(values_b[idx]);
        auto res = apply_stl_complex_quantization(std_a - std_b);
        do_not_optimize_complex(res);
    });
    std_times.mul_ms = measure(iterations, [&](size_t idx) {
        std_a = apply_stl_complex_quantization(values_a[idx]);
        std_b = apply_stl_complex_quantization(values_b[idx]);
        auto res = apply_stl_complex_quantization(std_a * std_b);
        do_not_optimize_complex(res);
    });
    std_times.reset_ms = measure(iterations, [&](size_t) {
        std_scalar = apply_stl_complex_quantization(Complex{0.0, 0.0});
        do_not_optimize_complex(std_scalar);
    });

    return {sig_times, std_times, "5,000,000 iterations"};
}

ComparisonResult benchmark_vector() {
    using Complex = std::complex<double>;
    constexpr int length = 1024;
    const size_t iterations = 2000;

    SIG::sa_c vec_a;
    vec_a.set(make_vector_par("sa_a", length));
    SIG::sa_c vec_b;
    vec_b.set(make_vector_par("sa_b", length));
    SIG::sa_c vec_tmp;
    vec_tmp.set(make_vector_par("sa_tmp", length));

    OperationTimings sig_times;
    sig_times.assign_ms = measure(iterations, [&](size_t iter) {
        double base = static_cast<double>(iter % 1000);
        for (int idx = 0; idx < length; ++idx) {
            vec_a.v[idx] = Complex{base + idx, base * 0.5 - idx};
        }
        do_not_optimize_complex(vec_a.v[(iter + 7) % length].v);
    });
    sig_times.add_ms = measure(iterations, [&](size_t iter) {
        int idx = static_cast<int>(iter % length);
        vec_a.v[idx] = Complex{static_cast<double>(idx + iter), static_cast<double>(iter - idx)};
        vec_b.v[idx] = Complex{static_cast<double>(idx - iter), static_cast<double>(idx + iter * 0.5)};
        for (int i = 0; i < length; ++i) {
            vec_tmp.v[i] = vec_a.v[i] + vec_b.v[i];
        }
        do_not_optimize_complex(vec_tmp.v[(idx + 3) % length].v);
    });
    sig_times.sub_ms = measure(iterations, [&](size_t iter) {
        int idx = static_cast<int>(iter % length);
        vec_a.v[idx] = Complex{static_cast<double>(idx + iter), static_cast<double>(iter * 0.25)};
        vec_b.v[idx] = Complex{static_cast<double>(iter * 0.5), static_cast<double>(idx - iter)};
        for (int i = 0; i < length; ++i) {
            vec_tmp.v[i] = vec_a.v[i] - vec_b.v[i];
        }
        do_not_optimize_complex(vec_tmp.v[(idx + 5) % length].v);
    });
    sig_times.mul_ms = measure(iterations, [&](size_t iter) {
        int idx = static_cast<int>(iter % length);
        vec_a.v[idx] = Complex{static_cast<double>(idx + iter), static_cast<double>(idx + 1)};
        vec_b.v[idx] = Complex{static_cast<double>(idx + 1), static_cast<double>(iter)};
        for (int i = 0; i < length; ++i) {
            vec_tmp.v[i] = vec_a.v[i] * vec_b.v[i];
        }
        do_not_optimize_complex(vec_tmp.v[(idx + 11) % length].v);
    });
    sig_times.reset_ms = measure(iterations, [&](size_t) {
        vec_a.reset();
        do_not_optimize_complex(vec_a.v[0].v);
    });

    std::vector<Complex> std_vec_a(length, Complex{0.0, 0.0});
    std::vector<Complex> std_vec_b(length, Complex{0.0, 0.0});
    std::vector<Complex> std_vec_out(length, Complex{0.0, 0.0});

    OperationTimings std_times;
    std_times.assign_ms = measure(iterations, [&](size_t iter) {
        double base = static_cast<double>(iter % 1000);
        for (int idx = 0; idx < length; ++idx) {
            Complex val{base + idx, base * 0.5 - idx};
            std_vec_a[idx] = apply_stl_complex_quantization(val);
        }
        do_not_optimize_complex(std_vec_a[(iter + 7) % length]);
    });
    std_times.add_ms = measure(iterations, [&](size_t iter) {
        int idx = static_cast<int>(iter % length);
        std_vec_a[idx] = apply_stl_complex_quantization(
            Complex{static_cast<double>(idx + iter), static_cast<double>(iter - idx)});
        std_vec_b[idx] = apply_stl_complex_quantization(
            Complex{static_cast<double>(idx - iter), static_cast<double>(idx + iter * 0.5)});
        for (int i = 0; i < length; ++i) {
            std_vec_out[i] = apply_stl_complex_quantization(std_vec_a[i] + std_vec_b[i]);
        }
        do_not_optimize_complex(std_vec_out[(idx + 3) % length]);
    });
    std_times.sub_ms = measure(iterations, [&](size_t iter) {
        int idx = static_cast<int>(iter % length);
        std_vec_a[idx] = apply_stl_complex_quantization(
            Complex{static_cast<double>(idx + iter), static_cast<double>(iter * 0.25)});
        std_vec_b[idx] = apply_stl_complex_quantization(
            Complex{static_cast<double>(iter * 0.5), static_cast<double>(idx - iter)});
        for (int i = 0; i < length; ++i) {
            std_vec_out[i] = apply_stl_complex_quantization(std_vec_a[i] - std_vec_b[i]);
        }
        do_not_optimize_complex(std_vec_out[(idx + 5) % length]);
    });
    std_times.mul_ms = measure(iterations, [&](size_t iter) {
        int idx = static_cast<int>(iter % length);
        std_vec_a[idx] = apply_stl_complex_quantization(
            Complex{static_cast<double>(idx + iter), static_cast<double>(idx + 1)});
        std_vec_b[idx] = apply_stl_complex_quantization(
            Complex{static_cast<double>(idx + 1), static_cast<double>(iter)});
        for (int i = 0; i < length; ++i) {
            std_vec_out[i] = apply_stl_complex_quantization(std_vec_a[i] * std_vec_b[i]);
        }
        do_not_optimize_complex(std_vec_out[(idx + 11) % length]);
    });
    std_times.reset_ms = measure(iterations, [&](size_t) {
        const auto zero = apply_stl_complex_quantization(Complex{0.0, 0.0});
        std::fill(std_vec_a.begin(), std_vec_a.end(), zero);
        do_not_optimize_complex(std_vec_a[0]);
    });

    return {sig_times, std_times, "vector length 1024, 2000 iterations"};
}

ComparisonResult benchmark_matrix() {
    using Complex = std::complex<double>;
    constexpr int rows = 64;
    constexpr int cols = 64;
    const size_t iterations = 300;

    SIG::sb_c mat_a;
    mat_a.set(make_matrix_par("sb_a", rows, cols));
    SIG::sb_c mat_b;
    mat_b.set(make_matrix_par("sb_b", rows, cols));
    SIG::sb_c mat_tmp;
    mat_tmp.set(make_matrix_par("sb_tmp", rows, cols));

    OperationTimings sig_times;
    sig_times.assign_ms = measure(iterations, [&](size_t iter) {
        double base = static_cast<double>(iter % 256);
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                mat_a.v(r, c) = Complex{base + r * cols + c, base - r + c};
            }
        }
        do_not_optimize_complex(mat_a.v(iter % rows, iter % cols).v);
    });
    sig_times.add_ms = measure(iterations, [&](size_t iter) {
        int r = static_cast<int>(iter % rows);
        int c = static_cast<int>(iter % cols);
        mat_a.v(r, c) = Complex{static_cast<double>(iter + r + c), static_cast<double>(iter - r)};
        mat_b.v(r, c) = Complex{static_cast<double>(iter - r - c), static_cast<double>(iter + c)};
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < cols; ++col) {
                mat_tmp.v(row, col) = mat_a.v(row, col) + mat_b.v(row, col);
            }
        }
        do_not_optimize_complex(mat_tmp.v(r, c).v);
    });
    sig_times.sub_ms = measure(iterations, [&](size_t iter) {
        int r = static_cast<int>(iter % rows);
        int c = static_cast<int>(iter % cols);
        mat_a.v(r, c) = Complex{static_cast<double>(iter + r), static_cast<double>(r - c)};
        mat_b.v(r, c) = Complex{static_cast<double>(iter - c), static_cast<double>(c - r)};
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < cols; ++col) {
                mat_tmp.v(row, col) = mat_a.v(row, col) - mat_b.v(row, col);
            }
        }
        do_not_optimize_complex(mat_tmp.v(r, c).v);
    });
    sig_times.mul_ms = measure(iterations, [&](size_t iter) {
        int r = static_cast<int>(iter % rows);
        int c = static_cast<int>(iter % cols);
        mat_a.v(r, c) = Complex{static_cast<double>(iter + r), static_cast<double>(iter * 0.5 + c)};
        mat_b.v(r, c) = Complex{static_cast<double>(c + 1), static_cast<double>(iter)};
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < cols; ++col) {
                mat_tmp.v(row, col) = mat_a.v(row, col) * mat_b.v(row, col);
            }
        }
        do_not_optimize_complex(mat_tmp.v(r, c).v);
    });
    sig_times.reset_ms = measure(iterations, [&](size_t) {
        mat_a.reset();
        do_not_optimize_complex(mat_a.v(0, 0).v);
    });

    std::vector<Complex> std_mat_a(rows * cols, Complex{0.0, 0.0});
    std::vector<Complex> std_mat_b(rows * cols, Complex{0.0, 0.0});
    std::vector<Complex> std_mat_out(rows * cols, Complex{0.0, 0.0});

    auto index = [&](int r, int c) { return r * cols + c; };

    OperationTimings std_times;
    std_times.assign_ms = measure(iterations, [&](size_t iter) {
        double base = static_cast<double>(iter % 256);
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                Complex val{base + r * cols + c, base - r + c};
                std_mat_a[index(r, c)] = apply_stl_complex_quantization(val);
            }
        }
        do_not_optimize_complex(std_mat_a[index(iter % rows, iter % cols)]);
    });
    std_times.add_ms = measure(iterations, [&](size_t iter) {
        int r = static_cast<int>(iter % rows);
        int c = static_cast<int>(iter % cols);
        std_mat_a[index(r, c)] = apply_stl_complex_quantization(
            Complex{static_cast<double>(iter + r + c), static_cast<double>(iter - r)});
        std_mat_b[index(r, c)] = apply_stl_complex_quantization(
            Complex{static_cast<double>(iter - r - c), static_cast<double>(iter + c)});
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < cols; ++col) {
                std_mat_out[index(row, col)] = apply_stl_complex_quantization(
                    std_mat_a[index(row, col)] + std_mat_b[index(row, col)]);
            }
        }
        do_not_optimize_complex(std_mat_out[index(r, c)]);
    });
    std_times.sub_ms = measure(iterations, [&](size_t iter) {
        int r = static_cast<int>(iter % rows);
        int c = static_cast<int>(iter % cols);
        std_mat_a[index(r, c)] = apply_stl_complex_quantization(
            Complex{static_cast<double>(iter + r), static_cast<double>(r - c)});
        std_mat_b[index(r, c)] = apply_stl_complex_quantization(
            Complex{static_cast<double>(iter - c), static_cast<double>(c - r)});
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < cols; ++col) {
                std_mat_out[index(row, col)] = apply_stl_complex_quantization(
                    std_mat_a[index(row, col)] - std_mat_b[index(row, col)]);
            }
        }
        do_not_optimize_complex(std_mat_out[index(r, c)]);
    });
    std_times.mul_ms = measure(iterations, [&](size_t iter) {
        int r = static_cast<int>(iter % rows);
        int c = static_cast<int>(iter % cols);
        std_mat_a[index(r, c)] = apply_stl_complex_quantization(
            Complex{static_cast<double>(iter + r), static_cast<double>(iter * 0.5 + c)});
        std_mat_b[index(r, c)] = apply_stl_complex_quantization(
            Complex{static_cast<double>(c + 1), static_cast<double>(iter)});
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < cols; ++col) {
                std_mat_out[index(row, col)] = apply_stl_complex_quantization(
                    std_mat_a[index(row, col)] * std_mat_b[index(row, col)]);
            }
        }
        do_not_optimize_complex(std_mat_out[index(r, c)]);
    });
    std_times.reset_ms = measure(iterations, [&](size_t) {
        const auto zero = apply_stl_complex_quantization(Complex{0.0, 0.0});
        std::fill(std_mat_a.begin(), std_mat_a.end(), zero);
        do_not_optimize_complex(std_mat_a[0]);
    });

    return {sig_times, std_times, "matrix 64x64, 300 iterations"};
}

void print_section(const std::string& title, const ComparisonResult& result) {
    std::cout << "\n== " << title << " (" << result.details << ") ==\n";
    std::cout << std::setw(12) << "Operation" << std::setw(14) << "SIG (ms)"
              << std::setw(14) << "STL (ms)" << std::setw(14) << "SIG/STL" << '\n';
    std::cout << std::fixed << std::setprecision(3);
    auto row = [&](const std::string& op, double sig_ms, double stl_ms) {
        double ratio = stl_ms > 0.0 ? sig_ms / stl_ms : 0.0;
        std::cout << std::setw(12) << op << std::setw(14) << sig_ms << std::setw(14)
                  << stl_ms << std::setw(14) << ratio << '\n';
    };
    row("assign", result.sig.assign_ms, result.stl.assign_ms);
    row("add", result.sig.add_ms, result.stl.add_ms);
    row("sub", result.sig.sub_ms, result.stl.sub_ms);
    row("mul", result.sig.mul_ms, result.stl.mul_ms);
    row("reset", result.sig.reset_ms, result.stl.reset_ms);
}

struct CordicSpeedResult {
    double sig_vector_ms{};
    double stl_vector_ms{};
    double sig_trig_ms{};
    double stl_trig_ms{};
    size_t iterations{};
};

struct QRSpeedResult {
    double sig_ms{};
    double stl_ms{};
    size_t iterations{};
};

struct QR4SpeedResult {
    double sig_ms{};
    double stl_ms{};
    size_t matrices{};
};

struct ComplexMulBenchResult {
    double sig_ms{};
    double stl_ms{};
    size_t operations{};
};

struct ComplexFIRBenchResult {
    double sig_ms{};
    double stl_ms{};
    size_t sequences{};
    size_t length{};
    size_t taps{};
};

Matrix2x2 make_identity_matrix() {
    return {1.0, 0.0, 0.0, 1.0};
}

QR2x2Result qr_decompose_2x2_stl(const Matrix2x2& A) {
    Matrix2x2 Q = make_identity_matrix();
    Matrix2x2 R = A;

    double x = apply_stl_quantization(A.a00);
    double y = apply_stl_quantization(A.a10);
    double r = std::hypot(x, y);
    if (std::abs(r) < 1e-12) {
        return {Q, R};
    }

    double c = apply_stl_quantization(x / r);
    double s = apply_stl_quantization(y / r);
    Q = {c, -s, s, c};

    R.a00 = apply_stl_quantization(r);
    R.a01 = apply_stl_quantization(c * A.a01 - s * A.a11);
    R.a10 = 0.0;
    R.a11 = apply_stl_quantization(s * A.a01 + c * A.a11);
    return {Q, R};
}

CordicSpeedResult benchmark_cordic_speed(size_t iterations) {
    std::mt19937 rng(2025);
    std::uniform_real_distribution<double> value_dist(-4.0, 4.0);
    std::uniform_real_distribution<double> angle_dist(-kPiApprox, kPiApprox);

    std::vector<double> xs(iterations);
    std::vector<double> ys(iterations);
    std::vector<double> angles(iterations);
    for (size_t i = 0; i < iterations; ++i) {
        xs[i] = value_dist(rng);
        ys[i] = value_dist(rng);
        angles[i] = angle_dist(rng);
    }

    SigCordicEngine sig_engine(kSigCordicIterations);

    CordicSpeedResult result;
    result.iterations = iterations;
    result.sig_vector_ms = measure(iterations, [&](size_t idx) {
        auto vec_res = sig_engine.vectoring(xs[idx], ys[idx]);
        do_not_optimize(vec_res.magnitude + vec_res.angle);
    });
    result.stl_vector_ms = measure(iterations, [&](size_t idx) {
        double x = apply_stl_quantization(xs[idx]);
        double y = apply_stl_quantization(ys[idx]);
        double mag = apply_stl_quantization(std::hypot(x, y));
        double angle = apply_stl_quantization(std::atan2(y, x));
        do_not_optimize(mag + angle);
    });

    result.sig_trig_ms = measure(iterations, [&](size_t idx) {
        auto trig_res = sig_engine.trig(angles[idx]);
        do_not_optimize(trig_res.cosine + trig_res.sine);
    });
    result.stl_trig_ms = measure(iterations, [&](size_t idx) {
        double angle = apply_stl_quantization(angles[idx]);
        double c = apply_stl_quantization(std::cos(angle));
        double s = apply_stl_quantization(std::sin(angle));
        do_not_optimize(c + s);
    });

    return result;
}

QRSpeedResult benchmark_qr_speed(size_t iterations) {
    std::mt19937 rng(4096);
    std::uniform_real_distribution<double> value_dist(-6.0, 6.0);

    std::vector<Matrix2x2> matrices(iterations);
    for (size_t i = 0; i < iterations; ++i) {
        matrices[i] = {
            value_dist(rng), value_dist(rng),
            value_dist(rng), value_dist(rng)
        };
    }

    SigQRProcessor sig_qr(kSigCordicIterations);

    QRSpeedResult result;
    result.iterations = iterations;
    result.sig_ms = measure(iterations, [&](size_t idx) {
        auto qr = sig_qr.decompose(matrices[idx]);
        do_not_optimize(qr.R.a11 + qr.Q.a01);
    });
    result.stl_ms = measure(iterations, [&](size_t idx) {
        auto qr = qr_decompose_2x2_stl(matrices[idx]);
        do_not_optimize(qr.R.a11 + qr.Q.a01);
    });

    return result;
}

QR4SpeedResult benchmark_qr4_speed(size_t matrices) {
    std::mt19937 rng(8192);
    std::uniform_real_distribution<double> value_dist(-5.0, 5.0);

    std::vector<Matrix4x4> inputs(matrices);
    for (size_t idx = 0; idx < matrices; ++idx) {
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                inputs[idx](r, c) = value_dist(rng);
            }
        }
    }

    SigQRProcessor sig_qr(kSigCordicIterations);

    QR4SpeedResult result;
    result.matrices = matrices;
    result.sig_ms = measure(matrices, [&](size_t idx) {
        auto qr = sig_qr.decompose4(inputs[idx]);
        do_not_optimize(qr.R(3, 3) + qr.Q(0, 0));
    });
    result.stl_ms = measure(matrices, [&](size_t idx) {
        auto qr = qr_decompose_4x4_stl(inputs[idx]);
        do_not_optimize(qr.R(3, 3) + qr.Q(0, 0));
    });

    return result;
}

void print_cordic_qr_benchmarks(const CordicSpeedResult& cordic_speed,
                                const QRSpeedResult& qr_speed,
                                const QR4SpeedResult& qr4_speed) {
    auto row = [](const std::string& label, double sig_ms, double stl_ms) {
        double ratio = stl_ms > 0.0 ? sig_ms / stl_ms : 0.0;
        std::cout << std::setw(12) << label
                  << std::setw(14) << sig_ms
                  << std::setw(14) << stl_ms
                  << std::setw(14) << ratio << '\n';
    };

    std::cout << "\n== Cordic Benchmarks (" << cordic_speed.iterations << " iterations) ==\n";
    std::cout << std::setw(12) << "Operation" << std::setw(14) << "SIG (ms)"
              << std::setw(14) << "STL (ms)" << std::setw(14) << "SIG/STL" << '\n';
    std::cout << std::fixed << std::setprecision(3);
    row("vectoring", cordic_speed.sig_vector_ms, cordic_speed.stl_vector_ms);
    row("trig", cordic_speed.sig_trig_ms, cordic_speed.stl_trig_ms);

    std::cout << "\n== QR 2x2 Benchmarks (" << qr_speed.iterations << " matrices) ==\n";
    std::cout << std::setw(12) << "Operation" << std::setw(14) << "SIG (ms)"
              << std::setw(14) << "STL (ms)" << std::setw(14) << "SIG/STL" << '\n';
    row("qr_decomp", qr_speed.sig_ms, qr_speed.stl_ms);

    std::cout << "\n== QR 4x4 Benchmarks (" << qr4_speed.matrices << " matrices) ==\n";
    std::cout << std::setw(12) << "Operation" << std::setw(14) << "SIG (ms)"
              << std::setw(14) << "STL (ms)" << std::setw(14) << "SIG/STL" << '\n';
    row("qr4_decomp", qr4_speed.sig_ms, qr4_speed.stl_ms);
}

void run_cordic_qr_benchmarks() {
    const size_t cordic_iters = 200'000;
    const size_t qr_iters = 100'000;
    const size_t qr4_iters = 50'000;
    auto cordic_speed = benchmark_cordic_speed(cordic_iters);
    auto qr_speed = benchmark_qr_speed(qr_iters);
    auto qr4_speed = benchmark_qr4_speed(qr4_iters);
    print_cordic_qr_benchmarks(cordic_speed, qr_speed, qr4_speed);
}

void run_complex_mul_tests(bool verbose) {
    struct Case {
        std::complex<double> a;
        std::complex<double> b;
    };
    const std::vector<Case> tests = {
        {{1.25, -0.75}, {0.5, 0.25}},
        {{-2.5, 1.0}, {1.1, -3.3}},
        {{0.0, 0.0}, {4.0, -2.0}},
        {{3.0, 2.0}, {-1.0, 0.5}},
        {{-0.125, 0.875}, {-0.875, -0.125}},
    };

    SIG::sig_c sig_a;
    sig_a.set(make_scalar_par("complex_mul_a"));
    SIG::sig_c sig_b;
    sig_b.set(make_scalar_par("complex_mul_b"));
    SIG::sig_c sig_out;
    sig_out.set(make_scalar_par("complex_mul_out"));

    const double tol = 2e-1;
    for (const auto& tc : tests) {
        sig_a.v = tc.a;
        sig_b.v = tc.b;
        sig_out.v = sig_a.v * sig_b.v;
        auto sig_res = sig_out.v.v;

        auto stl_a = apply_stl_complex_quantization(tc.a);
        auto stl_b = apply_stl_complex_quantization(tc.b);
        auto stl_res = apply_stl_complex_quantization(stl_a * stl_b);

        double diff = std::abs(sig_res - stl_res);
        if (diff > tol) {
            std::ostringstream oss;
            oss << "Complex multiply mismatch for (" << tc.a << ") * (" << tc.b << ") diff " << diff;
            throw std::runtime_error(oss.str());
        }

        if (verbose) {
            std::cout << "[Complex mul] (" << tc.a << ") * (" << tc.b << ") -> "
                      << sig_res << " (ref " << stl_res << ", diff " << diff << ")\n";
        }
    }

    std::cout << "Complex multiply tests passed\n";
}

void run_complex_fir_tests(bool verbose) {
    const std::vector<std::complex<double>> taps = {
        {0.5, -0.1}, {-0.25, 0.3}, {0.125, 0.05}, {-0.05, -0.2}
    };
    const std::vector<std::complex<double>> input = {
        {1.0, 0.0}, {0.5, -0.5}, {-0.25, 0.75}, {0.3, -0.1},
        {0.0, 1.0}, {-0.5, -0.5}, {0.8, 0.2}, {-0.2, 0.4}
    };
    const int length = static_cast<int>(input.size());
    const int tap_len = static_cast<int>(taps.size());

    SIG::sa_c sig_input;
    sig_input.set(make_vector_par("complex_fir_in", length));
    SIG::sa_c sig_taps;
    sig_taps.set(make_vector_par("complex_fir_taps", tap_len));
    SIG::sa_c sig_output;
    sig_output.set(make_vector_par("complex_fir_out", length));

    for (int i = 0; i < length; ++i) {
        sig_input.v[i] = input[i];
    }
    for (int k = 0; k < tap_len; ++k) {
        sig_taps.v[k] = taps[k];
    }

    complex_fir_sig(sig_output, sig_input, sig_taps);

    std::vector<std::complex<double>> stl_input(length);
    std::vector<std::complex<double>> stl_taps(tap_len);
    std::vector<std::complex<double>> stl_output(length, {0.0, 0.0});
    for (int i = 0; i < length; ++i) {
        stl_input[i] = apply_stl_complex_quantization(input[i]);
    }
    for (int k = 0; k < tap_len; ++k) {
        stl_taps[k] = apply_stl_complex_quantization(taps[k]);
    }
    complex_fir_stl(stl_output, stl_input, stl_taps);

    const double tol = 5e-2;
    for (int n = 0; n < length; ++n) {
        std::complex<double> sig_val = sig_output.v[n].v;
        double diff = std::abs(sig_val - stl_output[n]);
        if (diff > tol) {
            std::ostringstream oss;
            oss << "Complex FIR mismatch at sample " << n << " diff " << diff;
            throw std::runtime_error(oss.str());
        }
        if (verbose) {
            std::cout << "[Complex FIR] y[" << n << "] = " << sig_val
                      << " (ref " << stl_output[n] << ", diff " << diff << ")\n";
        }
    }

    std::cout << "Complex FIR tests passed\n";
}

ComplexMulBenchResult benchmark_complex_mul(size_t iterations) {
    std::mt19937 rng(4242);
    std::uniform_real_distribution<double> dist(-1.0, 1.0);

    std::vector<std::complex<double>> lhs(iterations);
    std::vector<std::complex<double>> rhs(iterations);
    for (size_t i = 0; i < iterations; ++i) {
        lhs[i] = {dist(rng), dist(rng)};
        rhs[i] = {dist(rng), dist(rng)};
    }

    SIG::sig_c sig_a;
    sig_a.set(make_scalar_par("bench_cmul_a"));
    SIG::sig_c sig_b;
    sig_b.set(make_scalar_par("bench_cmul_b"));
    SIG::sig_c sig_out;
    sig_out.set(make_scalar_par("bench_cmul_out"));

    ComplexMulBenchResult result;
    result.operations = iterations;
    result.sig_ms = measure(iterations, [&](size_t idx) {
        sig_a.v = lhs[idx];
        sig_b.v = rhs[idx];
        sig_out.v = sig_a.v * sig_b.v;
        do_not_optimize(sig_out.v.v.real() + sig_out.v.v.imag());
    });

    result.stl_ms = measure(iterations, [&](size_t idx) {
        auto a = apply_stl_complex_quantization(lhs[idx]);
        auto b = apply_stl_complex_quantization(rhs[idx]);
        auto prod = apply_stl_complex_quantization(a * b);
        do_not_optimize(prod.real() + prod.imag());
    });

    return result;
}

ComplexFIRBenchResult benchmark_complex_fir(size_t sequences, size_t length, size_t taps) {
    std::mt19937 rng(7777);
    std::uniform_real_distribution<double> dist(-0.75, 0.75);

    std::vector<std::vector<std::complex<double>>> frames(
        sequences, std::vector<std::complex<double>>(length));
    for (auto& frame : frames) {
        for (auto& sample : frame) {
            sample = {dist(rng), dist(rng)};
        }
    }

    std::vector<std::complex<double>> coeffs(taps);
    for (auto& c : coeffs) {
        c = {dist(rng), dist(rng)};
    }

    SIG::sa_c sig_input;
    sig_input.set(make_vector_par("bench_cfir_in", static_cast<int>(length)));
    SIG::sa_c sig_coeffs;
    sig_coeffs.set(make_vector_par("bench_cfir_coef", static_cast<int>(taps)));
    SIG::sa_c sig_output;
    sig_output.set(make_vector_par("bench_cfir_out", static_cast<int>(length)));

    for (size_t k = 0; k < taps; ++k) {
        sig_coeffs.v[k] = coeffs[k];
    }

    std::vector<std::complex<double>> stl_coeffs(taps);
    for (size_t k = 0; k < taps; ++k) {
        stl_coeffs[k] = apply_stl_complex_quantization(coeffs[k]);
    }

    std::vector<std::complex<double>> stl_input(length);
    std::vector<std::complex<double>> stl_output(length);

    ComplexFIRBenchResult result;
    result.sequences = sequences;
    result.length = length;
    result.taps = taps;

    result.sig_ms = measure(sequences, [&](size_t idx) {
        const auto& frame = frames[idx];
        for (size_t n = 0; n < length; ++n) {
            sig_input.v[n] = frame[n];
        }
        complex_fir_sig(sig_output, sig_input, sig_coeffs);
        do_not_optimize(sig_output.v[length - 1].v.real());
    });

    result.stl_ms = measure(sequences, [&](size_t idx) {
        const auto& frame = frames[idx];
        for (size_t n = 0; n < length; ++n) {
            stl_input[n] = apply_stl_complex_quantization(frame[n]);
        }
        complex_fir_stl(stl_output, stl_input, stl_coeffs);
        do_not_optimize(stl_output.back().real());
    });

    return result;
}

void print_complex_benchmarks(const ComplexMulBenchResult& mul,
                              const ComplexFIRBenchResult& fir) {
    auto row = [](const std::string& label, double sig_ms, double stl_ms) {
        double ratio = stl_ms > 0.0 ? sig_ms / stl_ms : 0.0;
        std::cout << std::setw(12) << label
                  << std::setw(14) << sig_ms
                  << std::setw(14) << stl_ms
                  << std::setw(14) << ratio << '\n';
    };

    std::cout << "\n== Complex Multiply Benchmarks (" << mul.operations << " operations) ==\n";
    std::cout << std::setw(12) << "Operation" << std::setw(14) << "SIG (ms)"
              << std::setw(14) << "STL (ms)" << std::setw(14) << "SIG/STL" << '\n';
    std::cout << std::fixed << std::setprecision(3);
    row("cmul", mul.sig_ms, mul.stl_ms);

    std::cout << "\n== Complex FIR Benchmarks (" << fir.sequences
              << " sequences, len " << fir.length << ", taps " << fir.taps << ") ==\n";
    std::cout << std::setw(12) << "Operation" << std::setw(14) << "SIG (ms)"
              << std::setw(14) << "STL (ms)" << std::setw(14) << "SIG/STL" << '\n';
    row("cfir", fir.sig_ms, fir.stl_ms);
}

void run_complex_benchmarks() {
    const size_t mul_iters = 500'000;
    const size_t fir_sequences = 200;
    const size_t fir_length = 256;
    const size_t fir_taps = 16;
    auto mul = benchmark_complex_mul(mul_iters);
    auto fir = benchmark_complex_fir(fir_sequences, fir_length, fir_taps);
    print_complex_benchmarks(mul, fir);
}

void run_benchmarks() {
    auto scalar = benchmark_scalar();
    auto vec = benchmark_vector();
    auto mat = benchmark_matrix();

    print_section("Scalar (sig)", scalar);
    print_section("Vector (sa)", vec);
    print_section("Matrix (sb)", mat);
}

void test_sc_to_sc_cov(bool verbose) {
    SIG::sc_c a;
    SIG::sc_c b;

    SIG::par_t par_a = SIG::par_();
    par_a.name = SIG::name_("cov", "a");
    par_a.dim = SIG::dim_(4, 4, 4096); // r=2, c=3, l=4
    par_a.fx = SIG::fx_(true, SIG::Signed, 17, 13, SIG::Sat, SIG::Rnd); // disable fx for exact equality checks
    par_a.file = SIG::fi_(SIG::ff_off);
    a.set(par_a);

    SIG::par_t par_b = par_a;
    par_b.name = SIG::name_("cov", "b");
    b.set(par_b);

    for (int l = 0; l < a.size(); ++l) {
        for (int r = 0; r < a.row(); ++r) {
            for (int c = 0; c < a.col(); ++c) {
                // Circular-symmetric complex Gaussian: Re/Im ~ N(0, 1/2)
                static thread_local std::mt19937_64 rng(0xC0FFEEULL);
                static thread_local std::normal_distribution<double> nd(0.0, 1.0 / std::sqrt(2.0));

                const int tb = par_a.fx.tb;
                const int fb = par_a.fx.fb;
                const bool is_signed = (par_a.fx.s != SIG::Unsigned);
                const double scale = std::ldexp(1.0, fb);
                const double inv_scale = std::ldexp(1.0, -fb);

                auto quantize_fx = [&](double x) -> double {
                    // round-to-nearest, symmetric saturation
                    long long q = static_cast<long long>(std::llround(x * scale));
                    if (is_signed) {
                        const long long max_q = (1LL << (tb - 1)) - 1;
                        const long long min_q = -max_q;
                        if (q > max_q) q = max_q;
                        if (q < min_q) q = min_q;
                    } else {
                        const long long max_q = (tb >= 63) ? (std::numeric_limits<long long>::max)() : ((1LL << tb) - 1);
                        if (q < 0) q = 0;
                        if (q > max_q) q = max_q;
                    }
                    return static_cast<double>(q) * inv_scale;
                };

                const double re = quantize_fx(nd(rng));
                const double im = quantize_fx(nd(rng));

                // Write directly to .v so we control quantization explicitly (works with dump=false paths).
                a.v(l)(r, c).v = std::complex<double>(re, im);
            }
        }
    }

    constexpr int kRepeats = 100;
    const long long elems = 1LL * a.size() * a.row() * a.col();

    // ---- SIG _to_sc benchmark ----
    const auto t0 = std::chrono::steady_clock::now();
    for (int rep = 0; rep < kRepeats; ++rep) {
        _to_sc(a, b, /*dump=*/false);
        // Make the copy observable so the optimizer can't "prove" it's unused.
        // (Index changes with rep to prevent hoisting.)
        const int l = rep % a.size();
        const int r = (rep / a.size()) % a.row();
        const int c = (rep / (a.size() * a.row())) % a.col();
        do_not_optimize_complex(b.v(l)(r, c).v);
    }
    const auto t1 = std::chrono::steady_clock::now();
    const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    const double ns_per_elem = elems > 0 ? (ms * 1e6) / (static_cast<double>(elems) * kRepeats) : 0.0;

    // ---- STL baseline #1 (flat contiguous copy) ----
    std::vector<std::complex<double>> stl_a(static_cast<size_t>(elems));
    std::vector<std::complex<double>> stl_b(static_cast<size_t>(elems));
    for (int l = 0; l < a.size(); ++l) {
        for (int r = 0; r < a.row(); ++r) {
            for (int c = 0; c < a.col(); ++c) {
                const long long idx = (static_cast<long long>(l) * a.row() + r) * a.col() + c;
                stl_a[static_cast<size_t>(idx)] = a.v(l)(r, c).v;
            }
        }
    }

    const auto t2 = std::chrono::steady_clock::now();
    for (int rep = 0; rep < kRepeats; ++rep) {
        std::copy(stl_a.begin(), stl_a.end(), stl_b.begin());
        do_not_optimize_complex(stl_b[static_cast<size_t>(rep) % stl_b.size()]);
    }
    const auto t3 = std::chrono::steady_clock::now();
    const double stl_ms = std::chrono::duration<double, std::milli>(t3 - t2).count();
    const double stl_ns_per_elem =
        elems > 0 ? (stl_ms * 1e6) / (static_cast<double>(elems) * kRepeats) : 0.0;

    // ---- STL baseline #2 (3D-ish: vector of slices, each slice is contiguous r*c) ----
    const int L = a.size();
    const int R = a.row();
    const int C = a.col();
    const int slice_elems = R * C;
    std::vector<std::vector<std::complex<double>>> stl3_a(L);
    std::vector<std::vector<std::complex<double>>> stl3_b(L);
    for (int l = 0; l < L; ++l) {
        stl3_a[l].resize(slice_elems);
        stl3_b[l].resize(slice_elems);
        for (int r = 0; r < R; ++r) {
            for (int c = 0; c < C; ++c) {
                stl3_a[l][r * C + c] = a.v(l)(r, c).v;
            }
        }
    }

    const auto t4 = std::chrono::steady_clock::now();
    for (int rep = 0; rep < kRepeats; ++rep) {
        for (int l = 0; l < L; ++l) {
            std::copy(stl3_a[l].begin(), stl3_a[l].end(), stl3_b[l].begin());
        }
        do_not_optimize_complex(stl3_b[rep % L][rep % slice_elems]);
    }
    const auto t5 = std::chrono::steady_clock::now();
    const double stl3_ms = std::chrono::duration<double, std::milli>(t5 - t4).count();
    const double stl3_ns_per_elem =
        elems > 0 ? (stl3_ms * 1e6) / (static_cast<double>(elems) * kRepeats) : 0.0;

    // Quick sanity checks
    assert(b.v(0)(0, 0).v == a.v(0)(0, 0).v);
    assert(b.v(3)(1, 2).v == a.v(3)(1, 2).v);

    std::cout << "\n== sc_to_sc Benchmarks (" << kRepeats << " repeats, "
              << a.size() << "x" << a.row() << "x" << a.col() << ") ==\n";
    std::cout << std::setw(12) << "Operation"
              << std::setw(14) << "SIG (ms)"
              << std::setw(14) << "STL (ms)"
              << std::setw(14) << "SIG/STL" << '\n';

    const double ratio_flat = (stl_ms > 0.0) ? (ms / stl_ms) : 0.0;
    std::cout << std::setw(12) << "to_sc(flat)"
              << std::setw(14) << std::fixed << std::setprecision(3) << ms
              << std::setw(14) << std::fixed << std::setprecision(3) << stl_ms
              << std::setw(14) << std::fixed << std::setprecision(3) << ratio_flat
              << '\n';

    const double ratio_slice = (stl3_ms > 0.0) ? (ms / stl3_ms) : 0.0;
    std::cout << std::setw(12) << "to_sc(slice)"
              << std::setw(14) << std::fixed << std::setprecision(3) << ms
              << std::setw(14) << std::fixed << std::setprecision(3) << stl3_ms
              << std::setw(14) << std::fixed << std::setprecision(3) << ratio_slice
              << '\n';

    if (verbose) {
        std::cout << "sample b(0,0,0)=" << b.v(0)(0, 0).v
                  << " b(3,1,2)=" << b.v(3)(1, 2).v << '\n';
        std::cout << "ns/elem: sig=" << ns_per_elem
                  << " stl_flat=" << stl_ns_per_elem
                  << " stl_slice=" << stl3_ns_per_elem << '\n';
    }
}

} // namespace

int main()
{
    std::cout << "Running SIG tests" << std::endl;

    const bool verbose_cordic = env_flag_enabled("SIG_VERBOSE_CORDIC");
    const bool verbose_qr = env_flag_enabled("SIG_VERBOSE_QR");
    const bool verbose_complex = env_flag_enabled("SIG_VERBOSE_COMPLEX");
    const bool enable_sc_to_sc_test = env_flag_enabled("SIG_TEST_SC_TO_SC");
    const bool verbose_sc_to_sc = env_flag_enabled("SIG_VERBOSE_SC_TO_SC");
    const bool enable_new_bench = env_flag_enabled("SIG_ENABLE_CORDIC_QR_BENCH", true);
    const bool enable_complex_bench = env_flag_enabled("SIG_ENABLE_COMPLEX_BENCH", true);

    run_cordic_tests(verbose_cordic);
    run_qr2x2_tests(verbose_qr);
    run_qr4x4_tests(verbose_qr);
    run_cqr2x2_tests(verbose_qr);  // Complex QR 2x2 tests
    run_cqr4x4_tests(verbose_qr);  // Complex QR 4x4 tests
    run_complex_mul_tests(verbose_complex);
    run_complex_fir_tests(verbose_complex);
    if (enable_sc_to_sc_test) {
        test_sc_to_sc_cov(verbose_sc_to_sc);
    }
    if (enable_complex_bench) {
        run_complex_benchmarks();
    }
    if (enable_new_bench) {
        run_cordic_qr_benchmarks();
    }

    //sig_test_size();
    //sig_test_op();
    //sig_test_list();
    //sig_test_json();
    //sig_file_test();
    //sig_test_hd();

    // 1. 準備變數
    SIG::sa_f vec_in;
    SIG::sa_f vec_out;
    
    // 2. 設定規格 (模擬硬體行為)
    // 輸入: 10 bit, 4 bit 小數
    vec_in.set(SIG::par_t{SIG::name_("mod", "in"), SIG::dim_(5), SIG::fx_(true, SIG::Signed, 10, 4), SIG::fi_(SIG::ff_off)});
    // 輸出: 8 bit, 0 bit 小數 (整數), 飽和模式
    vec_out.set(SIG::par_t{SIG::name_("mod", "out"), SIG::dim_(5), SIG::fx_(true, SIG::Signed, 8, 0, SIG::Sat), SIG::fi_(SIG::ff_off)});

    // 3. 操作
    for(int i=0; i<5; i++) {
        vec_in.v[i] = i * 1.521; // 1.5 = 1.100 (binary) -> 剛好
    }
    std::cout << "Input 1st: " << vec_in << std::endl;
    
    // 4. 運算與截斷
    // 1.5 * 100 = 150。
    // vec_out 是 8-bit signed (-128 ~ 127)。
    // 因為設為 Sat (飽和)，150 會被切成 127。

     vec_out.v = vec_in.v * 100.0; // 原始寫法，繞過了定點模擬

    // 修改寫法：強制逐元素賦值並觸發定點模擬
    //auto temp_res = vec_in * 100.0;
    //for(int i=0; i<vec_out.size(); i++) {
    //    double temp = vec_in.v[i].v*100;
    //    vec_out.v[i] = temp; // 強制轉型為 double 賦值，觸發 se<T>::operator=(A)
    //}
    
    std::cout << "Input: " << vec_in << std::endl;
    std::cout << "Output: " << vec_out << std::endl; // 應該會看到一堆 12
    sig_perf();
    run_benchmarks();
    std::cout << "Completed SIG tests" << std::endl;
    return 0;
}
