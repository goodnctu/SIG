// bench_regress.cpp
//
// Speed + bit-exactness harness for the SIG library hot paths.
// Every case prints its best-of-N time and a hash of the exact output bits, so two
// builds of the library (before / after a change) can be compared line by line:
// the hash column must be identical, only the time column may move.
//
// Build: the sources and flags of build_sig_cmd_mac, with this file in place of main.cpp.
// Usage: bench_regress [name-filter]        (dumps go to ./output_data/bench_regress)

#include "cordic.h"
#include "qr2x2.h"
#include "sig_itpp_cov.h"
#include "sig_vec.h"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <limits>
#include <random>
#include <string>
#include <vector>

namespace {

using cplx = std::complex<double>;

struct Hash {
    uint64_t h = 1469598103934665603ULL;
    void bytes(const void* p, size_t n) {
        const unsigned char* c = static_cast<const unsigned char*>(p);
        for (size_t i = 0; i < n; ++i) h = (h ^ c[i]) * 1099511628211ULL;
    }
    void add(double v) {
        if (std::isnan(v)) v = std::numeric_limits<double>::quiet_NaN();
        bytes(&v, sizeof v);
    }
    void add(const cplx& v) { add(v.real()); add(v.imag()); }
    void add(int v) { bytes(&v, sizeof v); }
    void add(bool v) { add(static_cast<int>(v)); }
    void add(unsigned v) { bytes(&v, sizeof v); }
    void add(uint64_t v) { bytes(&v, sizeof v); }
    template<class T> void add(const SIG::sa<T>& s) { for (int i = 0; i < s.v.size(); ++i) add(s.v[i].v); }
    template<class T> void add(const itpp::Mat<SIG::se<T>>& m) {
        for (int r = 0; r < m.rows(); ++r) for (int c = 0; c < m.cols(); ++c) add(m(r, c).v);
    }
    template<class T> void add(const SIG::sb<T>& s) { add(s.v); }
    template<class T> void add(const SIG::sc<T>& s) { for (int l = 0; l < s.v.size(); ++l) add(s.v[l]); }
    void file(const std::string& fn) {
        std::ifstream f(fn, std::ios::binary);
        std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        add(static_cast<uint64_t>(s.size()));
        bytes(s.data(), s.size());
    }
};

std::string g_filter;

// body(): the timed work.  digest(Hash&): hashes the result, not timed.
template<class Body, class Digest>
void run(const char* name, Body body, Digest digest, int reps = 5) {
    if (std::string(name).find(g_filter) == std::string::npos) return;
    double best = 1e300;
    for (int i = 0; i < reps; ++i) {
        auto t0 = std::chrono::steady_clock::now();
        body();
        auto t1 = std::chrono::steady_clock::now();
        best = std::min(best, std::chrono::duration<double, std::milli>(t1 - t0).count());
    }
    Hash h;
    digest(h);
    std::printf("%-26s %12.4f ms  %016llx\n", name, best, static_cast<unsigned long long>(h.h));
    std::fflush(stdout);
}

SIG::par_t par(const std::string& node, SIG::dim_t dim, SIG::fx_t fx, SIG::file_t file = SIG::fi_()) {
    SIG::par_t p = SIG::par_();
    p.name = SIG::name_("bench_regress", node);
    p.dim = dim;
    p.fx = fx;
    p.file = file;
    return p;
}

const SIG::fx_t kFx = SIG::fx_(true, SIG::Signed, 12, 6, SIG::Sat, SIG::Rnd);

std::vector<double> randoms(size_t n, double range, unsigned seed) {
    std::mt19937_64 rng(seed);
    std::uniform_real_distribution<double> d(-range, range);
    std::vector<double> v(n);
    for (auto& x : v) x = d(rng);
    return v;
}

std::vector<cplx> crandoms(size_t n, double range, unsigned seed) {
    auto r = randoms(2 * n, range, seed);
    std::vector<cplx> v(n);
    for (size_t i = 0; i < n; ++i) v[i] = {r[2 * i], r[2 * i + 1]};
    return v;
}

void scalar_cases() {
    const int n = 1000000;
    auto a = randoms(n, 40, 1), b = randoms(n, 40, 2);
    auto ca = crandoms(n, 40, 3), cb = crandoms(n, 40, 4);
    std::vector<double> out(n);
    std::vector<cplx> cout_(n);
    auto dig = [&](Hash& h) { for (double x : out) h.add(x); };
    auto cdig = [&](Hash& h) { for (auto& x : cout_) h.add(x); };

    SIG::sig_f x, y, z;
    x.set(par("x", SIG::dim_(), kFx)); y.set(par("y", SIG::dim_(), kFx)); z.set(par("z", SIG::dim_(), kFx));
    run("scalar_assign_f", [&] { for (int i = 0; i < n; ++i) { x = a[i]; out[i] = x.v.v; } }, dig);
    run("scalar_mul_f", [&] { for (int i = 0; i < n; ++i) { x = a[i]; y = b[i]; z.v = x.v * y.v; out[i] = z.v.v; } }, dig);
    run("scalar_accum_f", [&] { z = 0.0; for (int i = 0; i < n; ++i) { z.v += a[i]; out[i] = z.v.v; } }, dig);

    SIG::sig_c p, q, r;
    p.set(par("p", SIG::dim_(), kFx)); q.set(par("q", SIG::dim_(), kFx)); r.set(par("r", SIG::dim_(), kFx));
    run("scalar_assign_c", [&] { for (int i = 0; i < n; ++i) { p = ca[i]; cout_[i] = p.v.v; } }, cdig);
    run("scalar_mul_c", [&] { for (int i = 0; i < n; ++i) { p = ca[i]; q = cb[i]; r.v = p.v * q.v; cout_[i] = r.v.v; } }, cdig);

    SIG::sig_f w;
    w.set(par("w", SIG::dim_(), SIG::fx_(true, SIG::Signed, 8, 6, SIG::Wrap, SIG::Rnd)));
    run("scalar_wrap_f", [&] { for (int i = 0; i < n; ++i) { w = a[i]; out[i] = w.v.v; } }, dig);
    w.set(par("w", SIG::dim_(), SIG::fx_(true, SIG::Signed, 12, 6, SIG::Sat, SIG::Biased_Rnd)));
    run("scalar_biased_rnd_f", [&] { for (int i = 0; i < n; ++i) { w = a[i]; out[i] = w.v.v; } }, dig);

    SIG::sig_i k;
    k.set(par("k", SIG::dim_(), SIG::fx_(true, SIG::Signed, 6, 0)));
    run("scalar_assign_i", [&] { for (int i = 0; i < n; ++i) { k = static_cast<int>(a[i]); out[i] = k.v.v; } }, dig);
}

void vector_cases() {
    const int n = 4096, rep = 100;
    auto a = randoms(n, 40, 5);
    auto ca = crandoms(n, 40, 6), cb = crandoms(n, 1, 7);
    itpp::Vec<double> ia(n);
    itpp::Vec<cplx> ica(n);
    for (int i = 0; i < n; ++i) { ia[i] = a[i]; ica[i] = ca[i]; }

    SIG::sa_f x, y, z;
    x.set(par("x", SIG::dim_(n), kFx)); y.set(par("y", SIG::dim_(n), kFx)); z.set(par("z", SIG::dim_(n), kFx));
    SIG::sa_c p, q, r;
    p.set(par("p", SIG::dim_(n), kFx)); q.set(par("q", SIG::dim_(n), kFx)); r.set(par("r", SIG::dim_(n), kFx));

    run("sa_elem_assign_f", [&] { for (int k = 0; k < rep; ++k) for (int i = 0; i < n; ++i) x.v[i] = a[i]; }, [&](Hash& h) { h.add(x); });
    run("sa_elem_assign_c", [&] { for (int k = 0; k < rep; ++k) for (int i = 0; i < n; ++i) p.v[i] = ca[i]; }, [&](Hash& h) { h.add(p); });
    for (int i = 0; i < n; ++i) { y.v[i] = a[n - 1 - i]; q.v[i] = cb[i]; }
    run("sa_elem_mul_f", [&] { for (int k = 0; k < rep; ++k) for (int i = 0; i < n; ++i) z.v[i] = x.v[i] * y.v[i]; }, [&](Hash& h) { h.add(z); });
    run("sa_elem_mul_c", [&] { for (int k = 0; k < rep; ++k) for (int i = 0; i < n; ++i) r.v[i] = p.v[i] * q.v[i]; }, [&](Hash& h) { h.add(r); });

    run("sa_bulk_from_vec_f", [&] { for (int k = 0; k < rep; ++k) x = ia; }, [&](Hash& h) { h.add(x); });
    run("sa_bulk_from_vec_c", [&] { for (int k = 0; k < rep; ++k) p = ica; }, [&](Hash& h) { h.add(p); });
    run("sa_bulk_fill_f", [&] { for (int k = 0; k < rep; ++k) z = 1.2345 + k; }, [&](Hash& h) { h.add(z); });
    run("sa_bulk_fill_c", [&] { for (int k = 0; k < rep; ++k) r = cplx(1.2345 + k, -k); }, [&](Hash& h) { h.add(r); });

    itpp::Vec<SIG::se<double>> t;
    itpp::Vec<SIG::se<cplx>> tc;
    auto dt = [&](Hash& h) { for (int i = 0; i < t.size(); ++i) h.add(t[i].v); };
    auto dtc = [&](Hash& h) { for (int i = 0; i < tc.size(); ++i) h.add(tc[i].v); };
    run("sa_op_add_f", [&] { for (int k = 0; k < rep; ++k) t = x.v + y.v; }, dt);
    run("sa_op_mul_f", [&] { for (int k = 0; k < rep; ++k) t = x.v * y.v; }, dt);
    run("sa_op_div_f", [&] { for (int k = 0; k < rep; ++k) t = x.v / y.v; }, dt);
    run("sa_op_scale_f", [&] { for (int k = 0; k < rep; ++k) t = x.v * 1.75; }, dt);
    run("sa_op_add_c", [&] { for (int k = 0; k < rep; ++k) tc = p.v + q.v; }, dtc);
    run("sa_op_mul_c", [&] { for (int k = 0; k < rep; ++k) tc = p.v * q.v; }, dtc);
    run("sa_reset_c", [&] { for (int k = 0; k < rep; ++k) r.reset(); }, [&](Hash& h) { h.add(r); });

    const int len = 256, taps = 16;
    SIG::sa_c in, co, fo;
    in.set(par("in", SIG::dim_(len), kFx)); co.set(par("co", SIG::dim_(taps), kFx)); fo.set(par("fo", SIG::dim_(len), kFx));
    for (int i = 0; i < taps; ++i) co.v[i] = cb[i];
    run("fir_c", [&] {
        for (int k = 0; k < 50; ++k) {
            for (int i = 0; i < len; ++i) in.v[i] = ca[i + k];
            for (int i = 0; i < len; ++i) {
                cplx acc = 0;
                for (int j = 0; j < taps && i - j >= 0; ++j) acc += in.v[i - j].v * co.v[j].v;
                fo.v[i] = acc;
            }
        }
    }, [&](Hash& h) { h.add(fo); });
}

void matrix_cases() {
    const int R = 512, C = 512;
    auto ca = crandoms(R * C, 40, 8);
    itpp::Mat<cplx> im(R, C);
    itpp::Mat<double> fm(R, C);
    for (int r = 0; r < R; ++r) for (int c = 0; c < C; ++c) { im(r, c) = ca[r * C + c]; fm(r, c) = ca[r * C + c].real(); }
    SIG::sb_c m;
    SIG::sb_f f;
    m.set(par("m", SIG::dim_(R, C), kFx));
    f.set(par("f", SIG::dim_(R, C), kFx));
    run("sb_elem_assign_c", [&] { for (int c = 0; c < C; ++c) for (int r = 0; r < R; ++r) m.v(r, c) = im(r, c); }, [&](Hash& h) { h.add(m); });
    run("sb_bulk_from_mat_c", [&] { m = im; }, [&](Hash& h) { h.add(m); });
    run("sb_bulk_from_mat_f", [&] { f = fm; }, [&](Hash& h) { h.add(f); });
    itpp::Mat<SIG::se<double>> t;
    run("sb_op_scale_f", [&] { t = 1.5 * f.v; }, [&](Hash& h) { h.add(t); });
    run("sb_op_sub_f", [&] { t = f.v - f.v; }, [&](Hash& h) { h.add(t); });
    run("sb_bulk_fill_c", [&] { m = cplx(3.21, -1.23); }, [&](Hash& h) { h.add(m); });
    run("sb_reset_c", [&] { m.reset(); }, [&](Hash& h) { h.add(m); });
    {
        SIG::sb_c big;
        big.set(par("big", SIG::dim_(3000, 3000), kFx));
        run("sb_reset_large_c", [&] { big.reset(cplx(1, 2)); }, [&](Hash& h) { h.add(big.v(2999, 17).v); }, 3);
    }

    SIG::sc_c a, b;
    a.set(par("a", SIG::dim_(4, 4, 4096), kFx));
    b.set(par("b", SIG::dim_(4, 4, 4096), kFx));
    for (int l = 0; l < 4096; ++l) for (int r = 0; r < 4; ++r) for (int c = 0; c < 4; ++c) a.v(l)(r, c) = ca[l * 16 + r * 4 + c];
    run("sc_copy_nodump_c", [&] { for (int k = 0; k < 10; ++k) _to_sc(a, b, false); }, [&](Hash& h) { h.add(b); });
    run("sc_copy_quant_c", [&] { for (int k = 0; k < 10; ++k) _to_sc(a, b, true); }, [&](Hash& h) { h.add(b); });
    run("sc_bulk_fill_c", [&] { for (int k = 0; k < 10; ++k) b = cplx(3.21, k); }, [&](Hash& h) { h.add(b); });
}

void setup_cases() {
    run("sa_set_1M_c", [&] { SIG::sa_c s; s.set(par("s", SIG::dim_(1000000), kFx)); }, [](Hash&) {}, 3);
    run("sb_set_1kx1k_f", [&] { SIG::sb_f s; s.set(par("s", SIG::dim_(1000, 1000), kFx)); }, [](Hash&) {}, 3);
    run("sig_set_x1000", [&] { for (int i = 0; i < 1000; ++i) { SIG::sig_f s; s.set(par("s", SIG::dim_(), kFx)); } }, [](Hash&) {});
}

void quan_cordic_cases() {
    const int n = 500000;
    auto a = randoms(n, 20, 9), b = randoms(n, 20, 10);
    std::vector<double> out(2 * n);
    auto dig = [&](Hash& h) { for (double x : out) h.add(x); };
    QUAN quan;
    for (int s = 0; s < 3; ++s) for (int r = 0; r < 2; ++r) {
        QZ_OBJ qz = quan.set_qz(SIGNED, 3, 8, static_cast<Sat_type>(s), static_cast<Rnd_type>(r), true);
        std::string name = "quan_sat" + std::to_string(s) + "_rnd" + std::to_string(r);
        run(name.c_str(), [&] { for (int i = 0; i < n; ++i) out[i] = quan.quan(a[i], qz); }, dig);
    }
    const int m = 20000;
    auto cordic_run = [&](const char* name, const Cordic& c) {
        std::fill(out.begin(), out.end(), 0.0);
        run((std::string("cordic_vec_") + name).c_str(), [&] {
            for (int i = 0; i < m; ++i) {
                auto v = c.vectoring(a[i], b[i]);
                out[4 * i] = v.magnitude; out[4 * i + 1] = v.angle; out[4 * i + 2] = v.final_x; out[4 * i + 3] = v.final_y;
            }
        }, dig);
        run((std::string("cordic_rot_") + name).c_str(), [&] {
            for (int i = 0; i < m; ++i) {
                auto v = c.rotation(a[i], b[i], a[i] * 0.3);
                out[4 * i] = v.final_x; out[4 * i + 1] = v.final_y; out[4 * i + 2] = v.residual_angle; out[4 * i + 3] = 0;
            }
        }, dig);
    };
    CordicConfig cfg;
    cfg.iterations = 18; cfg.integer_bits = 8; cfg.fractional_bits = 12;
    cordic_run("fixed", Cordic(cfg));
    cfg.saturation = ::WRAP; cfg.integer_bits = 4; cordic_run("wrap", Cordic(cfg));
    cfg.saturation = ASYMSAT; cfg.rounding = TRUNC; cordic_run("trunc", Cordic(cfg));
    cfg.enable_fixed_point = false; cordic_run("float", Cordic(cfg));

    CordicConfig q;
    q.iterations = 20; q.integer_bits = 8; q.fractional_bits = 12;
    Cordic qc(q);
    std::vector<QR4x4Result> res(5000);
    std::vector<CQR4x4Result> cres(5000);
    run("qr4x4_fixed", [&] {
        for (size_t i = 0; i < res.size(); ++i) {
            Matrix4x4 A;
            for (int k = 0; k < 16; ++k) A(k / 4, k % 4) = a[i * 16 + k] * 0.25;
            res[i] = qr_decompose_4x4(A, qc);
        }
    }, [&](Hash& h) { for (auto& r : res) for (int k = 0; k < 16; ++k) { h.add(r.Q(k / 4, k % 4)); h.add(r.R(k / 4, k % 4)); } });
    run("cqr4x4_fixed", [&] {
        for (size_t i = 0; i < cres.size(); ++i) {
            CMatrix4x4 A;
            for (int k = 0; k < 16; ++k) A(k / 4, k % 4) = cplx(a[i * 16 + k], b[i * 16 + k]) * 0.25;
            cres[i] = cqr_decompose_4x4(A, qc);
        }
    }, [&](Hash& h) { for (auto& r : cres) for (int k = 0; k < 16; ++k) { h.add(r.Q(k / 4, k % 4)); h.add(r.R(k / 4, k % 4)); } });
}

void file_cases() {
    const std::string dir = "output_data/bench_regress/";
    const int n = 4000;    // below the 4096-sample auto-flush, so one flush per case
    auto a = randoms(n, 30, 11);
    auto ca = crandoms(n, 30, 12);
    auto wipe = [&](const std::string& f) { std::remove((dir + f).c_str()); };
    auto one = [&](const char* name, unsigned char fmt, const char* ext) {
        SIG::sig_f s;
        SIG::sig_c c;
        std::string f = std::string("f") + name, g = std::string("c") + name;
        s.set(par(f, SIG::dim_(), kFx, SIG::fi_(fmt, SIG::w0)));
        c.set(par(g, SIG::dim_(), kFx, SIG::fi_(fmt, SIG::w0)));
        auto body = [&] {
            wipe("sig_log.it");
            for (int i = 0; i < n; ++i) { s = a[i]; c = ca[i]; }
            s.flush();
            c.flush();
        };
        run(name, body, [&](Hash& h) {
            if (fmt == SIG::it) h.file(dir + "sig_log.it");
            else { h.file(dir + f + ext); h.file(dir + g + ext); }
        });
    };
    one("file_txt", SIG::fl, ".txt");
    one("file_hex", SIG::fx, ".hex");
    one("file_it", SIG::it, ".it");

    SIG::sa_f v;
    v.set(par("many", SIG::dim_(100), kFx, SIG::fi_(SIG::fl + SIG::fx, SIG::w1)));
    run("file_w1_100", [&] { for (int k = 0; k < 20; ++k) for (int i = 0; i < 100; ++i) v.v[i] = a[k * 100 + i]; v.flush(); },
        [&](Hash& h) { h.file(dir + "many_7.txt"); h.file(dir + "many_99.hex"); });
    SIG::sb_f w;
    w.set(par("mat", SIG::dim_(4, 6), kFx, SIG::fi_(SIG::fl, SIG::w0)));
    itpp::Mat<double> m(4, 6);
    for (int i = 0; i < 24; ++i) m(i / 6, i % 6) = a[i];
    run("file_sb_bulk_order", [&] { w = m; w.v = 2.5; w.flush(); }, [&](Hash& h) { h.file(dir + "mat.txt"); });
}

// Exactness sweep: all sign / overflow / rounding modes against awkward inputs.
void sweep_cases() {
    std::vector<double> v = randoms(3000, 1, 13);
    std::vector<double> in;
    const double inf = std::numeric_limits<double>::infinity();
    for (double s : {0.0, -0.0, inf, -inf, std::nan(""), 1e300, -1e300, 5e-324, -5e-324, 1e18, -1e18}) in.push_back(s);
    for (int e = -70; e <= 66; e += 1) for (double m : {1.0, 1.5, 0.75}) { in.push_back(std::ldexp(m, e)); in.push_back(-std::ldexp(m, e)); }
    for (int k = -600; k <= 600; ++k) {
        double t = k / 32.0;      // ties and exact grid points for the formats below
        in.push_back(t); in.push_back(std::nextafter(t, 1e9)); in.push_back(std::nextafter(t, -1e9));
    }
    for (int i = 0; i < 1000; ++i) { in.push_back(v[i]); in.push_back(v[1000 + i] * 20); in.push_back(v[2000 + i] * 1e6); }

    const int widths[][2] = {{1, 0}, {4, 4}, {8, 4}, {9, 4}, {16, -3}, {21, 12}, {32, 31}, {48, 20}, {53, 30}, {60, 40}, {63, 10}};
    for (int su = 0; su < 2; ++su) for (int o = 0; o < 2; ++o) for (int q = 0; q < 5; ++q) {
        std::string name = "sweep_s" + std::to_string(su) + "_o" + std::to_string(o) + "_q" + std::to_string(q);
        Hash acc;
        run(name.c_str(), [&] {
            Hash h;
            for (auto& w : widths) {
                auto fx = SIG::fx_(true, static_cast<SIG::su_t>(su), w[0], w[1], static_cast<SIG::msb_t>(o), static_cast<SIG::lsb_t>(q));
                SIG::sig_f s;
                SIG::sig_c c;
                s.set(par("s", SIG::dim_(), fx));
                c.set(par("c", SIG::dim_(), fx));
                const int n = static_cast<int>(in.size());
                for (int i = 0; i < n; ++i) { s = in[i]; h.add(s.v.v); c = cplx(in[i], in[n - 1 - i]); h.add(c.v.v); }
                SIG::sa_f a;
                SIG::sa_c ac;
                a.set(par("a", SIG::dim_(n), fx));
                ac.set(par("ac", SIG::dim_(n), fx));
                itpp::Vec<double> iv(n);
                itpp::Vec<cplx> icv(n);
                for (int i = 0; i < n; ++i) { iv[i] = in[i]; icv[i] = cplx(in[i], in[n - 1 - i]); }
                a = iv; ac = icv;
                h.add(a); h.add(ac);
                itpp::Vec<SIG::se<double>> t;
                t = a.v + a.v; for (int i = 0; i < n; ++i) h.add(t[i].v);
                t = a.v * a.v; for (int i = 0; i < n; ++i) h.add(t[i].v);
                t = 3.0 - a.v; for (int i = 0; i < n; ++i) h.add(t[i].v);
                if (w[0] <= 31) {
                    SIG::sig_i k;
                    k.set(par("k", SIG::dim_(), SIG::fx_(true, static_cast<SIG::su_t>(su), w[0], 0, static_cast<SIG::msb_t>(o), static_cast<SIG::lsb_t>(q))));
                    for (int i = -3000; i < 3000; i += 7) { k = i; h.add(k.v.v); }
                }
            }
            acc = h;
        }, [&](Hash& h) { h = acc; }, 1);
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    scalar_cases();
    vector_cases();
    matrix_cases();
    setup_cases();
    quan_cordic_cases();
    file_cases();
    sweep_cases();
    return 0;
}
