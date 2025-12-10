#include <cstdint>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <array>
#include <complex>
#include <random>

constexpr int N = 4;

// ---------------------------
// 1. Fixed-point class Fx18_14
// ---------------------------
struct Fx18_14 {
    // Q3.14: 18-bit signed, 14 fraction bits
    int32_t v;

    static constexpr int FRACTION_BITS = 14;
    static constexpr int WORD_BITS     = 18;
    static constexpr int32_t MIN_RAW   = -(1 << (WORD_BITS - 1));       // -2^17
    static constexpr int32_t MAX_RAW   =  (1 << (WORD_BITS - 1)) - 1;   //  2^17-1

    // ---- Constructors ----
    Fx18_14() : v(0) {}
    explicit Fx18_14(int32_t raw, bool raw_tag) : v(saturate(raw)) {
        (void)raw_tag;
    }
    explicit Fx18_14(double x) { v = fromDouble(x); }

    static Fx18_14 fromRaw(int32_t r) { return Fx18_14(r, true); }

    // ---- Conversions ----
    static int32_t fromDouble(double x) {
        double scaled = x * static_cast<double>(1 << FRACTION_BITS);
        int64_t raw   = static_cast<int64_t>(std::llround(scaled));
        return saturate(raw);
    }

    double toDouble() const {
        return static_cast<double>(v) / static_cast<double>(1 << FRACTION_BITS);
    }

    // ---- Constants ----
    static Fx18_14 zero() { return fromRaw(0); }
    static Fx18_14 one()  { return fromRaw(1 << FRACTION_BITS); }

    // ---- Saturation ----
    static int32_t saturate(int64_t raw) {
        if (raw > MAX_RAW) return MAX_RAW;
        if (raw < MIN_RAW) return MIN_RAW;
        return static_cast<int32_t>(raw);
    }

    // ---- Basic arithmetic ----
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
        int32_t raw = v >> n;    // arithmetic right shift in practice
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
// 2. Type definitions (double and fixed)
// ---------------------------
using Mat4d = std::array<std::array<double,  N>, N>;
using Mat4f = std::array<std::array<Fx18_14, N>, N>;

template<std::size_t K>
using Mat4xKd = std::array<std::array<double,  K>, N>;

template<std::size_t K>
using Mat4xKf = std::array<std::array<Fx18_14, K>, N>;

using Cpx = std::complex<double>;
using CMat4d = std::array<std::array<Cpx, N>, N>;

struct CFx {
    Fx18_14 r;
    Fx18_14 i;

    CFx() : r(), i() {}
    CFx(Fx18_14 rr, Fx18_14 ii) : r(rr), i(ii) {}
    explicit CFx(Cpx z) : r(z.real()), i(z.imag()) {}

    static CFx zero() { return CFx(Fx18_14::zero(), Fx18_14::zero()); }
    static CFx one()  { return CFx(Fx18_14::one(),  Fx18_14::zero()); }

    Cpx toDouble() const { return {r.toDouble(), i.toDouble()}; }

    CFx conj() const { return CFx(r, Fx18_14::fromRaw(-i.v)); }

    CFx operator+(const CFx& o) const { return CFx(r + o.r, i + o.i); }
    CFx operator-(const CFx& o) const { return CFx(r - o.r, i - o.i); }
    CFx operator-() const { return CFx(Fx18_14::fromRaw(-r.v), Fx18_14::fromRaw(-i.v)); }
    CFx operator*(const CFx& o) const {
        Fx18_14 ac = r * o.r;
        Fx18_14 bd = i * o.i;
        Fx18_14 ad = r * o.i;
        Fx18_14 bc = i * o.r;
        return CFx(ac - bd, ad + bc);
    }
};

using CMat4f = std::array<std::array<CFx, N>, N>;

// ---------------------------
// 3. Double Givens QR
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
// 5. Utilities: multiplication and error norm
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

// fixed-point matrix to double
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

// Simple matrix print (double)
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
// 6. Complex helpers (double & Fx18_14)
// ---------------------------

inline void computeGivensComplexDouble(Cpx a, Cpx b, Cpx& c, Cpx& s)
{
    double r = std::hypot(std::abs(a), std::abs(b));
    if (r == 0.0) {
        c = Cpx(1.0, 0.0);
        s = Cpx(0.0, 0.0);
        return;
    }
    c = a / r;
    s = b / r;
}

inline void applyGivensRowsComplex(CMat4d& A, int row1, int row2, int colStart,
                                   const Cpx& c, const Cpx& s)
{
    Cpx c_conj = std::conj(c);
    Cpx s_conj = std::conj(s);
    for (int j = colStart; j < N; ++j) {
        Cpx x = A[row1][j];
        Cpx y = A[row2][j];
        A[row1][j] = c_conj * x + s_conj * y;
        A[row2][j] = -s * x + c * y;
    }
}

void qr_givens_complex_double(CMat4d A, CMat4d B, CMat4d& R_out, CMat4d& Q_out)
{
    for (int col = 0; col < N; ++col) {
        for (int row = N - 1; row > col; --row) {
            Cpx a = A[col][col];
            Cpx b = A[row][col];
            if (std::abs(b) < 1e-15) continue;

            Cpx c, s;
            computeGivensComplexDouble(a, b, c, s);

            applyGivensRowsComplex(A, col, row, col, c, s);
            applyGivensRowsComplex(B, col, row,     0, c, s);
        }
    }
    R_out = A;

    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            Q_out[i][j] = std::conj(B[j][i]);  // Q = B^H
}

inline void computeGivensComplexFx(const CFx& a, const CFx& b, CFx& c, CFx& s)
{
    Cpx ad = a.toDouble();
    Cpx bd = b.toDouble();
    double r = std::hypot(std::abs(ad), std::abs(bd));
    if (r == 0.0) {
        c = CFx::one();
        s = CFx::zero();
        return;
    }
    c = CFx(ad / r);
    s = CFx(bd / r);
}

inline void applyGivensRowsComplexFx(CMat4f& A, int row1, int row2, int colStart,
                                     const CFx& c, const CFx& s)
{
    CFx c_conj = c.conj();
    CFx s_conj = s.conj();
    for (int j = colStart; j < N; ++j) {
        CFx x = A[row1][j];
        CFx y = A[row2][j];
        A[row1][j] = c_conj * x + s_conj * y;
        A[row2][j] = (CFx::zero() - s) * x + c * y;
    }
}

void qr_givens_complex_fx(CMat4f A, CMat4f B, CMat4f& R_out, CMat4f& Q_out)
{
    for (int col = 0; col < N; ++col) {
        for (int row = N - 1; row > col; --row) {
            CFx a = A[col][col];
            CFx b = A[row][col];
            if (b.r.v == 0 && b.i.v == 0) continue;

            CFx c, s;
            computeGivensComplexFx(a, b, c, s);

            applyGivensRowsComplexFx(A, col, row, col, c, s);
            applyGivensRowsComplexFx(B, col, row,     0, c, s);
        }
    }
    R_out = A;

    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            Q_out[i][j] = B[j][i].conj();  // Q = B^H
}

inline CMat4d fxToDouble(const CMat4f& A_fx)
{
    CMat4d A{};
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            A[i][j] = A_fx[i][j].toDouble();
    return A;
}

inline CMat4d matMulComplex(const CMat4d& A, const CMat4d& B)
{
    CMat4d C{};
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            Cpx sum = 0.0;
            for (int k = 0; k < N; ++k) {
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
    return C;
}

inline double frobNormDiffComplex(const CMat4d& X, const CMat4d& Y)
{
    double sum = 0.0;
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) {
            Cpx d = X[i][j] - Y[i][j];
            sum += std::norm(d);
        }
    return std::sqrt(sum);
}

template<std::size_t R, std::size_t C>
void printMatComplex(const std::array<std::array<Cpx, C>, R>& M, const char* title)
{
    std::cout << title << "\n";
    for (std::size_t i = 0; i < R; ++i) {
        std::cout << "  ";
        for (std::size_t j = 0; j < C; ++j) {
            std::cout << "(" << std::setw(9) << M[i][j].real()
                      << (M[i][j].imag() >= 0 ? "+" : "")
                      << std::setw(9) << M[i][j].imag() << "j)"
                      << (j + 1 == C ? "" : " ");
        }
        std::cout << "\n";
    }
}

inline CMat4d makeRandomComplexMatrix(double lo, double hi, uint32_t seed)
{
    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> dist(lo, hi);
    CMat4d A{};
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            A[i][j] = Cpx(dist(rng), dist(rng));
    return A;
}

// ---------------------------
// 7. Main: comparison + complex
// ---------------------------

int main()
{
    std::cout << std::fixed << std::setprecision(8);

    // ----- Complex version (random A) -----
    CMat4d AC = makeRandomComplexMatrix(-1.0, 1.0, /*seed=*/12345);

    // Print original A
    printMatComplex<4,4>(AC,       "A (complex double)");

    CMat4d BC{};
    for (int i = 0; i < N; ++i) BC[i][i] = Cpx(1.0, 0.0);

    CMat4d RC{}, QC{};
    qr_givens_complex_double(AC, BC, RC, QC);
    CMat4d AC_recon = matMulComplex(QC, RC);
    double err_c = frobNormDiffComplex(AC_recon, AC);

    printMatComplex<4,4>(QC,        "\nQ (complex double)");
    printMatComplex<4,4>(RC,        "R (complex double)");
    printMatComplex<4,4>(AC_recon,  "Q*R (complex double)");
    std::cout << "Complex double QR: ||Q*R - A||_F = " << err_c << "\n";

    // Fx18_14 complex
    CMat4f AC_fx{};
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            AC_fx[i][j] = CFx(AC[i][j]);

    CMat4f BC_fx{};
    for (int i = 0; i < N; ++i) BC_fx[i][i] = CFx::one();

    CMat4f RC_fx{}, QC_fx{};
    qr_givens_complex_fx(AC_fx, BC_fx, RC_fx, QC_fx);

    CMat4d QC_fx_d = fxToDouble(QC_fx);
    CMat4d RC_fx_d = fxToDouble(RC_fx);
    CMat4d AC_recon_fx = matMulComplex(QC_fx_d, RC_fx_d);
    double err_c_fx = frobNormDiffComplex(AC_recon_fx, AC);

    printMatComplex<4,4>(QC_fx_d,       "\nQ (complex Fx18_14 -> double)");
    printMatComplex<4,4>(RC_fx_d,       "R (complex Fx18_14 -> double)");
    printMatComplex<4,4>(AC_recon_fx,   "Q*R (complex Fx18_14 -> double)");
    std::cout << "Complex Fx18_14 QR: ||Q*R - A||_F = " << err_c_fx << "\n";

    return 0;
}