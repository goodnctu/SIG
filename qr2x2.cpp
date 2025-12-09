#include "qr2x2.h"

#include <cmath>
#include <iostream>
#include <random>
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

// ============================================================================
// Complex Matrix Helper Functions
// ============================================================================

namespace {

CMatrix2x2 c_identity_matrix() {
    return {Complex(1.0, 0.0), Complex(0.0, 0.0),
            Complex(0.0, 0.0), Complex(1.0, 0.0)};
}

CMatrix2x2 c_conjugate_transpose(const CMatrix2x2& M) {
    return {std::conj(M.a00), std::conj(M.a10),
            std::conj(M.a01), std::conj(M.a11)};
}

CMatrix2x2 c_multiply(const CMatrix2x2& A, const CMatrix2x2& B) {
    CMatrix2x2 out{};
    out.a00 = A.a00 * B.a00 + A.a01 * B.a10;
    out.a01 = A.a00 * B.a01 + A.a01 * B.a11;
    out.a10 = A.a10 * B.a00 + A.a11 * B.a10;
    out.a11 = A.a10 * B.a01 + A.a11 * B.a11;
    return out;
}

double c_max_abs_diff(const CMatrix2x2& A, const CMatrix2x2& B) {
    double diff00 = std::abs(A.a00 - B.a00);
    double diff01 = std::abs(A.a01 - B.a01);
    double diff10 = std::abs(A.a10 - B.a10);
    double diff11 = std::abs(A.a11 - B.a11);
    return std::max(std::max(diff00, diff01), std::max(diff10, diff11));
}

void c_print_matrix(const CMatrix2x2& M) {
    auto fmt = [](const Complex& c) {
        std::ostringstream oss;
        oss << "(" << c.real() << "," << c.imag() << ")";
        return oss.str();
    };
    std::cout << "[[" << fmt(M.a00) << ", " << fmt(M.a01) << "], ["
              << fmt(M.a10) << ", " << fmt(M.a11) << "]]";
}

CMatrix4x4 c_identity_matrix4() {
    CMatrix4x4 I;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            I(r, c) = (r == c) ? Complex(1.0, 0.0) : Complex(0.0, 0.0);
        }
    }
    return I;
}

CMatrix4x4 c_conjugate_transpose(const CMatrix4x4& M) {
    CMatrix4x4 out;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            out(r, c) = std::conj(M(c, r));
        }
    }
    return out;
}

CMatrix4x4 c_multiply(const CMatrix4x4& A, const CMatrix4x4& B) {
    CMatrix4x4 out;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            Complex sum(0.0, 0.0);
            for (int k = 0; k < 4; ++k) {
                sum += A(r, k) * B(k, c);
            }
            out(r, c) = sum;
        }
    }
    return out;
}

double c_max_abs_diff(const CMatrix4x4& A, const CMatrix4x4& B) {
    double diff = 0.0;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            diff = std::max(diff, std::abs(A(r, c) - B(r, c)));
        }
    }
    return diff;
}

void c_print_matrix(const CMatrix4x4& M) {
    auto fmt = [](const Complex& c) {
        std::ostringstream oss;
        oss << "(" << c.real() << "," << c.imag() << ")";
        return oss.str();
    };
    std::cout << "[";
    for (int r = 0; r < 4; ++r) {
        if (r > 0) {
            std::cout << " ";
        }
        std::cout << "[";
        for (int c = 0; c < 4; ++c) {
            std::cout << fmt(M(r, c));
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

// Apply complex Givens rotation to rows i and j of matrix M
// G = [[conj(c), conj(s)], [-s, c]]
// This zeros out element (j, col) when applied to rows i and j
void c_apply_givens_rows(CMatrix4x4& M, int i, int j, Complex c, Complex s, int col_start) {
    for (int col = col_start; col < 4; ++col) {
        Complex row_i = M(i, col);
        Complex row_j = M(j, col);
        M(i, col) = std::conj(c) * row_i + std::conj(s) * row_j;
        M(j, col) = -s * row_i + c * row_j;
    }
}

// Enforce positive real diagonal in R by adjusting Q accordingly
void c_enforce_positive_diagonal(CMatrix4x4& Q, CMatrix4x4& R) {
    for (int i = 0; i < 4; ++i) {
        double diag_abs = std::abs(R(i, i));
        if (diag_abs > kEps4) {
            Complex phase = R(i, i) / diag_abs;  // Unit complex number
            Complex phase_conj = std::conj(phase);
            // Multiply row i of R by conj(phase) to make diagonal positive real
            for (int col = i; col < 4; ++col) {
                R(i, col) *= phase_conj;
            }
            // Multiply column i of Q by phase to compensate
            for (int row = 0; row < 4; ++row) {
                Q(row, i) *= phase;
            }
        }
    }
}

struct CTestCase {
    CMatrix2x2 A;
    std::string name;
};

struct CTestCase4 {
    CMatrix4x4 A;
    std::string name;
};

}  // namespace

// ============================================================================
// Complex QR Decomposition Implementations
// ============================================================================

CQR2x2Result cqr_decompose_2x2(const CMatrix2x2& A, const Cordic& cordic) {
    CMatrix2x2 Q = c_identity_matrix();
    CMatrix2x2 R = A;

    Complex a = A.a00;
    Complex b = A.a10;
    
    double abs_a = std::abs(a);
    double abs_b = std::abs(b);
    
    if (abs_a < kEps && abs_b < kEps) {
        return {Q, R};
    }

    // Use CORDIC to compute the magnitude r = sqrt(|a|^2 + |b|^2)
    auto vec = cordic.vectoring(abs_a, abs_b);
    double r = vec.magnitude;
    
    if (r < kEps) {
        return {Q, R};
    }

    // Complex Givens rotation:
    // c = a / r (complex)
    // s = b / r (complex)
    // G = [[conj(c), conj(s)], [-s, c]]
    // G * [a; b] = [r; 0]
    Complex c = a / r;
    Complex s = b / r;

    // G * A = R
    // G = [[conj(c), conj(s)], [-s, c]]
    CMatrix2x2 G{std::conj(c), std::conj(s), -s, c};
    R = c_multiply(G, A);
    R.a10 = Complex(0.0, 0.0);  // Force to zero (numerical cleanup)
    
    // Q = G^H (conjugate transpose of G)
    Q = c_conjugate_transpose(G);

    return {Q, R};
}

CQR4x4Result cqr_decompose_4x4(const CMatrix4x4& A, const Cordic& cordic) {
    CMatrix4x4 R = A;
    CMatrix4x4 Qt = c_identity_matrix4();  // Will store G_n * ... * G_1
    
    for (int col = 0; col < 4; ++col) {
        for (int row = 3; row > col; --row) {
            Complex a = R(col, col);
            Complex b = R(row, col);
            
            double abs_a = std::abs(a);
            double abs_b = std::abs(b);
            
            if (abs_a < kEps4 && abs_b < kEps4) {
                continue;
            }
            
            // Use CORDIC to compute magnitude
            auto vec = cordic.vectoring(abs_a, abs_b);
            double r = vec.magnitude;
            
            if (r < kEps4) {
                continue;
            }
            
            // Complex Givens: c = a/r, s = b/r
            Complex c = a / r;
            Complex s = b / r;
            
            // Apply Givens rotation to R and Qt
            c_apply_givens_rows(R, col, row, c, s, col);
            c_apply_givens_rows(Qt, col, row, c, s, 0);
        }
    }
    
    // Q = Qt^H (conjugate transpose)
    CMatrix4x4 Q = c_conjugate_transpose(Qt);
    
    // Optionally enforce positive real diagonal
    c_enforce_positive_diagonal(Q, R);
    
    return {Q, R};
}

CQR4x4Result cqr_decompose_4x4_stl(const CMatrix4x4& A) {
    CMatrix4x4 R = A;
    CMatrix4x4 Qt = c_identity_matrix4();
    
    for (int col = 0; col < 4; ++col) {
        for (int row = 3; row > col; --row) {
            Complex a = R(col, col);
            Complex b = R(row, col);
            
            double abs_a = std::abs(a);
            double abs_b = std::abs(b);
            double r = std::hypot(abs_a, abs_b);
            
            if (r < kEps4) {
                continue;
            }
            
            Complex c = a / r;
            Complex s = b / r;
            
            c_apply_givens_rows(R, col, row, c, s, col);
            c_apply_givens_rows(Qt, col, row, c, s, 0);
        }
    }
    
    CMatrix4x4 Q = c_conjugate_transpose(Qt);
    c_enforce_positive_diagonal(Q, R);
    
    return {Q, R};
}

// ============================================================================
// Complex QR Tests
// ============================================================================

namespace {

void validate_cqr_case(const CTestCase& tc,
                       const Cordic& cordic,
                       double qr_tol,
                       double ortho_tol,
                       const std::string& label,
                       bool verbose) {
    auto result = cqr_decompose_2x2(tc.A, cordic);
    
    CMatrix2x2 qh = c_conjugate_transpose(result.Q);
    CMatrix2x2 qhq = c_multiply(qh, result.Q);
    CMatrix2x2 recomposed = c_multiply(result.Q, result.R);

    if (verbose) {
        std::cout << label << " case '" << tc.name << "'\n";
        std::cout << "  Q: "; c_print_matrix(result.Q); std::cout << "\n";
        std::cout << "  R: "; c_print_matrix(result.R); std::cout << "\n";
        std::cout << "  Q^H·Q: "; c_print_matrix(qhq); std::cout << "\n";
        std::cout << "  Q·R: "; c_print_matrix(recomposed); std::cout << "\n";
        std::cout << "  original: "; c_print_matrix(tc.A); std::cout << "\n";
    }

    // Check unitarity: Q^H * Q = I
    double ortho_diff = c_max_abs_diff(qhq, c_identity_matrix());
    if (ortho_diff > ortho_tol) {
        std::ostringstream oss;
        oss << label << " unitarity check failed for " << tc.name
            << " diff " << ortho_diff;
        throw std::runtime_error(oss.str());
    }

    // Check reconstruction: Q * R = A
    double recon_diff = c_max_abs_diff(recomposed, tc.A);
    if (recon_diff > qr_tol) {
        std::ostringstream oss;
        oss << label << " reconstruction failed for " << tc.name
            << " diff " << recon_diff;
        throw std::runtime_error(oss.str());
    }

    // Check R is upper triangular
    if (std::abs(result.R.a10) > qr_tol) {
        std::ostringstream oss;
        oss << label << " R not upper triangular for " << tc.name
            << " R(1,0) = " << std::abs(result.R.a10);
        throw std::runtime_error(oss.str());
    }
}

void validate_cqr4_case(const CTestCase4& tc,
                        const Cordic& cordic,
                        double qr_tol,
                        double ortho_tol,
                        const std::string& label,
                        bool verbose) {
    auto result = cqr_decompose_4x4(tc.A, cordic);
    
    CMatrix4x4 qh = c_conjugate_transpose(result.Q);
    CMatrix4x4 qhq = c_multiply(qh, result.Q);
    CMatrix4x4 recomposed = c_multiply(result.Q, result.R);

    auto max_lower = [](const CMatrix4x4& M) {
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
        std::cout << "  Q:\n"; c_print_matrix(result.Q); std::cout << "\n";
        std::cout << "  R:\n"; c_print_matrix(result.R); std::cout << "\n";
        std::cout << "  Q^H·Q:\n"; c_print_matrix(qhq); std::cout << "\n";
        std::cout << "  Q·R:\n"; c_print_matrix(recomposed); std::cout << "\n";
        std::cout << "  original:\n"; c_print_matrix(tc.A); std::cout << "\n";
    }

    // Check unitarity
    double ortho_diff = c_max_abs_diff(qhq, c_identity_matrix4());
    if (ortho_diff > ortho_tol) {
        std::ostringstream oss;
        oss << label << " unitarity check failed for " << tc.name
            << " diff " << ortho_diff;
        throw std::runtime_error(oss.str());
    }

    // Check reconstruction
    double recon_diff = c_max_abs_diff(recomposed, tc.A);
    if (recon_diff > qr_tol) {
        std::ostringstream oss;
        oss << label << " reconstruction failed for " << tc.name
            << " diff " << recon_diff;
        throw std::runtime_error(oss.str());
    }

    // Check R is upper triangular
    double lower_diff = max_lower(result.R);
    if (lower_diff > qr_tol) {
        std::ostringstream oss;
        oss << label << " R not upper triangular for " << tc.name
            << " diff " << lower_diff;
        throw std::runtime_error(oss.str());
    }
}

}  // namespace

CMatrix2x2 generate_random_cmatrix2x2(std::mt19937& rng, double range = 5.0) {
    std::uniform_real_distribution<double> dist(-range, range);
    return {
        Complex(dist(rng), dist(rng)), Complex(dist(rng), dist(rng)),
        Complex(dist(rng), dist(rng)), Complex(dist(rng), dist(rng))
    };
}

CMatrix4x4 generate_random_cmatrix4x4(std::mt19937& rng, double range = 5.0) {
    std::uniform_real_distribution<double> dist(-range, range);
    CMatrix4x4 M;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            M(r, c) = Complex(dist(rng), dist(rng));
        }
    }
    return M;
}

void run_cqr2x2_tests(bool verbose) {
    std::vector<CTestCase> tests = {
        // Pure real cases (should behave like real QR)
        {{Complex(3.0, 0.0), Complex(5.0, 0.0),
          Complex(4.0, 0.0), Complex(2.0, 0.0)}, "real_basic"},
        
        // Pure imaginary cases
        {{Complex(0.0, 3.0), Complex(0.0, 5.0),
          Complex(0.0, 4.0), Complex(0.0, 2.0)}, "imaginary_basic"},
        
        // Mixed complex cases
        {{Complex(3.0, 1.0), Complex(2.0, -1.0),
          Complex(1.0, 2.0), Complex(4.0, 3.0)}, "complex_mixed"},
        
        {{Complex(1.0, 1.0), Complex(0.0, 0.0),
          Complex(1.0, -1.0), Complex(2.0, 0.0)}, "complex_column"},
        
        // Near-zero cases
        {{Complex(1e-14, 1e-14), Complex(1.0, 0.0),
          Complex(1e-14, -1e-14), Complex(2.0, 1.0)}, "near_zero_column"},
        
        // All zeros
        {{Complex(0.0, 0.0), Complex(0.0, 0.0),
          Complex(0.0, 0.0), Complex(0.0, 0.0)}, "all_zero"},
    };

    // Add random test cases
    std::mt19937 rng(12345);  // Fixed seed for reproducibility
    for (int i = 0; i < 10; ++i) {
        CMatrix2x2 M = generate_random_cmatrix2x2(rng);
        tests.push_back({M, "random_" + std::to_string(i)});
    }

    auto float_cordic = make_float_cordic();
    for (const auto& tc : tests) {
        validate_cqr_case(tc, float_cordic, 1e-7, 1e-7, "[CQR float]", verbose);
    }

    auto fixed_cordic = make_fixed_cordic();
    for (const auto& tc : tests) {
        validate_cqr_case(tc, fixed_cordic, 5e-3, 5e-3, "[CQR fixed]", verbose);
    }

    std::cout << "Complex QR 2x2 tests passed (float + fixed)\n";
}

void run_cqr4x4_tests(bool verbose) {
    std::vector<CTestCase4> tests = {
        // Real matrix (should behave like real QR)
        {{{{Complex(3.0, 0.0), Complex(5.0, 0.0), Complex(2.0, 0.0), Complex(-1.0, 0.0)},
           {Complex(4.0, 0.0), Complex(2.0, 0.0), Complex(7.0, 0.0), Complex(0.5, 0.0)},
           {Complex(-2.0, 0.0), Complex(1.0, 0.0), Complex(3.0, 0.0), Complex(4.0, 0.0)},
           {Complex(0.5, 0.0), Complex(-1.5, 0.0), Complex(2.0, 0.0), Complex(6.0, 0.0)}}}, "real_mixed"},
        
        // Complex identity
        {{{{Complex(1.0, 0.0), Complex(0.0, 0.0), Complex(0.0, 0.0), Complex(0.0, 0.0)},
           {Complex(0.0, 0.0), Complex(1.0, 0.0), Complex(0.0, 0.0), Complex(0.0, 0.0)},
           {Complex(0.0, 0.0), Complex(0.0, 0.0), Complex(1.0, 0.0), Complex(0.0, 0.0)},
           {Complex(0.0, 0.0), Complex(0.0, 0.0), Complex(0.0, 0.0), Complex(1.0, 0.0)}}}, "identity"},
        
        // Mixed complex values
        {{{{Complex(1.0, 2.0), Complex(3.0, -1.0), Complex(0.5, 0.5), Complex(-1.0, 1.0)},
           {Complex(2.0, 1.0), Complex(-1.0, 2.0), Complex(1.0, -1.0), Complex(0.0, 2.0)},
           {Complex(-1.0, -1.0), Complex(2.0, 0.0), Complex(3.0, 1.0), Complex(1.0, 0.5)},
           {Complex(0.5, -0.5), Complex(1.0, 1.0), Complex(-2.0, 1.0), Complex(4.0, 0.0)}}}, "complex_mixed"},
        
        // Hermitian-like structure
        {{{{Complex(4.0, 0.0), Complex(1.0, 1.0), Complex(2.0, -1.0), Complex(0.0, 0.5)},
           {Complex(1.0, -1.0), Complex(3.0, 0.0), Complex(0.5, 0.5), Complex(1.0, 0.0)},
           {Complex(2.0, 1.0), Complex(0.5, -0.5), Complex(2.0, 0.0), Complex(-1.0, 1.0)},
           {Complex(0.0, -0.5), Complex(1.0, 0.0), Complex(-1.0, -1.0), Complex(5.0, 0.0)}}}, "hermitian_like"},
    };

    // Add random test cases
    std::mt19937 rng(67890);  // Fixed seed for reproducibility
    for (int i = 0; i < 10; ++i) {
        CMatrix4x4 M = generate_random_cmatrix4x4(rng);
        tests.push_back({M, "random_" + std::to_string(i)});
    }

    auto float_cordic = make_float_cordic();
    for (const auto& tc : tests) {
        validate_cqr4_case(tc, float_cordic, 1e-6, 1e-6, "[CQR4 float]", verbose);
    }

    auto fixed_cordic = make_fixed_cordic();
    for (const auto& tc : tests) {
        validate_cqr4_case(tc, fixed_cordic, 2e-2, 2e-2, "[CQR4 fixed]", verbose);
    }

    std::cout << "Complex QR 4x4 tests passed (float + fixed)\n";
}

