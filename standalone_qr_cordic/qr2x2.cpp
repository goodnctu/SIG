/**
 * @file qr2x2.cpp
 * @brief Standalone QR Decomposition implementation
 */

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

// ============================================================================
// Real Matrix Helper Functions
// ============================================================================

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
    cfg.saturation = SYMMETRIC_SAT;
    cfg.rounding = ROUND_NEAREST;
    return Cordic(cfg);
}

// ============================================================================
// Complex Matrix Helper Functions
// ============================================================================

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

void c_apply_givens_rows(CMatrix4x4& M, int i, int j, Complex c, Complex s, int col_start) {
    for (int col = col_start; col < 4; ++col) {
        Complex row_i = M(i, col);
        Complex row_j = M(j, col);
        M(i, col) = std::conj(c) * row_i + std::conj(s) * row_j;
        M(j, col) = -s * row_i + c * row_j;
    }
}

void c_enforce_positive_diagonal(CMatrix4x4& Q, CMatrix4x4& R) {
    for (int i = 0; i < 4; ++i) {
        double diag_abs = std::abs(R(i, i));
        if (diag_abs > kEps4) {
            Complex phase = R(i, i) / diag_abs;
            Complex phase_conj = std::conj(phase);
            for (int col = i; col < 4; ++col) {
                R(i, col) *= phase_conj;
            }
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

}  // namespace

// ============================================================================
// Real QR Decomposition Implementations
// ============================================================================

QR2x2Result qr_decompose_2x2(const Matrix2x2& A, const Cordic& cordic) {
    Matrix2x2 Q = identity_matrix();
    Matrix2x2 R = A;

    double x = A.a00;
    double y = A.a10;
    
    // Use CORDIC vectoring to get magnitude (avoids angle->trig round-trip)
    auto vec = cordic.vectoring(x, y);
    double r = vec.magnitude;
    
    if (r < kEps) {
        return {Q, R};
    }

    // Direct computation: c = x/r, s = y/r (more efficient than trig(angle))
    double c = x / r;
    double s = y / r;

    Matrix2x2 G{c, s, -s, c};
    R = multiply(G, A);
    R.a10 = 0.0;
    Q = transpose(G);

    return {Q, R};
}

QR4x4Result qr_decompose_4x4(const Matrix4x4& A, const Cordic& cordic) {
    Matrix4x4 R = A;
    Matrix4x4 Qt = identity_matrix4();
    for (int col = 0; col < 4; ++col) {
        for (int row = 3; row > col; --row) {
            double x = R(col, col);
            double y = R(row, col);
            
            // Use CORDIC vectoring to get magnitude
            auto vec = cordic.vectoring(x, y);
            double r = vec.magnitude;
            
            if (r < kEps4) {
                continue;
            }
            
            // Direct computation: c = x/r, s = y/r
            // More efficient than: trig(angle) -> hypot normalization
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

// ============================================================================
// Fixed-Point QR Decomposition Implementations
// ============================================================================

namespace {

// Quantized Givens rotation for rows - all operations are quantized
void apply_givens_rows_fixed(Matrix4x4& M, int i, int j, double c, double s, 
                              int col_start, const Quantizer& q) {
    for (int col = col_start; col < 4; ++col) {
        double row_i = M(i, col);
        double row_j = M(j, col);
        // Quantize each multiplication and addition
        double c_row_i = q.quantize(c * row_i);
        double s_row_j = q.quantize(s * row_j);
        double neg_s_row_i = q.quantize(-s * row_i);
        double c_row_j = q.quantize(c * row_j);
        M(i, col) = q.quantize(c_row_i + s_row_j);
        M(j, col) = q.quantize(neg_s_row_i + c_row_j);
    }
}

// Quantized enforcement of positive diagonal
void enforce_positive_diagonal_fixed(Matrix4x4& Q, Matrix4x4& R, const Quantizer& q) {
    for (int i = 0; i < 4; ++i) {
        if (R(i, i) < 0.0) {
            for (int col = i; col < 4; ++col) {
                R(i, col) = q.quantize(-R(i, col));
            }
            for (int row = 0; row < 4; ++row) {
                Q(row, i) = q.quantize(-Q(row, i));
            }
        }
    }
}

// Quantized matrix transpose
Matrix4x4 transpose_fixed(const Matrix4x4& M, const Quantizer& q) {
    Matrix4x4 out;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            out(r, c) = q.quantize(M(c, r));
        }
    }
    return out;
}

// Complex quantized Givens rotation
void c_apply_givens_rows_fixed(CMatrix4x4& M, int i, int j, Complex c, Complex s, 
                                int col_start, const Quantizer& q) {
    auto qc = [&q](const Complex& z) {
        return Complex(q.quantize(z.real()), q.quantize(z.imag()));
    };
    
    for (int col = col_start; col < 4; ++col) {
        Complex row_i = M(i, col);
        Complex row_j = M(j, col);
        // Quantize each operation
        Complex conj_c_row_i = qc(std::conj(c) * row_i);
        Complex conj_s_row_j = qc(std::conj(s) * row_j);
        Complex neg_s_row_i = qc(-s * row_i);
        Complex c_row_j = qc(c * row_j);
        M(i, col) = qc(conj_c_row_i + conj_s_row_j);
        M(j, col) = qc(neg_s_row_i + c_row_j);
    }
}

// Quantized complex matrix conjugate transpose
CMatrix4x4 c_conjugate_transpose_fixed(const CMatrix4x4& M, const Quantizer& q) {
    CMatrix4x4 out;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            Complex conj_val = std::conj(M(c, r));
            out(r, c) = Complex(q.quantize(conj_val.real()), q.quantize(conj_val.imag()));
        }
    }
    return out;
}

// Quantized complex positive diagonal enforcement
void c_enforce_positive_diagonal_fixed(CMatrix4x4& Q, CMatrix4x4& R, const Quantizer& q) {
    auto qc = [&q](const Complex& z) {
        return Complex(q.quantize(z.real()), q.quantize(z.imag()));
    };
    
    for (int i = 0; i < 4; ++i) {
        double diag_abs = std::abs(R(i, i));
        if (diag_abs > kEps4) {
            Complex phase = R(i, i) / diag_abs;
            Complex phase_conj = std::conj(phase);
            for (int col = i; col < 4; ++col) {
                R(i, col) = qc(R(i, col) * phase_conj);
            }
            for (int row = 0; row < 4; ++row) {
                Q(row, i) = qc(Q(row, i) * phase);
            }
        }
    }
}

}  // namespace

QR4x4Result qr_decompose_4x4_fixed(const Matrix4x4& A, const Cordic& cordic) {
    // Create quantizer with same config as CORDIC
    Quantizer q;
    QuantizerConfig qcfg;
    qcfg.enabled = cordic.config().enable_fixed_point;
    qcfg.sign_type = cordic.config().sign_type;
    qcfg.integer_bits = cordic.config().integer_bits;
    qcfg.fractional_bits = cordic.config().fractional_bits;
    qcfg.saturation = cordic.config().saturation;
    qcfg.rounding = cordic.config().rounding;
    q.configure(qcfg);
    
    // Quantize input matrix
    Matrix4x4 R;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            R(r, c) = q.quantize(A(r, c));
        }
    }
    
    Matrix4x4 Qt = identity_matrix4();
    
    for (int col = 0; col < 4; ++col) {
        for (int row = 3; row > col; --row) {
            double x = R(col, col);
            double y = R(row, col);
            
            // Use CORDIC to compute magnitude (with internal quantization)
            auto vec = cordic.vectoring(x, y);
            double r_mag = vec.magnitude;
            
            if (r_mag < kEps4) {
                continue;
            }
            
            // Quantize the division results
            double c = q.quantize(x / r_mag);
            double s = q.quantize(y / r_mag);
            
            // Apply quantized Givens rotation
            apply_givens_rows_fixed(R, col, row, c, s, col, q);
            apply_givens_rows_fixed(Qt, col, row, c, s, 0, q);
        }
    }
    
    Matrix4x4 Q = transpose_fixed(Qt, q);
    enforce_positive_diagonal_fixed(Q, R, q);
    return {Q, R};
}

CQR4x4Result cqr_decompose_4x4_fixed(const CMatrix4x4& A, const Cordic& cordic) {
    // Create quantizer with same config as CORDIC
    Quantizer q;
    QuantizerConfig qcfg;
    qcfg.enabled = cordic.config().enable_fixed_point;
    qcfg.sign_type = cordic.config().sign_type;
    qcfg.integer_bits = cordic.config().integer_bits;
    qcfg.fractional_bits = cordic.config().fractional_bits;
    qcfg.saturation = cordic.config().saturation;
    qcfg.rounding = cordic.config().rounding;
    q.configure(qcfg);
    
    auto qc = [&q](const Complex& z) {
        return Complex(q.quantize(z.real()), q.quantize(z.imag()));
    };
    
    // Quantize input matrix
    CMatrix4x4 R;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            R(r, c) = qc(A(r, c));
        }
    }
    
    CMatrix4x4 Qt = c_identity_matrix4();
    
    for (int col = 0; col < 4; ++col) {
        for (int row = 3; row > col; --row) {
            Complex a = R(col, col);
            Complex b = R(row, col);
            
            double abs_a = std::abs(a);
            double abs_b = std::abs(b);
            
            // Use CORDIC to compute magnitude
            auto vec = cordic.vectoring(abs_a, abs_b);
            double r_mag = vec.magnitude;
            
            if (r_mag < kEps4) {
                continue;
            }
            
            // Compute and quantize c, s
            Complex c_val = qc(a / r_mag);
            Complex s_val = qc(b / r_mag);
            
            // Apply quantized complex Givens rotation
            c_apply_givens_rows_fixed(R, col, row, c_val, s_val, col, q);
            c_apply_givens_rows_fixed(Qt, col, row, c_val, s_val, 0, q);
        }
    }
    
    CMatrix4x4 Q = c_conjugate_transpose_fixed(Qt, q);
    c_enforce_positive_diagonal_fixed(Q, R, q);
    
    return {Q, R};
}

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

    auto vec = cordic.vectoring(abs_a, abs_b);
    double r = vec.magnitude;
    
    if (r < kEps) {
        return {Q, R};
    }

    Complex c = a / r;
    Complex s = b / r;

    CMatrix2x2 G{std::conj(c), std::conj(s), -s, c};
    R = c_multiply(G, A);
    R.a10 = Complex(0.0, 0.0);
    
    Q = c_conjugate_transpose(G);

    return {Q, R};
}

CQR4x4Result cqr_decompose_4x4(const CMatrix4x4& A, const Cordic& cordic) {
    CMatrix4x4 R = A;
    CMatrix4x4 Qt = c_identity_matrix4();
    
    for (int col = 0; col < 4; ++col) {
        for (int row = 3; row > col; --row) {
            Complex a = R(col, col);
            Complex b = R(row, col);
            
            double abs_a = std::abs(a);
            double abs_b = std::abs(b);
            
            if (abs_a < kEps4 && abs_b < kEps4) {
                continue;
            }
            
            auto vec = cordic.vectoring(abs_a, abs_b);
            double r = vec.magnitude;
            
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
// Test Functions
// ============================================================================

namespace {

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

    double ortho_diff = c_max_abs_diff(qhq, c_identity_matrix());
    if (ortho_diff > ortho_tol) {
        std::ostringstream oss;
        oss << label << " unitarity check failed for " << tc.name
            << " diff " << ortho_diff;
        throw std::runtime_error(oss.str());
    }

    double recon_diff = c_max_abs_diff(recomposed, tc.A);
    if (recon_diff > qr_tol) {
        std::ostringstream oss;
        oss << label << " reconstruction failed for " << tc.name
            << " diff " << recon_diff;
        throw std::runtime_error(oss.str());
    }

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

    double ortho_diff = c_max_abs_diff(qhq, c_identity_matrix4());
    if (ortho_diff > ortho_tol) {
        std::ostringstream oss;
        oss << label << " unitarity check failed for " << tc.name
            << " diff " << ortho_diff;
        throw std::runtime_error(oss.str());
    }

    double recon_diff = c_max_abs_diff(recomposed, tc.A);
    if (recon_diff > qr_tol) {
        std::ostringstream oss;
        oss << label << " reconstruction failed for " << tc.name
            << " diff " << recon_diff;
        throw std::runtime_error(oss.str());
    }

    double lower_diff = max_lower(result.R);
    if (lower_diff > qr_tol) {
        std::ostringstream oss;
        oss << label << " R not upper triangular for " << tc.name
            << " diff " << lower_diff;
        throw std::runtime_error(oss.str());
    }
}

}  // namespace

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

void run_cqr2x2_tests(bool verbose) {
    std::vector<CTestCase> tests = {
        {{Complex(3.0, 0.0), Complex(5.0, 0.0),
          Complex(4.0, 0.0), Complex(2.0, 0.0)}, "real_basic"},
        {{Complex(0.0, 3.0), Complex(0.0, 5.0),
          Complex(0.0, 4.0), Complex(0.0, 2.0)}, "imaginary_basic"},
        {{Complex(3.0, 1.0), Complex(2.0, -1.0),
          Complex(1.0, 2.0), Complex(4.0, 3.0)}, "complex_mixed"},
        {{Complex(1.0, 1.0), Complex(0.0, 0.0),
          Complex(1.0, -1.0), Complex(2.0, 0.0)}, "complex_column"},
        {{Complex(1e-14, 1e-14), Complex(1.0, 0.0),
          Complex(1e-14, -1e-14), Complex(2.0, 1.0)}, "near_zero_column"},
        {{Complex(0.0, 0.0), Complex(0.0, 0.0),
          Complex(0.0, 0.0), Complex(0.0, 0.0)}, "all_zero"},
    };

    // Add random test cases
    std::mt19937 rng(12345);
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
        {{{{Complex(3.0, 0.0), Complex(5.0, 0.0), Complex(2.0, 0.0), Complex(-1.0, 0.0)},
           {Complex(4.0, 0.0), Complex(2.0, 0.0), Complex(7.0, 0.0), Complex(0.5, 0.0)},
           {Complex(-2.0, 0.0), Complex(1.0, 0.0), Complex(3.0, 0.0), Complex(4.0, 0.0)},
           {Complex(0.5, 0.0), Complex(-1.5, 0.0), Complex(2.0, 0.0), Complex(6.0, 0.0)}}}, "real_mixed"},
        {{{{Complex(1.0, 0.0), Complex(0.0, 0.0), Complex(0.0, 0.0), Complex(0.0, 0.0)},
           {Complex(0.0, 0.0), Complex(1.0, 0.0), Complex(0.0, 0.0), Complex(0.0, 0.0)},
           {Complex(0.0, 0.0), Complex(0.0, 0.0), Complex(1.0, 0.0), Complex(0.0, 0.0)},
           {Complex(0.0, 0.0), Complex(0.0, 0.0), Complex(0.0, 0.0), Complex(1.0, 0.0)}}}, "identity"},
        {{{{Complex(1.0, 2.0), Complex(3.0, -1.0), Complex(0.5, 0.5), Complex(-1.0, 1.0)},
           {Complex(2.0, 1.0), Complex(-1.0, 2.0), Complex(1.0, -1.0), Complex(0.0, 2.0)},
           {Complex(-1.0, -1.0), Complex(2.0, 0.0), Complex(3.0, 1.0), Complex(1.0, 0.5)},
           {Complex(0.5, -0.5), Complex(1.0, 1.0), Complex(-2.0, 1.0), Complex(4.0, 0.0)}}}, "complex_mixed"},
        {{{{Complex(4.0, 0.0), Complex(1.0, 1.0), Complex(2.0, -1.0), Complex(0.0, 0.5)},
           {Complex(1.0, -1.0), Complex(3.0, 0.0), Complex(0.5, 0.5), Complex(1.0, 0.0)},
           {Complex(2.0, 1.0), Complex(0.5, -0.5), Complex(2.0, 0.0), Complex(-1.0, 1.0)},
           {Complex(0.0, -0.5), Complex(1.0, 0.0), Complex(-1.0, -1.0), Complex(5.0, 0.0)}}}, "hermitian_like"},
    };

    // Add random test cases
    std::mt19937 rng(67890);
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

// ============================================================================
// Fixed-Point QR Tests
// ============================================================================

namespace {

void validate_qr4_fixed_case(const TestCase4& tc,
                              const Cordic& cordic,
                              double qr_tol,
                              double ortho_tol,
                              const std::string& label,
                              bool verbose) {
    auto result = qr_decompose_4x4_fixed(tc.A, cordic);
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

void validate_cqr4_fixed_case(const CTestCase4& tc,
                               const Cordic& cordic,
                               double qr_tol,
                               double ortho_tol,
                               const std::string& label,
                               bool verbose) {
    auto result = cqr_decompose_4x4_fixed(tc.A, cordic);
    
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

    double ortho_diff = c_max_abs_diff(qhq, c_identity_matrix4());
    if (ortho_diff > ortho_tol) {
        std::ostringstream oss;
        oss << label << " unitarity check failed for " << tc.name
            << " diff " << ortho_diff;
        throw std::runtime_error(oss.str());
    }

    double recon_diff = c_max_abs_diff(recomposed, tc.A);
    if (recon_diff > qr_tol) {
        std::ostringstream oss;
        oss << label << " reconstruction failed for " << tc.name
            << " diff " << recon_diff;
        throw std::runtime_error(oss.str());
    }

    double lower_diff = max_lower(result.R);
    if (lower_diff > qr_tol) {
        std::ostringstream oss;
        oss << label << " R not upper triangular for " << tc.name
            << " diff " << lower_diff;
        throw std::runtime_error(oss.str());
    }
}

}  // namespace

void run_qr4x4_fixed_tests(bool verbose) {
    std::vector<TestCase4> tests = {
        {{{{3.0, 5.0, 2.0, -1.0},
           {4.0, 2.0, 7.0, 0.5},
           {-2.0, 1.0, 3.0, 4.0},
           {0.5, -1.5, 2.0, 6.0}}}, "mixed_values"},
        {{{{1.0, 0.0, 0.0, 0.0},
           {0.0, 1.0, 0.0, 0.0},
           {0.0, 0.0, 1.0, 0.0},
           {0.0, 0.0, 0.0, 1.0}}}, "identity"},
        {{{{0.1, 0.2, 0.3, 0.4},
           {0.5, 0.6, 0.7, 0.8},
           {0.9, 1.0, 1.1, 1.2},
           {1.3, 1.4, 1.5, 1.6}}}, "fractional"},
    };

    // Add random test cases
    std::mt19937 rng(11111);
    for (int i = 0; i < 5; ++i) {
        Matrix4x4 M;
        std::uniform_real_distribution<double> dist(-3.0, 3.0);
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                M(r, c) = dist(rng);
            }
        }
        tests.push_back({M, "random_" + std::to_string(i)});
    }

    // Test with fixed-point CORDIC (full quantization)
    // Use larger tolerances because quantization error accumulates in all operations
    auto fixed_cordic = make_fixed_cordic();
    for (const auto& tc : tests) {
        validate_qr4_fixed_case(tc, fixed_cordic, 0.2, 0.2, "[QR4 full-fixed]", verbose);
    }

    std::cout << "QR 4x4 full fixed-point tests passed\n";
}

void run_cqr4x4_fixed_tests(bool verbose) {
    std::vector<CTestCase4> tests = {
        {{{{Complex(3.0, 0.0), Complex(5.0, 0.0), Complex(2.0, 0.0), Complex(-1.0, 0.0)},
           {Complex(4.0, 0.0), Complex(2.0, 0.0), Complex(7.0, 0.0), Complex(0.5, 0.0)},
           {Complex(-2.0, 0.0), Complex(1.0, 0.0), Complex(3.0, 0.0), Complex(4.0, 0.0)},
           {Complex(0.5, 0.0), Complex(-1.5, 0.0), Complex(2.0, 0.0), Complex(6.0, 0.0)}}}, "real_mixed"},
        {{{{Complex(1.0, 0.0), Complex(0.0, 0.0), Complex(0.0, 0.0), Complex(0.0, 0.0)},
           {Complex(0.0, 0.0), Complex(1.0, 0.0), Complex(0.0, 0.0), Complex(0.0, 0.0)},
           {Complex(0.0, 0.0), Complex(0.0, 0.0), Complex(1.0, 0.0), Complex(0.0, 0.0)},
           {Complex(0.0, 0.0), Complex(0.0, 0.0), Complex(0.0, 0.0), Complex(1.0, 0.0)}}}, "identity"},
        {{{{Complex(1.0, 2.0), Complex(3.0, -1.0), Complex(0.5, 0.5), Complex(-1.0, 1.0)},
           {Complex(2.0, 1.0), Complex(-1.0, 2.0), Complex(1.0, -1.0), Complex(0.0, 2.0)},
           {Complex(-1.0, -1.0), Complex(2.0, 0.0), Complex(3.0, 1.0), Complex(1.0, 0.5)},
           {Complex(0.5, -0.5), Complex(1.0, 1.0), Complex(-2.0, 1.0), Complex(4.0, 0.0)}}}, "complex_mixed"},
    };

    // Add random test cases
    std::mt19937 rng(22222);
    for (int i = 0; i < 5; ++i) {
        CMatrix4x4 M = generate_random_cmatrix4x4(rng, 3.0);
        tests.push_back({M, "random_" + std::to_string(i)});
    }

    // Test with fixed-point CORDIC (full quantization)
    // Use larger tolerances because quantization error accumulates in all operations
    auto fixed_cordic = make_fixed_cordic();
    for (const auto& tc : tests) {
        validate_cqr4_fixed_case(tc, fixed_cordic, 0.2, 0.2, "[CQR4 full-fixed]", verbose);
    }

    std::cout << "Complex QR 4x4 full fixed-point tests passed\n";
}

