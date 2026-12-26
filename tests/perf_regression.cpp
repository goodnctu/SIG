// Include the same benchmark-local CORDIC/QR classes from either checkout.
// This file must be compiled separately for each version (see compare_perf.sh).
#include <cstdio>
#include <cstdint>
#define main sig_demo_main
#include "main.cpp"
#undef main
#include <cstring>
#include <stdexcept>
void emit(double x) { std::fwrite(&x, sizeof x, 1, stdout); }
void containers() {
    auto p = SIG::par_();
    p.fx = SIG::fx_(true, SIG::Signed, 9, 4, SIG::Sat, SIG::Rnd);
    for (int extra : {0, 2}) {
        SIG::sc_c a, b;
        p.dim = SIG::dim_(3, 5, 7);
        a.set(p);
        p.dim = SIG::dim_(3 + extra, 5 + extra, 7);
        b.set(p);
        for (int l = 0; l < 7; ++l)
            for (int r = 0; r < 3; ++r)
                for (int c = 0; c < 5; ++c)
                    a.v(l)(r, c).v = Complex(10 * l + r + .1, c - 1.04);
        for (bool dump : {false, true}) {
            b.reset(Complex(1.5, 2.1));
            _to_sc(a, b, dump);
            for (int l = 0; l < 7; ++l)
                for (int r = 0; r < b.row(); ++r)
                    for (int c = 0; c < b.col(); ++c) {
                        auto &elem = b.v(l)(r, c);
                        emit(elem.v.real());
                        emit(elem.v.imag());
                        elem = Complex(100, -100);
                        if (elem.v != Complex(15.9375, -16.0))
                            throw std::runtime_error("lost destination binding");
                    }
        }
    }
    SIG::sb_c m;
    p.dim = SIG::dim_(7, 5);
    m.set(p);
    m.reset(Complex(-0.3, 4.2));
    for (int i = 0; i < m.v.size(); ++i) {
        auto &elem = m.v(i);
        emit(elem.v.real());
        emit(elem.v.imag());
        elem = Complex(-0.03125, 0.03125);
        emit(elem.v.real());
        emit(elem.v.imag());
    }
}

void bench() {
    std::mt19937 rng(713);
    std::uniform_real_distribution<double> random(-12, 12);
    std::vector<Complex> data(1000000);
    for (auto &v : data)
        v = {random(rng), random(rng)};
    auto fx = SIG::fx_(true, SIG::Signed, 17, 13, SIG::Sat, SIG::Rnd);
    auto real_ms =
        measure(data.size(), [&](size_t i) { do_not_optimize(SIG::op(data[i].real(), fx)); });
    auto complex_ms =
        measure(data.size(), [&](size_t i) { do_not_optimize_complex(SIG::op(data[i], fx)); });
    Cordic engine;
    auto cordic_ms = measure(200000, [&](size_t i) {
        auto v = engine.vectoring(data[i].real(), data[i].imag());
        do_not_optimize(v.magnitude + v.angle);
    });
    std::cout << "op_real " << real_ms << "\nop_complex " << complex_ms << "\npublic_vectoring "
              << cordic_ms << "\n";
    test_sc_to_sc_cov(false);
    run_complex_benchmarks();
    run_cordic_qr_benchmarks();
    run_benchmarks();
}

int main(int argc, char **argv) {
    if (argc == 2 && !std::strcmp(argv[1], "--bench")) {
        bench();
        return 0;
    }
    containers();
    std::mt19937 rng(18923);
    std::uniform_real_distribution<double> r(-20., 20.);
    for (int n : {1, 10, 13, 14, 18, 24}) {
        SigCordicEngine eng(n);
        SigQRProcessor qr(n);
        for (int j = 0; j < 9000; ++j) {
            double x = r(rng), y = r(rng);
            if (j % 3 == 0) {
                x *= 50;
                y *= 50;
            }
            if (j % 5 == 0) {
                x = 0;
            }
            if (j % 7 == 0) {
                y = 0;
            }
            auto v = eng.vectoring(x, y);
            auto t = eng.trig(j % 2 ? v.angle : r(rng));
            emit(v.magnitude);
            emit(v.angle);
            emit(t.sine);
            emit(t.cosine);
            if (j < 500) {
                auto q2 = qr.decompose({x, y, y, x});
                for (auto m : {q2.Q, q2.R})
                    for (double f : {m.a00, m.a01, m.a10, m.a11})
                        emit(f);
                Matrix4x4 a;
                for (auto &row : a.v)
                    for (auto &z : row)
                        z = r(rng);
                auto q = qr.decompose4(a);
                for (auto &m : {q.Q, q.R})
                    for (auto &row : m.v)
                        for (auto z : row)
                            emit(z);
            }
        }
    }
    for (int n : {1, 2, 8, 15, 16, 20, 23, 26, 30, 40})
        for (int fb : {0, 4, 9, 12, 14, 18, 22, 25})
            for (auto s : {SYMSAT, ASYMSAT, ::WRAP})
                for (auto q : {ROUND, TRUNC}) {
                    CordicConfig c;
                    c.iterations = n;
                    c.fractional_bits = fb;
                    c.saturation = s;
                    c.rounding = q;
                    Cordic engine(c);
                    for (int j = 0; j < 500; ++j) {
                        double x = r(rng), y = r(rng);
                        if (j % 3 == 0)
                            x = 0;
                        if (j % 5 == 0)
                            y = 0;
                        auto v = engine.vectoring(x, y);
                        auto t = engine.rotation(x, y, r(rng));
                        for (auto z : {v.magnitude, v.angle, v.final_x, v.final_y, t.final_x,
                                       t.final_y, t.residual_angle})
                            emit(z);
                    }
                }
    for (int fb : {-8, 0, 4, 12, 21})
        for (int tb : {4, 9, 17, 32})
            for (auto s : {SIG::Signed, SIG::Unsigned})
                for (auto o : {SIG::Sat, SIG::Wrap})
                    for (auto q :
                         {SIG::Rnd, SIG::Trun, SIG::Trun_Zero, SIG::Biased_Rnd, SIG::Rnd_Zero}) {
                        auto fx = SIG::fx_(true, s, tb, fb, o, q);
                        SIG::sig_fx<Complex> bound;
                        bound.set(fx);
                        for (int j = 0; j < 200; ++j) {
                            auto x = j < 100 ? std::ldexp((j - 50) * .5, -fb) : r(rng);
                            emit(SIG::op(x, fx));
                            auto y = SIG::op(Complex(x, -x), fx);
                            emit(y.real());
                            emit(y.imag());
                            Complex z(x, -x);
                            bound.run(z, z);
                            emit(z.real());
                            emit(z.imag());
                        }
                    }
    if (std::fflush(stdout) || std::ferror(stdout))
        return 1;
}
