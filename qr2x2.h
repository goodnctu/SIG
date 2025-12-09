#ifndef SIG_QR2X2_H_
#define SIG_QR2X2_H_

#include "cordic.h"

#include <complex>

// ============================================================================
// Real Matrix Types
// ============================================================================

struct Matrix2x2 {
    double a00;
    double a01;
    double a10;
    double a11;
};

struct QR2x2Result {
    Matrix2x2 Q;
    Matrix2x2 R;
};

struct Matrix4x4 {
    double v[4][4]{};
    double& operator()(int r, int c) { return v[r][c]; }
    double operator()(int r, int c) const { return v[r][c]; }
};

struct QR4x4Result {
    Matrix4x4 Q;
    Matrix4x4 R;
};

// ============================================================================
// Complex Matrix Types
// ============================================================================

using Complex = std::complex<double>;

struct CMatrix2x2 {
    Complex a00;
    Complex a01;
    Complex a10;
    Complex a11;
};

struct CQR2x2Result {
    CMatrix2x2 Q;  // Unitary matrix (Q^H * Q = I)
    CMatrix2x2 R;  // Upper triangular
};

struct CMatrix4x4 {
    Complex v[4][4]{};
    Complex& operator()(int r, int c) { return v[r][c]; }
    Complex operator()(int r, int c) const { return v[r][c]; }
};

struct CQR4x4Result {
    CMatrix4x4 Q;  // Unitary matrix (Q^H * Q = I)
    CMatrix4x4 R;  // Upper triangular
};

// ============================================================================
// Real QR Decomposition Functions
// ============================================================================

QR2x2Result qr_decompose_2x2(const Matrix2x2& A, const Cordic& cordic);
QR4x4Result qr_decompose_4x4(const Matrix4x4& A, const Cordic& cordic);
QR4x4Result qr_decompose_4x4_stl(const Matrix4x4& A);

// ============================================================================
// Complex QR Decomposition Functions
// ============================================================================

// Complex 2x2 QR decomposition using CORDIC for magnitude computation
CQR2x2Result cqr_decompose_2x2(const CMatrix2x2& A, const Cordic& cordic);

// Complex 4x4 QR decomposition using CORDIC
CQR4x4Result cqr_decompose_4x4(const CMatrix4x4& A, const Cordic& cordic);

// Complex 4x4 QR decomposition using STL (reference implementation)
CQR4x4Result cqr_decompose_4x4_stl(const CMatrix4x4& A);

// ============================================================================
// Test Functions
// ============================================================================

void run_qr2x2_tests(bool verbose = false);
void run_qr4x4_tests(bool verbose = false);
void run_cqr2x2_tests(bool verbose = false);
void run_cqr4x4_tests(bool verbose = false);

#endif  // SIG_QR2X2_H_
