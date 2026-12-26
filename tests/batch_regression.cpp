// Build the same driver against the original library and the working tree.
#include "sig_itpp_cov.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <limits>
#include <random>
#include <stdexcept>

namespace {
using C = std::complex<double>;
std::mt19937 gen(37419);
std::uniform_real_distribution<double> pick(-11.0, 11.0);
C sample() { return {pick(gen), pick(gen)}; }

void emit(double x) {
    if (std::fwrite(&x, sizeof(x), 1, stdout) != 1) throw std::runtime_error("write failed");
}
void emit(C x) { emit(x.real()); emit(x.imag()); }

template<class Storage>
void values(const Storage& data) {
    for (int i = 0; i < data.size(); ++i) emit(data._data()[i].v);
}

SIG::par_t config(SIG::dim_t dims) {
    auto p = SIG::par_();
    p.name = SIG::name_("batch", "result");
    p.dim = dims;
    p.fx = SIG::fx_(true, SIG::Signed, 9, 4, SIG::Sat, SIG::Rnd);
    return p;
}

void check_elements() {
    SIG::sig_c a, b, out;
    auto p = config(SIG::dim_());
    a.set(p);
    b.set(p);
    out.set(p);
    for (int bits : {1, 2, 9, 17, 32, 50, 51, 52, 63}) {
        for (int fb : {-6, 0, 4, 12, 31}) {
            for (auto sign : {SIG::Signed, SIG::Unsigned}) {
                for (auto* v : {&a, &b, &out}) {
                    v->par().fx = SIG::fx_(true, sign, bits, fb, SIG::Sat, SIG::Rnd);
                    v->apply_par();
                }
                for (int i = -48; i < 256; ++i) {
                    double x = std::ldexp(i + .5, -fb);
                    a = i < 64 ? C(x, std::nextafter(x, -INFINITY)) : sample();
                    b = sample();
                    emit(a.v.v);
                    emit(b.v.v);
                    out.v = a.v + b.v;
                    emit(out.v.v);
                    out.v = a.v - b.v;
                    emit(out.v.v);
                    out.v = a.v * b.v;
                    emit(out.v.v);
                    out.v += a.v;
                    out.v -= b.v;
                    out.v *= a.v;
                    out.v /= C(1.5, -0.25);
                    emit(out.v.v);
                }
                a = C(std::numeric_limits<double>::max(), -INFINITY);
                emit(a.v.v);
                a = C(-0.0, std::numeric_limits<double>::quiet_NaN());
                emit(a.v.v);
            }
        }
    }
}

void check_batch() {
    for (int n : {1, 3, 8, 17, 257}) {
        SIG::sa_c a, b;
        a.set(config(SIG::dim_(n)));
        b.set(config(SIG::dim_(n)));
        itpp::cvec v(n);
        for (int i = 0; i < n; ++i) v[i] = sample();
        b = v;
        for (auto mode : {SIG::Rnd, SIG::Trun, SIG::Trun_Zero, SIG::Rnd_Zero}) {
            a.par().fx.q = mode;
            a.apply_par();
            a = v;
            values(a.v);
            values(a.v + b.v);
            values(a.v - b.v);
            values(a.v * b.v);
        }
        a.par().fx.en = false;
        a.apply_par();
        a = v;
        values(a.v);
        a.v[n / 2].set(b.op()[0]);
        a = v;
        values(a.v);
        values(a.v + b.v);
    }

    for (int rows : {1, 3, 4, 5, 8, 15, 32}) {
        for (int k : {1, 2, 7, 16}) {
            SIG::sb_c a, b;
            a.set(config(SIG::dim_(rows, k)));
            b.set(config(SIG::dim_(k, 13)));
            itpp::cmat input(rows, k);
            for (int i = 0; i < input.size(); ++i) input(i) = sample();
            a = input;
            for (int i = 0; i < b.v.size(); ++i) b.v(i).v = sample();
            values(a.v);
            values(a.v * b.v);
            values(a.v - a.v);
            a.v(0, 0).set(b.op()[0]);
            b.par().fx = SIG::fx_(true, SIG::Unsigned, 7, 2);
            b.apply_par();
            a = input;
            values(a.v);
            a.par().fx.o = SIG::Wrap;
            a.apply_par();
            a = input;
            values(a.v);
            SIG::sb_f real;
            real.set(config(SIG::dim_(rows, k)));
            itpp::mat src(rows, k);
            for (int i = 0; i < src.size(); ++i) src(i) = pick(gen);
            real = src;
            values(real.v);
        }
    }
}

void check_products() {
    for (int rows : {2, 8, 9, 18, 64}) {
        SIG::sb_c a, b;
        a.set(config(SIG::dim_(rows, rows)));
        b.set(config(SIG::dim_(rows, rows)));
        for (int i = 0; i < a.v.size(); ++i) {
            a.v(i).v = sample();
            b.v(i).v = sample();
        }
        values(a.v * b.v);
        // Check both the exact fixed-point path and a raw outlier.
        for (int i = 0; i < a.v.size(); ++i) {
            a.v(i) = a.v(i).v;
            b.v(i) = b.v(i).v;
        }
        values(a.v * b.v);
        a.v(0).v = C(0x1p500, -0.0);
        values(a.v * b.v);
    }
}

void check_files() {
    auto p = config(SIG::dim_(3, 7));
    p.file = SIG::fi_(SIG::flx, SIG::w0);
    SIG::sb_c m;
    m.set(p);
    itpp::cmat in(3, 7);
    for (int i = 0; i < in.size(); ++i) in(i) = sample();
    m = in;
    m.buf_push(false);
    m = in;
    m.buf_push(true);
    m.v(1, 4) += C(.625, -.125);
    m.flush();
    values(m.v);
}

volatile double sink;
template<class Fn>
void measure(const char* name, int repeat, Fn fn) {
    using clock = std::chrono::steady_clock;
    auto start = clock::now();
    for (int i = 0; i < repeat; ++i) sink = fn(i);
    auto ms = std::chrono::duration<double, std::milli>(clock::now() - start).count();
    std::printf("%s %.6f\n", name, ms);
}

void bench() {
    constexpr int n = 64;
    SIG::sb_c a, b;
    a.set(config(SIG::dim_(n, n)));
    b.set(config(SIG::dim_(n, n)));
    itpp::cmat input(n, n);
    for (int i = 0; i < input.size(); ++i) input(i) = sample();
    b = input;
    measure("cmat_to_sb", 2000, [&](int i) {
        input(i).real(i * .001);
        a = input;
        return a.v(i).v.real();
    });
    measure("matrix_sub", 2000, [&](int i) {
        a.v(i) = C(i * .001, -.3);
        return (a.v - b.v)(i).v.real();
    });
    measure("matrix_product", 100, [&](int i) {
        a.v(i) = C(i * .01, -.3);
        return (a.v * b.v)(i).v.real();
    });
    SIG::sa_c x, y;
    x.set(config(SIG::dim_(1024)));
    y.set(config(SIG::dim_(1024)));
    itpp::cvec v(1024);
    for (int i = 0; i < v.size(); ++i) v[i] = sample();
    y = v;
    measure("cvec_to_sa", 8000, [&](int i) {
        v[i % 1024].imag(i * .001);
        x = v;
        return x.v[i % 1024].v.imag();
    });
    measure("vector_add", 8000, [&](int i) {
        x.v[i % 1024] = C(i * .001, -.3);
        return (x.v + y.v)[i % 1024].v.real();
    });
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && !std::strcmp(argv[1], "--bench")) {
        bench();
    } else {
        check_elements();
        check_batch();
        check_products();
        check_files();
    }
    return std::fflush(stdout) != 0;
}
