#include "qr2x2.h"

#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kEps = 1e-12;
constexpr double kEps4 = 1e-10;

Matrix2x2 multiply(const Matrix2x2& A, const Matrix2x2& B);
Matrix2x2 transpose(const Matrix2x2& M);
Matrix2x2 identity_matrix();
void print_matrix(const Matrix2x2& M);
Matrix4x4 identity_matrix4();
Matrix4x4 transpose(const Matrix4x4& M);
Matrix4x4 multiply(const Matrix4x4& A, const Matrix4x4& B);
double max_abs_diff(const Matrix4x4& A, const Matrix4x4& B);
void print_matrix(const Matrix4x4& M);

struct TestCase {
    Matrix2x2 A;
    std::string name;
};

struct TestCase4 {
    Matrix4x4 A;
    std::string name;
};

Matrix2x2 reference_q(const Matrix2x2& A) {
    double x = A.a00;
    double y = A.a10;
    double r = std::hypot(x, y);
    if (r < kEps) {
        return {1.0, 0.0, 0.0, 1.0};
    }
    double c = x / r;
    double s = y / r;
    return {c, -s, s, c};
}

Matrix2x2 reference_r(const Matrix2x2& A) {
    double x = A.a00;
    double y = A.a10;
    double r = std::hypot(x, y);
    if (r < kEps) {
        return A;
    }
    double c = x / r;
    double s = y / r;
    Matrix2x2 G{c, s, -s, c};
    Matrix2x2 R = multiply(G, A);
    R.a10 = 0.0;
    return R;
}

double max_abs_diff(const Matrix2x2& A, const Matrix2x2& B) {
    double diff00 = std::abs(A.a00 - B.a00);
    double diff01 = std::abs(A.a01 - B.a01);
    double diff10 = std::abs(A.a10 - B.a10);
    double diff11 = std::abs(A.a11 - B.a11);
    return std::max(std::max(diff00, diff01), std::max(diff10, diff11));
}

Matrix2x2 transpose(const Matrix2x2& M) {
    return {M.a00, M.a10, M.a01, M.a11};
}

Matrix2x2 multiply(const Matrix2x2& A, const Matrix2x2& B) {
    Matrix2x2 out{};
    out.a00 = A.a00 * B.a00 + A.a01 * B.a10;
    out.a01 = A.a00 * B.a01 + A.a01 * B.a11;
    out.a10 = A.a10 * B.a00 + A.a11 * B.a10;
    out.a11 = A.a10 * B.a01 + A.a11 * B.a11;
    return out;
}

Matrix2x2 identity_matrix() {
    return {1.0, 0.0, 0.0, 1.0};
}

Matrix4x4 identity_matrix4() {
    Matrix4x4 I;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            I(r, c) = (r == c) ? 1.0 : 0.0;
        }
    }
    return I;
}

void print_matrix(const Matrix2x2& M) {
    std::cout << "[[" << M.a00 << ", " << M.a01 << "], ["
              << M.a10 << ", " << M.a11 << "]]";
}

Matrix4x4 transpose(const Matrix4x4& M) {
    Matrix4x4 out;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            out(r, c) = M(c, r);
        }
    }
    return out;
}

Matrix4x4 multiply(const Matrix4x4& A, const Matrix4x4& B) {
    Matrix4x4 out;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            double sum = 0.0;
            for (int k = 0; k < 4; ++k) {
                sum += A(r, k) * B(k, c);
            }
            out(r, c) = sum;
        }
    }
    return out;
}

double max_abs_diff(const Matrix4x4& A, const Matrix4x4& B) {
    double diff = 0.0;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            diff = std::max(diff, std::abs(A(r, c) - B(r, c)));
        }
    }
    return diff;
}

void print_matrix(const Matrix4x4& M) {
    std::cout << "[";
    for (int r = 0; r < 4; ++r) {
        if (r > 0) {
            std::cout << " ";
        }
        std::cout << "[";
        for (int c = 0; c < 4; ++c) {
            std::cout << M(r, c);
            if (c < 3) {
                std::cout << ", ";
            }
        }
        std::cout << "]";
        if (r < 3) {
            std::cout << "\n";
        }
    }
    std::cout << "]";
}

void apply_givens_rows(Matrix4x4& M, int i, int j, double c, double s, int col_start) {
    for (int col = col_start; col < 4; ++col) {
        double row_i = M(i, col);
        double row_j = M(j, col);
        M(i, col) = c * row_i + s * row_j;
        M(j, col) = -s * row_i + c * row_j;
    }
}

void apply_givens_cols(Matrix4x4& M, int i, int j, double c, double s) {
    for (int row = 0; row < 4; ++row) {
        double col_i = M(row, i);
        double col_j = M(row, j);
        M(row, i) = c * col_i - s * col_j;
        M(row, j) = s * col_i + c * col_j;
    }
}

void enforce_positive_diagonal(Matrix4x4& Q, Matrix4x4& R) {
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
}

void validate_qr_case(const TestCase& tc,
                      const Cordic& cordic,
                      double qr_tol,
                      double ortho_tol,
                      const std::string& label,
                      bool verbose) {
    auto result = qr_decompose_2x2(tc.A, cordic);
    auto ref_q = reference_q(tc.A);
    auto ref_r = reference_r(tc.A);

    Matrix2x2 qt = transpose(result.Q);
    Matrix2x2 qtq = multiply(qt, result.Q);
    Matrix2x2 recomposed = multiply(result.Q, result.R);

    if (verbose) {
        std::cout << label << " case '" << tc.name << "'\n";
        std::cout << "  Q: "; print_matrix(result.Q);
        std::cout << "  (ref "; print_matrix(ref_q); std::cout << ")\n";
        std::cout << "  R: "; print_matrix(result.R);
        std::cout << "  (ref "; print_matrix(ref_r); std::cout << ")\n";
        std::cout << "  Q^T·Q: "; print_matrix(qtq);
        std::cout << "  , Q·R: "; print_matrix(recomposed);
        std::cout << "  original: "; print_matrix(tc.A);
        std::cout << '\n';
    }

    double q_diff = max_abs_diff(result.Q, ref_q);
    if (q_diff > qr_tol) {
        std::ostringstream oss;
        oss << label << " Q mismatch for " << tc.name
            << " diff " << q_diff;
        throw std::runtime_error(oss.str());
    }

    double r_diff = max_abs_diff(result.R, ref_r);
    if (r_diff > qr_tol) {
        std::ostringstream oss;
        oss << label << " R mismatch for " << tc.name
            << " diff " << r_diff;
        throw std::runtime_error(oss.str());
    }

    double ortho_diff = max_abs_diff(qtq, identity_matrix());
    if (ortho_diff > ortho_tol) {
        std::ostringstream oss;
        oss << label << " orthogonality check failed for " << tc.name
            << " diff " << ortho_diff;
        throw std::runtime_error(oss.str());
    }

    double recon_diff = max_abs_diff(recomposed, tc.A);
    if (recon_diff > qr_tol) {
        std::ostringstream oss;
        oss << label << " reconstruction failed for " << tc.name
            << " diff " << recon_diff;
        throw std::runtime_error(oss.str());
    }
}

Cordic make_float_cordic() {
    CordicConfig cfg;
    cfg.iterations = 28;
    cfg.enable_fixed_point = false;
    return Cordic(cfg);
}

Cordic make_fixed_cordic() {
    CordicConfig cfg;
    cfg.iterations = 20;
    cfg.enable_fixed_point = true;
    cfg.integer_bits = 8;
    cfg.fractional_bits = 12;
    cfg.saturation = SYMSAT;
    cfg.rounding = ROUND;
    return Cordic(cfg);
}

}  // namespace

QR2x2Result qr_decompose_2x2(const Matrix2x2& A, const Cordic& cordic) {
    Matrix2x2 Q = identity_matrix();
    Matrix2x2 R = A;

    double x = A.a00;
    double y = A.a10;
    if (std::abs(x) < kEps && std::abs(y) < kEps) {
        return {Q, R};
    }

    auto vec = cordic.vectoring(x, y);
    auto cs = cordic.trig(vec.angle);
    double c = cs.first;
    double s = cs.second;

    if (vec.magnitude < kEps) {
        return {Q, R};
    }

    // Build rotation (G) that zeroes the (1,0) entry via left multiplication.
    Matrix2x2 G{c, s, -s, c};
    R = multiply(G, A);
    R.a10 = 0.0;
    Q = transpose(G);

    return {Q, R};
}

void run_qr2x2_tests(bool verbose) {
    const std::vector<TestCase> tests = {
        {{3.0, 5.0, 4.0, 2.0}, "basic_positive"},
        {{-3.0, 1.5, 4.0, -7.0}, "negative_a00"},
        {{0.0, 2.0, 5.0, 1.0}, "zero_a00"},
        {{1.0, -3.0, 0.0, 2.5}, "already_upper"},
        {{-1.25, 0.75, -2.5, 3.5}, "all_negative"},
        {{0.0, 0.0, 0.0, 0.0}, "all_zero"},
    };

    auto float_cordic = make_float_cordic();
    for (const auto& tc : tests) {
        validate_qr_case(tc, float_cordic, 1e-7, 1e-7, "[QR float]", verbose);
    }

    auto fixed_cordic = make_fixed_cordic();
    for (const auto& tc : tests) {
        validate_qr_case(tc, fixed_cordic, 5e-3, 5e-3, "[QR fixed]", verbose);
    }

    std::cout << "QR 2x2 tests passed (float + fixed)\n";
}

QR4x4Result qr_decompose_4x4(const Matrix4x4& A, const Cordic& cordic) {
    Matrix4x4 R = A;
    Matrix4x4 Qt = identity_matrix4();
    for (int col = 0; col < 4; ++col) {
        for (int row = 3; row > col; --row) {
            double x = R(col, col);
            double y = R(row, col);
            if (std::abs(y) < kEps4 && std::abs(x) < kEps4) {
                continue;
            }
            auto vec = cordic.vectoring(x, y);
            auto cs = cordic.trig(vec.angle);
            double c = cs.first;
            double s = cs.second;
            double norm = std::hypot(c, s);
            if (norm > 0.0) {
                c /= norm;
                s /= norm;
            }
            apply_givens_rows(R, col, row, c, s, col);
            apply_givens_rows(Qt, col, row, c, s, 0);
        }
    }
    Matrix4x4 Q = transpose(Qt);
    enforce_positive_diagonal(Q, R);
    return {Q, R};
}

QR4x4Result qr_decompose_4x4_stl(const Matrix4x4& A) {
    Matrix4x4 R = A;
    Matrix4x4 Qt = identity_matrix4();
    for (int col = 0; col < 4; ++col) {
        for (int row = 3; row > col; --row) {
            double x = R(col, col);
            double y = R(row, col);
            double r = std::hypot(x, y);
            if (r < kEps4) {
                continue;
            }
            double c = x / r;
            double s = y / r;
            apply_givens_rows(R, col, row, c, s, col);
            apply_givens_rows(Qt, col, row, c, s, 0);
        }
    }
    Matrix4x4 Q = transpose(Qt);
    enforce_positive_diagonal(Q, R);
    return {Q, R};
}

void validate_qr4_case(const TestCase4& tc,
                       const Cordic& cordic,
                       double qr_tol,
                       double ortho_tol,
                       const std::string& label,
                       bool verbose) {
    auto result = qr_decompose_4x4(tc.A, cordic);
    Matrix4x4 qt = transpose(result.Q);
    Matrix4x4 qtq = multiply(qt, result.Q);
    Matrix4x4 recomposed = multiply(result.Q, result.R);

    auto max_lower = [](const Matrix4x4& M) {
        double diff = 0.0;
        for (int r = 1; r < 4; ++r) {
            for (int c = 0; c < r; ++c) {
                diff = std::max(diff, std::abs(M(r, c)));
            }
        }
        return diff;
    };

    if (verbose) {
        std::cout << label << " 4x4 case '" << tc.name << "'\n";
        std::cout << "  Q:\n"; print_matrix(result.Q);
        std::cout << "\n  R:\n"; print_matrix(result.R);
        std::cout << "\n  Q^T·Q:\n"; print_matrix(qtq);
        std::cout << "\n  Q·R:\n"; print_matrix(recomposed);
        std::cout << "\n  original:\n"; print_matrix(tc.A);
        std::cout << "\n";
    }

    double ortho_diff = max_abs_diff(qtq, identity_matrix4());
    if (ortho_diff > ortho_tol) {
        std::ostringstream oss;
        oss << label << " orthogonality check failed for " << tc.name
            << " diff " << ortho_diff;
        throw std::runtime_error(oss.str());
    }

    double recon_diff = max_abs_diff(recomposed, tc.A);
    if (recon_diff > qr_tol) {
        std::ostringstream oss;
        oss << label << " reconstruction failed for " << tc.name
            << " diff " << recon_diff;
        throw std::runtime_error(oss.str());
    }

    double lower_diff = max_lower(result.R);
    if (lower_diff > qr_tol) {
        std::ostringstream oss;
        oss << label << " R lower-triangular check failed for " << tc.name
            << " diff " << lower_diff;
        throw std::runtime_error(oss.str());
    }
}

void run_qr4x4_tests(bool verbose) {
    const std::vector<TestCase4> tests = {
        {{{{3.0, 5.0, 2.0, -1.0},
           {4.0, 2.0, 7.0, 0.5},
           {-2.0, 1.0, 3.0, 4.0},
           {0.5, -1.5, 2.0, 6.0}}}, "mixed_values"},
        {{{{1.0, 0.0, 0.0, 0.0},
           {0.0, 1.0, 0.0, 0.0},
           {0.0, 0.0, 1.0, 0.0},
           {0.0, 0.0, 0.0, 1.0}}}, "identity"},
        {{{{-1.0, 2.0, -3.0, 4.0},
           {5.0, -6.0, 7.0, -8.0},
           {-9.0, 10.0, -11.0, 12.0},
           {13.0, -14.0, 15.0, -16.0}}}, "alternating"},
        {{{{0.1, 0.2, 0.3, 0.4},
           {0.5, 0.6, 0.7, 0.8},
           {0.9, 1.0, 1.1, 1.2},
           {1.3, 1.4, 1.5, 1.6}}}, "fractional"},
    };

    auto float_cordic = make_float_cordic();
    for (const auto& tc : tests) {
        validate_qr4_case(tc, float_cordic, 1e-6, 1e-6, "[QR4 float]", verbose);
    }

    auto fixed_cordic = make_fixed_cordic();
    for (const auto& tc : tests) {
        validate_qr4_case(tc, fixed_cordic, 2e-2, 2e-2, "[QR4 fixed]", verbose);
    }

    std::cout << "QR 4x4 tests passed (float + fixed)\n";
}

