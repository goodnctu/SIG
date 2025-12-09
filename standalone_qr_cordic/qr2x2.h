/**
 * @file qr2x2.h
 * @brief Standalone QR Decomposition using CORDIC-based Givens rotations
 * 
 * This is a self-contained implementation supporting both real and complex
 * matrices. It uses the standalone CORDIC implementation for computing
 * Givens rotations.
 * 
 * Features:
 * - 2x2 and 4x4 real matrix QR decomposition
 * - 2x2 and 4x4 complex matrix QR decomposition
 * - Unitary Q matrix (Q^T*Q = I for real, Q^H*Q = I for complex)
 * - Upper triangular R matrix
 * 
 * Usage:
 *   Cordic cordic(config);
 *   Matrix2x2 A = {3.0, 5.0, 4.0, 2.0};
 *   auto result = qr_decompose_2x2(A, cordic);
 *   // result.Q is orthogonal, result.R is upper triangular
 *   // A = Q * R
 */

#ifndef STANDALONE_QR2X2_H_
#define STANDALONE_QR2X2_H_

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

/**
 * @brief QR decomposition of a 2x2 real matrix using CORDIC
 * @param A Input matrix
 * @param cordic CORDIC engine for computing Givens rotations
 * @return QR2x2Result with orthogonal Q and upper triangular R such that A = Q*R
 */
QR2x2Result qr_decompose_2x2(const Matrix2x2& A, const Cordic& cordic);

/**
 * @brief QR decomposition of a 4x4 real matrix using CORDIC
 * @param A Input matrix
 * @param cordic CORDIC engine for computing Givens rotations
 * @return QR4x4Result with orthogonal Q and upper triangular R such that A = Q*R
 */
QR4x4Result qr_decompose_4x4(const Matrix4x4& A, const Cordic& cordic);

/**
 * @brief QR decomposition of a 4x4 real matrix using STL (reference)
 * @param A Input matrix
 * @return QR4x4Result with orthogonal Q and upper triangular R such that A = Q*R
 */
QR4x4Result qr_decompose_4x4_stl(const Matrix4x4& A);

// ============================================================================
// Fixed-Point QR Decomposition Functions (Full Quantization)
// ============================================================================

/**
 * @brief Fully quantized QR decomposition of a 4x4 real matrix
 * @param A Input matrix
 * @param cordic CORDIC engine (provides quantizer config)
 * @return QR4x4Result with all operations quantized
 * @note This simulates hardware fixed-point behavior for all operations
 */
QR4x4Result qr_decompose_4x4_fixed(const Matrix4x4& A, const Cordic& cordic);

/**
 * @brief Fully quantized QR decomposition of a 4x4 complex matrix
 * @param A Input complex matrix
 * @param cordic CORDIC engine (provides quantizer config)
 * @return CQR4x4Result with all operations quantized
 */
CQR4x4Result cqr_decompose_4x4_fixed(const CMatrix4x4& A, const Cordic& cordic);

// ============================================================================
// Complex QR Decomposition Functions
// ============================================================================

/**
 * @brief QR decomposition of a 2x2 complex matrix using CORDIC
 * @param A Input complex matrix
 * @param cordic CORDIC engine for computing magnitudes
 * @return CQR2x2Result with unitary Q and upper triangular R such that A = Q*R
 */
CQR2x2Result cqr_decompose_2x2(const CMatrix2x2& A, const Cordic& cordic);

/**
 * @brief QR decomposition of a 4x4 complex matrix using CORDIC
 * @param A Input complex matrix
 * @param cordic CORDIC engine for computing magnitudes
 * @return CQR4x4Result with unitary Q and upper triangular R such that A = Q*R
 */
CQR4x4Result cqr_decompose_4x4(const CMatrix4x4& A, const Cordic& cordic);

/**
 * @brief QR decomposition of a 4x4 complex matrix using STL (reference)
 * @param A Input complex matrix
 * @return CQR4x4Result with unitary Q and upper triangular R such that A = Q*R
 */
CQR4x4Result cqr_decompose_4x4_stl(const CMatrix4x4& A);

// ============================================================================
// Test Functions
// ============================================================================

void run_qr2x2_tests(bool verbose = false);
void run_qr4x4_tests(bool verbose = false);
void run_cqr2x2_tests(bool verbose = false);
void run_cqr4x4_tests(bool verbose = false);

// Full fixed-point tests (all operations quantized)
void run_qr4x4_fixed_tests(bool verbose = false);
void run_cqr4x4_fixed_tests(bool verbose = false);

#endif  // STANDALONE_QR2X2_H_

