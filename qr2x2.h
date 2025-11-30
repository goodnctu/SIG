#ifndef SIG_QR2X2_H_
#define SIG_QR2X2_H_

#include "cordic.h"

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

QR2x2Result qr_decompose_2x2(const Matrix2x2& A, const Cordic& cordic);
QR4x4Result qr_decompose_4x4(const Matrix4x4& A, const Cordic& cordic);
QR4x4Result qr_decompose_4x4_stl(const Matrix4x4& A);

void run_qr2x2_tests(bool verbose = false);
void run_qr4x4_tests(bool verbose = false);

#endif  // SIG_QR2X2_H_

