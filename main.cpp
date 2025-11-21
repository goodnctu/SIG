#include "sig_vec.h"
#include "quan_fxp/header/quan_fxp.h"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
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

volatile double g_sink = 0.0;

inline void do_not_optimize(double value) {
    g_sink += value;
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
    const size_t iterations = 5'000'000;
    std::vector<double> values_a(iterations);
    std::vector<double> values_b(iterations);
    for (size_t i = 0; i < iterations; ++i) {
        values_a[i] = static_cast<double>((i % 1000) * 0.5);
        values_b[i] = static_cast<double>((i % 2000) * 0.25);
    }

    SIG::sig_f sig_scalar;
    sig_scalar.set(make_scalar_par("sig_scalar"));
    SIG::sig_f sig_a;
    sig_a.set(make_scalar_par("sig_a"));
    SIG::sig_f sig_b;
    sig_b.set(make_scalar_par("sig_b"));

    OperationTimings sig_times;
    sig_times.assign_ms = measure(iterations, [&](size_t idx) {
        sig_scalar.v = values_a[idx];
        do_not_optimize(sig_scalar.v.v);
    });
    sig_times.add_ms = measure(iterations, [&](size_t idx) {
        sig_a = values_a[idx];
        sig_b = values_b[idx];
        sig_scalar.v = sig_a.v + sig_b.v;
        do_not_optimize(static_cast<double>(sig_scalar.v.v));
    });
    sig_times.sub_ms = measure(iterations, [&](size_t idx) {
        sig_a = values_a[idx];
        sig_b = values_b[idx];
        sig_scalar.v = sig_a.v - sig_b.v;
        do_not_optimize(static_cast<double>(sig_scalar.v.v));
    });
    sig_times.mul_ms = measure(iterations, [&](size_t idx) {
        sig_a = values_a[idx];
        sig_b = values_b[idx];
        sig_scalar.v = sig_a.v * sig_b.v;
        do_not_optimize(static_cast<double>(sig_scalar.v.v));
    });
    sig_times.reset_ms = measure(iterations, [&](size_t) {
        sig_scalar.reset();
        do_not_optimize(static_cast<double>(sig_scalar.v.v));
    });

    double std_scalar = 0.0;
    double std_a = 0.0;
    double std_b = 0.0;
    OperationTimings std_times;
    std_times.assign_ms = measure(iterations, [&](size_t idx) {
        std_scalar = apply_stl_quantization(values_a[idx]);
        do_not_optimize(std_scalar);
    });
    std_times.add_ms = measure(iterations, [&](size_t idx) {
        std_a = apply_stl_quantization(values_a[idx]);
        std_b = apply_stl_quantization(values_b[idx]);
        double res = apply_stl_quantization(std_a + std_b);
        do_not_optimize(res);
    });
    std_times.sub_ms = measure(iterations, [&](size_t idx) {
        std_a = apply_stl_quantization(values_a[idx]);
        std_b = apply_stl_quantization(values_b[idx]);
        double res = apply_stl_quantization(std_a - std_b);
        do_not_optimize(res);
    });
    std_times.mul_ms = measure(iterations, [&](size_t idx) {
        std_a = apply_stl_quantization(values_a[idx]);
        std_b = apply_stl_quantization(values_b[idx]);
        double res = apply_stl_quantization(std_a * std_b);
        do_not_optimize(res);
    });
    std_times.reset_ms = measure(iterations, [&](size_t) {
        std_scalar = apply_stl_quantization(0.0);
        do_not_optimize(std_scalar);
    });

    return {sig_times, std_times, "5,000,000 iterations"};
}

ComparisonResult benchmark_vector() {
    constexpr int length = 1024;
    const size_t iterations = 2000;

    SIG::sa_f vec_a;
    vec_a.set(make_vector_par("sa_a", length));
    SIG::sa_f vec_b;
    vec_b.set(make_vector_par("sa_b", length));
    SIG::sa_f vec_tmp;
    vec_tmp.set(make_vector_par("sa_tmp", length));

    OperationTimings sig_times;
    sig_times.assign_ms = measure(iterations, [&](size_t iter) {
        double base = static_cast<double>(iter % 1000);
        for (int idx = 0; idx < length; ++idx) {
            vec_a.v[idx] = base + idx;
        }
        do_not_optimize(vec_a.v[(iter + 7) % length].v);
    });
    sig_times.add_ms = measure(iterations, [&](size_t iter) {
        int idx = static_cast<int>(iter % length);
        vec_a.v[idx] = static_cast<double>(idx + iter);
        vec_b.v[idx] = static_cast<double>(idx - iter);
        for (int i = 0; i < length; ++i) {
            vec_tmp.v[i] = vec_a.v[i] + vec_b.v[i];
        }
        do_not_optimize(vec_tmp.v[(idx + 3) % length].v);
    });
    sig_times.sub_ms = measure(iterations, [&](size_t iter) {
        int idx = static_cast<int>(iter % length);
        vec_a.v[idx] = static_cast<double>(idx + iter);
        vec_b.v[idx] = static_cast<double>(iter * 0.5);
        for (int i = 0; i < length; ++i) {
            vec_tmp.v[i] = vec_a.v[i] - vec_b.v[i];
        }
        do_not_optimize(vec_tmp.v[(idx + 5) % length].v);
    });
    sig_times.mul_ms = measure(iterations, [&](size_t iter) {
        int idx = static_cast<int>(iter % length);
        vec_a.v[idx] = static_cast<double>(idx + iter);
        vec_b.v[idx] = static_cast<double>(idx + 1);
        for (int i = 0; i < length; ++i) {
            vec_tmp.v[i] = vec_a.v[i] * vec_b.v[i];
        }
        do_not_optimize(vec_tmp.v[(idx + 11) % length].v);
    });
    sig_times.reset_ms = measure(iterations, [&](size_t) {
        vec_a.reset();
        do_not_optimize(vec_a.v[0].v);
    });

    std::vector<double> std_vec_a(length, 0.0);
    std::vector<double> std_vec_b(length, 0.0);
    std::vector<double> std_vec_out(length, 0.0);

    OperationTimings std_times;
    std_times.assign_ms = measure(iterations, [&](size_t iter) {
        double base = static_cast<double>(iter % 1000);
        for (int idx = 0; idx < length; ++idx) {
            std_vec_a[idx] = apply_stl_quantization(base + idx);
        }
        do_not_optimize(std_vec_a[(iter + 7) % length]);
    });
    std_times.add_ms = measure(iterations, [&](size_t iter) {
        int idx = static_cast<int>(iter % length);
        std_vec_a[idx] = apply_stl_quantization(static_cast<double>(idx + iter));
        std_vec_b[idx] = apply_stl_quantization(static_cast<double>(idx - iter));
        for (int i = 0; i < length; ++i) {
            std_vec_out[i] = apply_stl_quantization(std_vec_a[i] + std_vec_b[i]);
        }
        do_not_optimize(std_vec_out[(idx + 3) % length]);
    });
    std_times.sub_ms = measure(iterations, [&](size_t iter) {
        int idx = static_cast<int>(iter % length);
        std_vec_a[idx] = apply_stl_quantization(static_cast<double>(idx + iter));
        std_vec_b[idx] = apply_stl_quantization(static_cast<double>(iter * 0.5));
        for (int i = 0; i < length; ++i) {
            std_vec_out[i] = apply_stl_quantization(std_vec_a[i] - std_vec_b[i]);
        }
        do_not_optimize(std_vec_out[(idx + 5) % length]);
    });
    std_times.mul_ms = measure(iterations, [&](size_t iter) {
        int idx = static_cast<int>(iter % length);
        std_vec_a[idx] = apply_stl_quantization(static_cast<double>(idx + iter));
        std_vec_b[idx] = apply_stl_quantization(static_cast<double>(idx + 1));
        for (int i = 0; i < length; ++i) {
            std_vec_out[i] = apply_stl_quantization(std_vec_a[i] * std_vec_b[i]);
        }
        do_not_optimize(std_vec_out[(idx + 11) % length]);
    });
    std_times.reset_ms = measure(iterations, [&](size_t) {
        std::fill(std_vec_a.begin(), std_vec_a.end(), apply_stl_quantization(0.0));
        do_not_optimize(std_vec_a[0]);
    });

    return {sig_times, std_times, "vector length 1024, 2000 iterations"};
}

ComparisonResult benchmark_matrix() {
    constexpr int rows = 64;
    constexpr int cols = 64;
    const size_t iterations = 300;

    SIG::sb_f mat_a;
    mat_a.set(make_matrix_par("sb_a", rows, cols));
    SIG::sb_f mat_b;
    mat_b.set(make_matrix_par("sb_b", rows, cols));
    SIG::sb_f mat_tmp;
    mat_tmp.set(make_matrix_par("sb_tmp", rows, cols));

    OperationTimings sig_times;
    sig_times.assign_ms = measure(iterations, [&](size_t iter) {
        double base = static_cast<double>(iter % 256);
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                mat_a.v(r, c) = base + r * cols + c;
            }
        }
        do_not_optimize(mat_a.v(iter % rows, iter % cols).v);
    });
    sig_times.add_ms = measure(iterations, [&](size_t iter) {
        int r = static_cast<int>(iter % rows);
        int c = static_cast<int>(iter % cols);
        mat_a.v(r, c) = static_cast<double>(iter + r + c);
        mat_b.v(r, c) = static_cast<double>(iter - r - c);
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < cols; ++col) {
                mat_tmp.v(row, col) = mat_a.v(row, col) + mat_b.v(row, col);
            }
        }
        do_not_optimize(mat_tmp.v(r, c).v);
    });
    sig_times.sub_ms = measure(iterations, [&](size_t iter) {
        int r = static_cast<int>(iter % rows);
        int c = static_cast<int>(iter % cols);
        mat_a.v(r, c) = static_cast<double>(iter + r);
        mat_b.v(r, c) = static_cast<double>(iter - c);
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < cols; ++col) {
                mat_tmp.v(row, col) = mat_a.v(row, col) - mat_b.v(row, col);
            }
        }
        do_not_optimize(mat_tmp.v(r, c).v);
    });
    sig_times.mul_ms = measure(iterations, [&](size_t iter) {
        int r = static_cast<int>(iter % rows);
        int c = static_cast<int>(iter % cols);
        mat_a.v(r, c) = static_cast<double>(iter + r);
        mat_b.v(r, c) = static_cast<double>((c + 1));
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < cols; ++col) {
                mat_tmp.v(row, col) = mat_a.v(row, col) * mat_b.v(row, col);
            }
        }
        do_not_optimize(mat_tmp.v(r, c).v);
    });
    sig_times.reset_ms = measure(iterations, [&](size_t) {
        mat_a.reset();
        do_not_optimize(mat_a.v(0, 0).v);
    });

    std::vector<double> std_mat_a(rows * cols, 0.0);
    std::vector<double> std_mat_b(rows * cols, 0.0);
    std::vector<double> std_mat_out(rows * cols, 0.0);

    auto index = [&](int r, int c) { return r * cols + c; };

    OperationTimings std_times;
    std_times.assign_ms = measure(iterations, [&](size_t iter) {
        double base = static_cast<double>(iter % 256);
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                std_mat_a[index(r, c)] = apply_stl_quantization(base + r * cols + c);
            }
        }
        do_not_optimize(std_mat_a[index(iter % rows, iter % cols)]);
    });
    std_times.add_ms = measure(iterations, [&](size_t iter) {
        int r = static_cast<int>(iter % rows);
        int c = static_cast<int>(iter % cols);
        std_mat_a[index(r, c)] = apply_stl_quantization(static_cast<double>(iter + r + c));
        std_mat_b[index(r, c)] = apply_stl_quantization(static_cast<double>(iter - r - c));
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < cols; ++col) {
                std_mat_out[index(row, col)] = apply_stl_quantization(std_mat_a[index(row, col)] + std_mat_b[index(row, col)]);
            }
        }
        do_not_optimize(std_mat_out[index(r, c)]);
    });
    std_times.sub_ms = measure(iterations, [&](size_t iter) {
        int r = static_cast<int>(iter % rows);
        int c = static_cast<int>(iter % cols);
        std_mat_a[index(r, c)] = apply_stl_quantization(static_cast<double>(iter + r));
        std_mat_b[index(r, c)] = apply_stl_quantization(static_cast<double>(iter - c));
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < cols; ++col) {
                std_mat_out[index(row, col)] = apply_stl_quantization(std_mat_a[index(row, col)] - std_mat_b[index(row, col)]);
            }
        }
        do_not_optimize(std_mat_out[index(r, c)]);
    });
    std_times.mul_ms = measure(iterations, [&](size_t iter) {
        int r = static_cast<int>(iter % rows);
        int c = static_cast<int>(iter % cols);
        std_mat_a[index(r, c)] = apply_stl_quantization(static_cast<double>(iter + r));
        std_mat_b[index(r, c)] = apply_stl_quantization(static_cast<double>((c + 1)));
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < cols; ++col) {
                std_mat_out[index(row, col)] = apply_stl_quantization(std_mat_a[index(row, col)] * std_mat_b[index(row, col)]);
            }
        }
        do_not_optimize(std_mat_out[index(r, c)]);
    });
    std_times.reset_ms = measure(iterations, [&](size_t) {
        std::fill(std_mat_a.begin(), std_mat_a.end(), apply_stl_quantization(0.0));
        do_not_optimize(std_mat_a[0]);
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

void run_benchmarks() {
    auto scalar = benchmark_scalar();
    auto vec = benchmark_vector();
    auto mat = benchmark_matrix();

    print_section("Scalar (sig)", scalar);
    print_section("Vector (sa)", vec);
    print_section("Matrix (sb)", mat);
}

} // namespace

int main()
{
    std::cout << "Running SIG tests" << std::endl;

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
