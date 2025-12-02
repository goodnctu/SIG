#include "sig_list.h"
#include "nlohmann/json.hpp"
#include <itpp/itbase.h>
#include <chrono>
#include <random>
using namespace std;
using namespace SIG;

#define show(x) cout << #x << " = " << (x) << endl

void sig_test_size(){
    show(sizeof(complex<double>));
    show(sizeof(par_t));
    show(sizeof(sig_op<complex<double>>));
    show(sizeof(sig_file<complex<double>>));
    // sig_fx, se, sig, sa, sb, sc
    show(sizeof(sig_fx<complex<double>>));
    show(sizeof(se<complex<double>>));
    show(sizeof(sig<complex<double>>));
    show(sizeof(sa<complex<double>>));
    show(sizeof(sb<complex<double>>));
    show(sizeof(sc<complex<double>>));
}

void sig_test_op()
{
    sig<complex<double>> s;
    sa<complex<double>> a;
    sb<complex<double>> b;
    sc<complex<double>> c;
    sa<double> af1, af2, aout;
    sb<double> bf1, bf2, bout;

    bind_sx(s, "my", dim_(), fx_(true, Signed, 9, 4, Sat, Rnd), fi_(ff_all,w0));
    bind_sx(a, "my", dim_(2), fx_(true, Signed, 9, 4, Sat, Rnd), fi_(ff_all,w1));
    bind_sx(b, "my", dim_(2,3), fx_(true, Signed, 9, 4, Sat, Rnd), fi_(ff_all,w2));
    bind_sx(c, "my", dim_(3,4,1), fx_(true, Signed, 9, 4, Sat, Rnd), fi_(ff_all,w3));
    bind_sx(af1,"my",dim_(2),fx_(true,Signed,9,4,Sat,Rnd),fi_(ff_all,w0));
    bind_sx(af2,"my",dim_(2),fx_(true,Signed,9,4,Sat,Rnd),fi_(ff_all,w1));
    bind_sx(aout,"my",dim_(2),fx_(true,Signed,9,4,Sat,Rnd),fi_(ff_all,w2));
    bind_sx(bf1, "my", dim_(2,2), fx_(true, Signed, 9, 4, Sat, Rnd), fi_(ff_all, w2));
    bind_sx(bf2, "my", dim_(2,2), fx_(true, Signed, 9, 4, Sat, Rnd), fi_(ff_all, w2));
    s = complex<double>(5.0, 3.1);
    a.v = complex<double>(2.33, 3.31212);
    af1.v = 3.3333;
    af2.v = 2.512;
    af2.v = 1.0;

    show(s.v);
    show(af1.v);
    show(af2.v);

    show(aout.v = af1.v * af2.v);
    show(aout.v = af1.v / af2.v);
    show(aout.v = af1.v + af2.v);
    show(aout.v = af1.v - af2.v);

    show(aout.v = 100 + af2.v);
    show(aout.v = 100 - af2.v);
    show(aout.v = 100 * af2.v);
    show(aout.v = 100 / af2.v);

    for (int r = 0; r < bf1.row(); ++r) {
        for (int c = 0; c < bf1.col(); ++c) {
            bf1.v(r,c) = af1.v[r].v;   // sa<double> 的元素在 se<double>::v 裡
            bf2.v(r,c) = af2.v[r].v;
        }
    }
    show(bf1.v);
    show(bf2.v);    // Commented out due to operator ambiguity
    // show(bout.v = bf1.v + bf2.v);
    // show(bout.v = bf1.v - bf2.v);
    // show(bout.v = bf1.v * bf2.v);
    // show(bout.v = bf1.v / bf2.v);

    // Commented out - df1, df2, dout not declared
    // df1.v = af1.v;
    // df2.v = af2.v;
    // show(df1.v);
    // show(df2.v);
    // show(dout.v = df1.v + df2.v);
    // show(dout.v = df1.v - df2.v);
    // show(dout.v = df1.v * df2.v);
    // show(dout.v = df1.v / df2.v);

    show(a.v); // Changed v() to v
    show(b.v);
    show(c.v);
    // show(d.v); // d was not declared
}

void sig_test_list()
{
    sig<double> s;
    sa<double> v;
    sb<double> w;
    sig_list s_l;

    s_l.add(sl_iot::in, bind_sx(s,"my",dim_(),fx_(true,Signed,9,4,Sat,Rnd),fi_(ff_all,w0)));
    s_l.add(sl_iot::out, bind_sx(v,"my",dim_(2),fx_(true,Signed,9,4,Sat,Rnd),fi_(ff_all,w1)));
    s_l.add(sl_iot::iv, bind_sx(w,"my",dim_(3,3),fx_(true,Signed,4,0,Sat,Trun_Zero),fi_(ff_all,w2)));

    s = 2.3; v.v = 1.5; w.v = 2.3;
    // disp(s); disp(v); disp(w); // Commented out - disp not defined
    s_l.drop();
    // disp(s); disp(v); disp(w);
    s_l.reset();
    // disp(s); disp(v); disp(w);

    /* behavior of modified drop() */
    SIG::sig_f q;
    SIG::sig_list s_l2;
    s_l2.add(sl_iot::iv, bind_sx(q,"my",dim_(),fx_(),fi_(ff_off,w0)));

    for(int kk=1; kk<2010; kk++){
        q.v = kk;
        s_l2.drop();
        q.v = 3.75;
        q.v = 4.65;
    }
}

void sig_test_json()
{
    nlohmann::json j;
    sig<complex<double>> s;
    bind_sx(s,"my",dim_(),fx_(true,Signed,9,4,Sat,Rnd),fi_(ff_all,w0));

    j = s.par();
    cout << j.dump(4) << endl;

    par_t pars; j.get_to(pars);
    cout << pars.fx.fb << endl;
}

void sig_file_test()
{
    SIG::sig_i s_i;
    SIG::sig_b s_b;
    SIG::sig_f s_f;
    SIG::sig_c s_c;
    SIG::sig_ui s_ui;
    SIG::sig_ui64 s_ui64;

    bind_sx(s_i,"my",dim_(),fx_(true,Signed,10,0,Sat,Rnd),fi_(ff_all,w0));
    bind_sx(s_b,"my",dim_(),fx_(true,Signed,32,31,Sat,Rnd),fi_(ff_all,w0));
    bind_sx(s_f,"my",dim_(),fx_(true,Signed,32,31,Sat,Rnd),fi_(ff_all,w0));
    bind_sx(s_c,"my",dim_(),fx_(true,Signed,8,2,Sat,Rnd),fi_(ff_all,w0));
    bind_sx(s_ui,"my",dim_(),fx_(true,Unsigned,9,4,Sat,Rnd),fi_(ff_all,w0));
    bind_sx(s_ui64,"my",dim_(),fx_(true,Unsigned,60,0,Sat,Rnd),fi_(ff_all,w0));
}

void sig_test_hd(){
    sig<complex<double>> s;
    sa<double> vec;
    sb<double> mat;

    bind_sx(s,   "mod", dim_(),     fx_(true,Signed,9,2,Sat,Rnd), fi_(ff_all,w0));
    bind_sx(vec, "mod", dim_(2),    fx_(true,Signed,9,2,Sat,Rnd), fi_(ff_all,w1));
    bind_sx(mat, "mod", dim_(2, 3), fx_(true,Signed,9,2,Sat,Rnd), fi_(ff_all,w2));

    s = {5.0, 3.1};
    vec.v[0] = 3.3;
    mat.v(0,1) = 2.0;

    show(s.v);     // se<complex>：透過 macro 顯示
    show(vec.v);   // sa<double>
    show(mat.v);   // sb<double>

}

void sig_perf(){
    std::cout << "Running SIG performance tests" << std::endl;
    using clock = std::chrono::steady_clock;
    using Complex = std::complex<double>;
    int N = 20000000;

    sa<Complex> sig_vec;
    bind_sx(sig_vec, "bench", dim_(N), fx_(true, Signed, 9, 4, Sat, Rnd), fi_(ff_off, w0));

    std::vector<Complex> std_vec(N);

    // 改成給 random
    std::mt19937 rng(42); // 固定 seed 方便 repeat
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    // 先產生 random 再 assign，避免把產生 random 的時間算進去
    std::vector<Complex> temp_rand(N);
    for (int i = 0; i < N; ++i) temp_rand[i] = Complex{dist(rng), dist(rng)};

    auto t0 = clock::now();
    for (int i = 0; i < N; ++i) sig_vec.v[i] = temp_rand[i];
    auto t1 = clock::now();

    auto t2 = clock::now();
    for (int i = 0; i < N; ++i) std_vec[i] = temp_rand[i];
    auto t3 = clock::now();

    auto t4 = clock::now(); sig_vec.reset(); auto t5 = clock::now();
    auto t6 = clock::now(); std::fill(std_vec.begin(), std_vec.end(), Complex{0.0, 0.0}); auto t7 = clock::now();

    std::cout << "sig assign: " << std::chrono::duration<double, std::milli>(t1 - t0).count() << " ms\n";
    std::cout << "std assign: " << std::chrono::duration<double, std::milli>(t3 - t2).count() << " ms\n";
    std::cout << "sig reset:  " << std::chrono::duration<double, std::milli>(t5 - t4).count() << " ms\n";
    std::cout << "std reset:  " << std::chrono::duration<double, std::milli>(t7 - t6).count() << " ms\n";

    // add similar test for sa 
    sa<Complex> sig_sa;
    bind_sx(sig_sa, "bench", dim_(N), fx_(true, Signed, 9, 4, Sat, Rnd), fi_(ff_off, w0));
    std::vector<Complex> std_sa(N);
    auto t8 = clock::now();
    for (int i = 0; i < N; ++i) sig_sa.v[i] = temp_rand[i];
    auto t9 = clock::now();

    auto t10 = clock::now();
    for (int i = 0; i < N; ++i) std_sa[i] = temp_rand[i];
    auto t11 = clock::now();

    auto t12 = clock::now();
    sig_sa.reset();
    auto t13 = clock::now();

    auto t14 = clock::now();
    std::fill(std_sa.begin(), std_sa.end(), Complex{0.0, 0.0});
    auto t15 = clock::now();

    std::cout << "sig_sa assign: " << std::chrono::duration<double, std::milli>(t9 - t8).count() << " ms\n";
    std::cout << "std_sa assign: " << std::chrono::duration<double, std::milli>(t11 - t10).count() << " ms\n";
    std::cout << "sig_sa reset:  " << std::chrono::duration<double, std::milli>(t13 - t12).count() << " ms\n";
    std::cout << "std_sa reset:  " << std::chrono::duration<double, std::milli>(t15 - t14).count() << " ms\n";

    // add similar test for sb
    sb<Complex> sig_sb;
    N = 14000;
    bind_sx(sig_sb, "bench", dim_(N, N), fx_(true, Signed, 9, 4, Sat, Rnd), fi_(ff_off, w0));
    std::vector<Complex> std_sb(N, Complex{0.0, 0.0});
    auto t16 = clock::now();
    for (int i = 0; i < N; ++i) sig_sb.v(i, i) = temp_rand[i];
    auto t17 = clock::now();
    auto t18 = clock::now();
    for (int i = 0; i < N; ++i) std_sb[i] = temp_rand[i];
    auto t19 = clock::now();
    auto t20 = clock::now();
    sig_sb.reset();
    auto t21 = clock::now();
    auto t22 = clock::now();
    std::fill(std_sb.begin(), std_sb.end(), Complex{0.0, 0.0});
    auto t23 = clock::now();

    std::cout << "sig_sb assign: " << std::chrono::duration<double, std::milli>(t17 - t16).count() << " ms\n";
    std::cout << "std_sb assign: " << std::chrono::duration<double, std::milli>(t19 - t18).count() << " ms\n";
    std::cout << "sig_sb reset:  " << std::chrono::duration<double, std::milli>(t21 - t20).count() << " ms\n";
    std::cout << "std_sb reset:  " << std::chrono::duration<double, std::milli>(t23 - t22).count() << " ms\n";


}