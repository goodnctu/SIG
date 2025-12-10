#include <cstdint>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <array>

constexpr int N = 4;

// ---------------------------
// 1. Fixed-point 類別 Fx18_14
// ---------------------------
struct Fx18_14 {
    // Q3.14: 18-bit signed, 14 fraction bits
    int32_t v;

    static constexpr int FRACTION_BITS = 14;
    static constexpr int WORD_BITS     = 18;
    static constexpr int32_t MIN_RAW   = -(1 << (WORD_BITS - 1));       // -2^17
    static constexpr int32_t MAX_RAW   =  (1 << (WORD_BITS - 1)) - 1;   //  2^17-1

    // ---- 建構 ----
    Fx18_14() : v(0) {}
    explicit Fx18_14(int32_t raw, bool raw_tag) : v(saturate(raw)) {
        (void)raw_tag;
    }
    explicit Fx18_14(double x) { v = fromDouble(x); }

    static Fx18_14 fromRaw(int32_t r) { return Fx18_14(r, true); }

    // ---- 轉換 ----
    static int32_t fromDouble(double x) {
        double scaled = x * static_cast<double>(1 << FRACTION_BITS);
        int64_t raw   = static_cast<int64_t>(std::llround(scaled));
        return saturate(raw);
    }

    double toDouble() const {
        return static_cast<double>(v) / static_cast<double>(1 << FRACTION_BITS);
    }

    // ---- 常數 ----
    static Fx18_14 zero() { return fromRaw(0); }
    static Fx18_14 one()  { return fromRaw(1 << FRACTION_BITS); }

    // ---- 飽和 ----
    static int32_t saturate(int64_t raw) {
        if (raw > MAX_RAW) return MAX_RAW;
        if (raw < MIN_RAW) return MIN_RAW;
        return static_cast<int32_t>(raw);
    }

    // ---- 基本運算 ----
    Fx18_14 operator+(const Fx18_14 &o) const {
        int64_t raw = static_cast<int64_t>(v) + o.v;
        return fromRaw(saturate(raw));
    }

    Fx18_14 operator-(const Fx18_14 &o) const {
        int64_t raw = static_cast<int64_t>(v) - o.v;
        return fromRaw(saturate(raw));
    }

    Fx18_14 &operator+=(const Fx18_14 &o) { *this = *this + o; return *this; }
    Fx18_14 &operator-=(const Fx18_14 &o) { *this = *this - o; return *this; }

    Fx18_14 operator-() const {
        int64_t raw = -static_cast<int64_t>(v);
        return fromRaw(saturate(raw));
    }

    Fx18_14 operator*(const Fx18_14 &o) const {
        // (v * o.v) >> FRACTION_BITS，含四捨五入
        int64_t raw = static_cast<int64_t>(v) * static_cast<int64_t>(o.v);
        int64_t round = (raw >= 0 ? (1LL << (FRACTION_BITS - 1)) : -(1LL << (FRACTION_BITS - 1)));
        raw += round;
        raw >>= FRACTION_BITS;
        return fromRaw(saturate(raw));
    }

    Fx18_14 &operator*=(const Fx18_14 &o) { *this = *this * o; return *this; }

    // arithmetic shift right
    Fx18_14 shiftRight(int n) const {
        if (n <= 0) return *this;
        int32_t raw = v >> n;    // 實務上是算術右移
        return fromRaw(raw);
    }

    Fx18_14 shiftLeft(int n) const {
        if (n <= 0) return *this;
        int64_t raw = static_cast<int64_t>(v) << n;
        return fromRaw(saturate(raw));
    }

    bool operator>=(const Fx18_14 &o) const { return v >= o.v; }
    bool operator< (const Fx18_14 &o) const { return v <  o.v; }
};

std::ostream &operator<<(std::ostream &os, const Fx18_14 &x) {
    os << x.toDouble();
    return os;
}

// ---------------------------
// 2. 型別定義 (double 與 fixed)
// ---------------------------
using Mat4d = std::array<std::array<double,  N>, N>;
using Mat4f = std::array<std::array<Fx18_14, N>, N>;

template<std::size_t K>
using Mat4xKd = std::array<std::array<double,  K>, N>;

template<std::size_t K>
using Mat4xKf = std::array<std::array<Fx18_14, K>, N>;

// ---------------------------
// 3. Double 版 Givens QR
// ---------------------------

inline void computeGivensDouble(double a, double b, double &c, double &s)
{
    // Simple, stable normalization: c = a / r, s = b / r
    double r = std::hypot(a, b);
    if (r == 0.0) {
        c = 1.0;
        s = 0.0;
        return;
    }
    c = a / r;
    s = b / r;
}

inline void applyGivensRowsDouble(Mat4d &A, int row1, int row2, int colStart,
                                  double c, double s)
{
    for (int j = colStart; j < N; ++j) {
        double x = A[row1][j];
        double y = A[row2][j];
        A[row1][j] =  c * x + s * y;
        A[row2][j] = -s * x + c * y;
    }
}

template<std::size_t K>
inline void applyGivensRowsDouble(Mat4xKd<K> &B, int row1, int row2,
                                  double c, double s)
{
    for (std::size_t j = 0; j < K; ++j) {
        double x = B[row1][j];
        double y = B[row2][j];
        B[row1][j] =  c * x + s * y;
        B[row2][j] = -s * x + c * y;
    }
}

// Givens-based QR: A -> R, B -> C = Q^T B
template<std::size_t K>
void qr_givens_double(Mat4d A, Mat4xKd<K> B, Mat4d &R_out, Mat4xKd<K> &C_out)
{
    for (int col = 0; col < N; ++col) {
        for (int row = N - 1; row > col; --row) {
            double a = A[col][col];
            double b = A[row][col];
            if (std::abs(b) < 1e-15) continue;

            double c, s;
            computeGivensDouble(a, b, c, s);

            applyGivensRowsDouble(A, col, row, col, c, s);
            applyGivensRowsDouble(B, col, row,      c, s);
        }
    }
    R_out = A;
    C_out = B;
}

// ---------------------------
// 4. Fx18_14 + CORDIC Givens QR
// ---------------------------

constexpr int CORDIC_ITERS = 16;
static const Fx18_14 FX_K(0.60725293500888125617);  // CORDIC gain

// Givens for fixed-point: use magnitude-based normalization to reduce error.
// (We keep it simple here by using double for sqrt and then quantizing.)
void computeGivensCORDIC(const Fx18_14 &a,
                         const Fx18_14 &b,
                         Fx18_14 &c,
                         Fx18_14 &s)
{
    double ad = a.toDouble();
    double bd = b.toDouble();

    double r = std::hypot(ad, bd);
    if (r == 0.0) {
        c = Fx18_14::one();
        s = Fx18_14::zero();
        return;
    }

    c = Fx18_14(ad / r);
    s = Fx18_14(bd / r);
}

inline void applyGivensRowsFx(Mat4f &A, int row1, int row2, int colStart,
                              const Fx18_14 &c, const Fx18_14 &s)
{
    for (int j = colStart; j < N; ++j) {
        Fx18_14 x = A[row1][j];
        Fx18_14 y = A[row2][j];
        A[row1][j] =  c * x + s * y;
        A[row2][j] = (Fx18_14::zero() - s) * x + c * y;
    }
}

template<std::size_t K>
inline void applyGivensRowsFx(Mat4xKf<K> &B, int row1, int row2,
                              const Fx18_14 &c, const Fx18_14 &s)
{
    for (std::size_t j = 0; j < K; ++j) {
        Fx18_14 x = B[row1][j];
        Fx18_14 y = B[row2][j];
        B[row1][j] =  c * x + s * y;
        B[row2][j] = (Fx18_14::zero() - s) * x + c * y;
    }
}

// Givens + CORDIC for Fx18_14
template<std::size_t K>
void qr_givens_fx(Mat4f A, Mat4xKf<K> B, Mat4f &R_out, Mat4xKf<K> &C_out)
{
    for (int col = 0; col < N; ++col) {
        for (int row = N - 1; row > col; --row) {
            Fx18_14 a = A[col][col];
            Fx18_14 b = A[row][col];
            if (b.v == 0) continue;

            Fx18_14 c, s;
            computeGivensCORDIC(a, b, c, s);

            applyGivensRowsFx(A, col, row, col, c, s);
            applyGivensRowsFx(B, col, row,      c, s);
        }
    }
    R_out = A;
    C_out = B;
}

// ---------------------------
// 5. 共用工具：乘法與誤差 norm
// ---------------------------

template<int K>
Mat4xKd<K> matMulDouble(const Mat4d &A, const Mat4d &B)
{
    Mat4xKd<K> C{};
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < K; ++j) {
            double sum = 0.0;
            for (int k = 0; k < N; ++k) {
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
    return C;
}

template<int K>
double frobNormDiff(const Mat4xKd<K> &X, const Mat4xKd<K> &Y)
{
    double sum = 0.0;
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < K; ++j) {
            double d = X[i][j] - Y[i][j];
            sum += d * d;
        }
    }
    return std::sqrt(sum);
}

// fixed-point 矩陣轉 double
Mat4d fxToDouble(const Mat4f &A_fx)
{
    Mat4d A{};
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            A[i][j] = A_fx[i][j].toDouble();
    return A;
}

template<int K>
Mat4xKd<K> fxToDouble(const Mat4xKf<K> &B_fx)
{
    Mat4xKd<K> B{};
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < K; ++j)
            B[i][j] = B_fx[i][j].toDouble();
    return B;
}

// 簡單矩陣列印 (double)
template<std::size_t R, std::size_t C>
void printMat(const std::array<std::array<double, C>, R>& M, const char* title)
{
    std::cout << title << "\n";
    for (std::size_t i = 0; i < R; ++i) {
        std::cout << "  ";
        for (std::size_t j = 0; j < C; ++j) {
            std::cout << std::setw(10) << M[i][j] << (j + 1 == C ? "" : " ");
        }
        std::cout << "\n";
    }
}

// ---------------------------
// 6. 主程式：double vs Fx18_14 比較
// ---------------------------

int main()
{
    std::cout << std::fixed << std::setprecision(8);

    // 一個固定範例矩陣 A
    Mat4d A {{
        {{ 0.5,  0.2, -0.3,  0.7 }},
        {{-0.1,  0.9,  0.4, -0.5 }},
        {{ 0.3, -0.6,  0.8,  0.1 }},
        {{ 0.7,  0.1,  0.2,  0.9 }}
    }};

    constexpr int K = 4;

    // B = I (4x4)
    Mat4xKd<K> B{};
    for (int i = 0; i < N; ++i) B[i][i] = 1.0;

    // --- double 版 QR ---
    Mat4d R_d{};
    Mat4xKd<K> C_d{};
    qr_givens_double(A, B, R_d, C_d);

    // Q_d = C_d^T
    Mat4d Q_d{};
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            Q_d[i][j] = C_d[j][i];

    // Q_d * R_d
    Mat4xKd<N> A_recon_d = matMulDouble<N>(Q_d, R_d);

    // 把 A 也當成 4xK double 矩陣
    Mat4xKd<N> A_as4xK{};
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            A_as4xK[i][j] = A[i][j];

    double err_double = frobNormDiff<N>(A_as4xK, A_recon_d);

    // 列印 double 結果
    printMat<4,4>(A,        "A (double)");
    printMat<4,4>(Q_d,      "Q (double)");
    printMat<4,4>(R_d,      "R (double)");
    printMat<4,4>(A_recon_d,"Q*R (double)");
    std::cout << "\n";

    // --- Fx18_14 + CORDIC 版 QR ---
    Mat4f A_fx{};
    Mat4xKf<K> B_fx{};

    // double -> Fx18_14
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            A_fx[i][j] = Fx18_14(A[i][j]);
        }
        for (int j = 0; j < K; ++j) {
            double val = B[i][j];
            B_fx[i][j] = Fx18_14(val);
        }
    }

    Mat4f R_fx{};
    Mat4xKf<K> C_fx{};
    qr_givens_fx<K>(A_fx, B_fx, R_fx, C_fx);

    // Q_fx = C_fx^T (再轉 double)
    Mat4d Q_fx_d{};
    Mat4d R_fx_d = fxToDouble(R_fx);

    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            Q_fx_d[i][j] = C_fx[j][i].toDouble();

    Mat4xKd<N> A_recon_fx = matMulDouble<N>(Q_fx_d, R_fx_d);

    double err_fx = frobNormDiff<N>(A_as4xK, A_recon_fx);

    // 列印 fixed 結果 (轉回 double 顯示)
    printMat<4,4>(Q_fx_d,      "Q (Fx18_14 -> double)");
    printMat<4,4>(R_fx_d,      "R (Fx18_14 -> double)");
    printMat<4,4>(A_recon_fx,  "Q*R (Fx18_14 -> double)");

    std::cout << "Double QR:   ||Q*R - A||_F = " << err_double << "\n";
    std::cout << "Fx18_14 QR:  ||Q*R - A||_F = " << err_fx << "\n";

    return 0;
}