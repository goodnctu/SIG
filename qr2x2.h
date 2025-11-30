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

QR2x2Result qr_decompose_2x2(const Matrix2x2& A, const Cordic& cordic);

void run_qr2x2_tests(bool verbose = false);

#endif  // SIG_QR2X2_H_

