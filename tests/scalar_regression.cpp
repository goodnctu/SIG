// Build this same source against both revisions with compare_perf.sh --scalar.
#include "sig_list.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>

namespace {
using C = std::complex<double>;

void emit(double x) {
    if (std::fwrite(&x, sizeof x, 1, stdout) != 1) throw std::runtime_error("write failed");
}
void emit(C x) { emit(x.real()); emit(x.imag()); }

SIG::par_t config(SIG::dim_t dim = SIG::dim_()) {
    auto p = SIG::par_();
    p.name = SIG::name_("arithmetic", "intermediate_product");
    p.dim = dim;
    p.fx = SIG::fx_(true, SIG::Signed, 17, 13, SIG::Sat, SIG::Rnd);
    return p;
}

void edges() {
    SIG::sig_c out;
    SIG::sig_f real;
    auto p = config();
    out.set(p);
    real.set(p);
    for (auto mode : {SIG::Rnd, SIG::Trun, SIG::Trun_Zero, SIG::Rnd_Zero}) {
        for (auto ov : {SIG::Sat, SIG::Wrap, SIG::SymS}) {
            for (auto sign : {SIG::Signed, SIG::Unsigned}) {
                for (int bits : {2, 9, 18, 51, 52}) {
                    for (int fb : {-3, 0, 6, 13}) {
                        auto fx = SIG::fx_(true, sign, bits, fb, ov, mode);
                        out.par().fx = real.par().fx = fx;
                        out.apply_par();
                        real.apply_par();
                        const double end = std::ldexp(1., bits - (sign == SIG::Signed));
                        const double lo = sign == SIG::Signed ? -end : 0.;
                        for (double v : {lo-1, lo, lo+.5, -1.5, -.5, -0., 0., .5, end-1, end-.5, end}) {
                            for (double x : {v, std::nextafter(v, -INFINITY), std::nextafter(v, INFINITY)}) {
                                // Bundled IT++ does not implement overflowing SAT_SYM.
                                if (ov == SIG::SymS && (x < lo || x > end-1)) continue;
                                const double a = std::ldexp(x, -fb);
                                real = a;
                                out = C(a, -0.);
                                emit(real.v.v);
                                emit(out.v.v);
                                out = C(0., a);
                                emit(out.v.v);
                            }
                        }
                    }
                }
            }
        }
    }
}

// Exercise one file across both ways of pausing, a mode change and resumption.
// Use distinct values so missing or extra samples are visible in both dumps.
void toggles() {
    auto p = config(SIG::dim_(2, 3));
    p.file = SIG::fi_(SIG::flx, SIG::w0);
    SIG::sb_c m;
    m.set(p);
    itpp::cmat src(2, 3);
    for (int pass = 0; pass < 5; ++pass) {
        if (pass == 1) m.buf_push(false);
        if (pass == 2) m.buf_push(true);
        if (pass == 3 || pass == 4) {
            m.par().file = pass == 3 ? SIG::fi_() : p.file;
            m.par().fx.q = SIG::Trun;
            m.apply_par();
        }
        for (int i = 0; i < src.size(); ++i) src(i) = C(pass + .01*i, -.13*i);
        m = src;
        m.v(1, 0) += C(.0001, -.0001);
        for (int i = 0; i < src.size(); ++i) emit(m.v(i).v);
    }
    m.flush();
    m.reset(C(.01, -.01));
    emit(m.v(0).v);
    p.file = SIG::fi_();
    m.set(p);
    m = src;
    emit(m.v(0).v);
}

template<class Fn>
void measure(const std::string& name, int n, Fn fn) {
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    for (int i = 0; i < n; ++i) {
        fn(i);
        // Keep full stores observable even for a repeated reset of the same array.
        asm volatile("" ::: "memory");
    }
    const auto ns = std::chrono::duration<double, std::nano>(Clock::now() - start).count();
    std::printf("%s %.6f\n", name.c_str(), ns/n);
}

template<class S>
void container(const std::string& label, SIG::dim_t dims) {
    const auto p = config(dims);
    S s;
    s.set(p);
    auto each = [&](auto fn) {
        if constexpr (std::is_same_v<S, SIG::sc_c>) {
            for (int z = 0; z < s.size(); ++z) fn(s.v(z));
        } else fn(s.v);
    };
    measure(label+".set", 5000, [&](int) { s.set(p); });
    measure(label+".reset", 20000, [&](int) { s.reset(); });
    measure(label+".assign", 5000, [&](int i) {
        each([&](auto& v) {
            for (int k = 0; k < v.size(); ++k)
                v._data()[k] = C((i & 3) + k*.0001, -.137);
        });
    });
}

void bench() {
    const auto p = config();
    SIG::sig_f s;
    s.set(p);
    measure("sig.bind", 100000, [&](int) { SIG::_bind_sx(s, p.name, p.dim, p.fx, p.file); });
    measure("sig.set", 100000, [&](int) { s.set(p); });
    measure("sig.apply_par", 500000, [&](int) { s.apply_par(); });
    measure("sig.reset", 5000000, [&](int) { s.reset(); });
    measure("sig.assign", 3000000, [&](int i) { s = (i & 65535)*.0001; });
    SIG::sig_c c;
    auto f = p;
    c.set(f);
    auto time_assign = [&](const char* label) {
        measure(label, 2000000, [&](int i) { c = C((i & 65535)*.0001, -.176); });
    };
    time_assign("complex.rnd");
    f.file = SIG::fi_(SIG::flx, SIG::w0);
    c.set(f);
    c.buf_push(false);
    time_assign("complex.paused");
    c.par().file = SIG::fi_();
    c.apply_par();
    c.buf_push(true);
    time_assign("complex.disabled");
    c.set(p);
    c.par().fx.q = SIG::Trun;
    c.apply_par();
    time_assign("complex.trun");
    c.par().fx.o = SIG::SymS;
    c.apply_par();
    time_assign("complex.sym_trun");
    container<SIG::sa_c>("sa", SIG::dim_(1024));
    container<SIG::sb_c>("sb", SIG::dim_(32, 32));
    container<SIG::sc_c>("sc", SIG::dim_(4, 4, 64));
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && !std::strcmp(argv[1], "--bench")) bench();
    else { edges(); toggles(); }
    return std::fflush(stdout) != 0;
}
