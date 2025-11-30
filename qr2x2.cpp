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

Matrix2x2 multiply(const Matrix2x2& A, const Matrix2x2& B);
Matrix2x2 transpose(const Matrix2x2& M);
Matrix2x2 identity_matrix();
void print_matrix(const Matrix2x2& M);

struct TestCase {
    Matrix2x2 A;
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

void print_matrix(const Matrix2x2& M) {
    std::cout << "[[" << M.a00 << ", " << M.a01 << "], ["
              << M.a10 << ", " << M.a11 << "]]";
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

