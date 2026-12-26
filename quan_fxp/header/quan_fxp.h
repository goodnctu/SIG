#ifndef UTILITY_QUAN_FXP_HEADER_QUAN_FXP_H_
#define UTILITY_QUAN_FXP_HEADER_QUAN_FXP_H_

#include <algorithm>
#include <bitset>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>

// Disable legacy dependencies that pull in matrix and sig_write utilities.
// These headers are not needed for the simplified quantizer use-case.
// #include "common_lib/std_mat/header/matrix.h"
// #include "utility/sig_write/header/sig_write.h"

#define QUAN_FXP_ENABLE_ADVANCED_API 0

enum Sign_type {
    SIGNED = 0,
    UNSIGNED,
    SIGN_TYPE_MAX
};

enum Sat_type {
    SYMSAT = 0,
    ASYMSAT,
    WRAP,
    SAT_TYPE_MAX
};

enum Rnd_type {
    ROUND = 0,
    TRUNC,
    ROUND_TYPE_MAX
};

enum Data_type {
    DEC = 0,
    BIN,
    HEX,
    DATA_TYPE_MAX
};

struct QZ_OBJ {
    bool fxp_enb;
    bool btr_enb;
    int  ibw;
    int  fbw;
    enum Sign_type  sign_type;
    enum Sat_type   sat_type;
    enum Rnd_type   rnd_type;
};

class QUAN {

public:
    // constructor & destructor
    QUAN() {};
    ~QUAN() {};

    QZ_OBJ set_qz(const enum Sign_type &sign_type, const int &ibw, const int &fbw, const enum Sat_type &sat_type, const enum Rnd_type &rnd_type, const bool &fxp_enb);
    QZ_OBJ set_qz(const enum Sign_type &sign_type, const int &ibw, const int &fbw, const enum Sat_type &sat_type, const enum Rnd_type &rnd_type, const bool &fxp_enb, const bool &btr_enb);

    void   quan();

    int    quan(const int    &quan_in, const QZ_OBJ &qz_obj);
    double quan(const double &quan_in, const QZ_OBJ &qz_obj) {
        if (!qz_obj.fxp_enb) {
            return quan_in;
        }
        if (!is_supported(qz_obj)) {
            return quan_checked(quan_in, qz_obj);
        }
        return static_cast<double>(quan_to_int(quan_in, qz_obj)) * pow2(-qz_obj.fbw);
    }

    // true if every field of an enabled qz_obj is in range
    static bool is_supported(const QZ_OBJ &qz_obj) {
        return static_cast<unsigned>(qz_obj.sign_type) < SIGN_TYPE_MAX
            && static_cast<unsigned>(qz_obj.sat_type) < SAT_TYPE_MAX
            && static_cast<unsigned>(qz_obj.rnd_type) < ROUND_TYPE_MAX
            && static_cast<unsigned>(qz_obj.fbw) < 63;
    }

    // Quantized value as an integer count of LSBs. qz_obj must be supported.
    static long long quan_to_int(double quan_in, const QZ_OBJ &qz_obj) {
        const int  bit_total = qz_obj.ibw + qz_obj.fbw + (qz_obj.sign_type == SIGNED);
        const bool is_signed = qz_obj.sign_type == SIGNED;
        const long long ub = (1LL << (is_signed ? bit_total - 1 : bit_total)) - 1;
        const double scaled = quan_in * pow2(qz_obj.fbw);
        long long val = qz_obj.rnd_type == ROUND ? round_to_int(scaled) : floor_to_int(scaled);

        if (qz_obj.sat_type == ::WRAP) {     // itpp has a WRAP too
            val &= (1LL << bit_total) - 1;
            return val > ub ? val - (1LL << bit_total) : val;
        }
        const long long lb = !is_signed ? 0 : (qz_obj.sat_type == ASYMSAT ? -ub - 1 : -ub);
        return val > ub ? ub : (val < lb ? lb : val);
    }
    int    quan(const int    &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    double quan(const double &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);

#if QUAN_FXP_ENABLE_ADVANCED_API
    cpx    quan(const cpx    &quan_in, const QZ_OBJ &qz_obj);
    i1D    quan(const i1D    &quan_in, const QZ_OBJ &qz_obj);
    r1D    quan(const r1D    &quan_in, const QZ_OBJ &qz_obj);
    c1D    quan(const c1D    &quan_in, const QZ_OBJ &qz_obj);
    i2D    quan(const i2D    &quan_in, const QZ_OBJ &qz_obj);
    r2D    quan(const r2D    &quan_in, const QZ_OBJ &qz_obj);
    c2D    quan(const c2D    &quan_in, const QZ_OBJ &qz_obj);
    Matrix quan(const Matrix &quan_in, const QZ_OBJ &qz_obj);

    int    quan(const int    &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    cpx    quan(const cpx    &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    i1D    quan(const i1D    &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    r1D    quan(const r1D    &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    c1D    quan(const c1D    &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    i2D    quan(const i2D    &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    r2D    quan(const r2D    &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    c2D    quan(const c2D    &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    Matrix quan(const Matrix &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);

    void btr_dump(const int    &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    void btr_dump(const double &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    void btr_dump(const cpx    &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    void btr_dump(const i1D    &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    void btr_dump(const r1D    &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    void btr_dump(const c1D    &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    void btr_dump(const i2D    &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    void btr_dump(const r2D    &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    void btr_dump(const c2D    &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);
    void btr_dump(const Matrix &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name);

    void set_btr_dump_path(const std::string &btr_dump_path);
    std::string         sgn_flt_to_usgn_int(const double &quan_in, const QZ_OBJ &qz_obj, const enum Data_type &out_type);
    std::pair<s1D, s1D> sgn_flt_to_usgn_int(const c1D    &quan_in, const QZ_OBJ &qz_obj, const enum Data_type &out_type);
    s1D                 sgn_flt_to_usgn_int(const r1D    &quan_in, const QZ_OBJ &qz_obj, const enum Data_type &out_type);
    std::pair<s2D, s2D> sgn_flt_to_usgn_int(const c2D    &quan_in, const QZ_OBJ &qz_obj, const enum Data_type &out_type);
    s2D                 sgn_flt_to_usgn_int(const r2D    &quan_in, const QZ_OBJ &qz_obj, const enum Data_type &out_type);
    double              usgn_int_to_sgn_flt(const std::string &quan_in, const QZ_OBJ &qz_obj);
#endif

private:
    double quan_checked(const double &quan_in, const QZ_OBJ &qz_obj);

    // 2^n for a normal result, without a call to pow() / ldexp()
    static double pow2(int n) {
        const uint64_t bits = static_cast<uint64_t>(1023 + n) << 52;
        double d;
        std::memcpy(&d, &bits, sizeof d);
        return d;
    }

    // (long long)std::round(x), halfway cases away from zero
    static long long round_to_int(double x) {
        const long long i = static_cast<long long>(x);
        if (!(std::fabs(x) < 4503599627370496.0)) {
            return i;       // no fraction bits left (or NaN)
        }
        const double frac = x - static_cast<double>(i);
        return i + (frac >= 0.5) - (frac <= -0.5);
    }

    // (long long)std::floor(x)
    static long long floor_to_int(double x) {
        const long long i = static_cast<long long>(x);
        if (!(std::fabs(x) < 4503599627370496.0)) {
            return i;
        }
        return i - (static_cast<double>(i) > x);
    }

    void UB_LB_dec();
    void quan_SR();
    void quan_WR();
    void quan_ST();
    void quan_WT();

    void btr_dump(const double &dump_val);

#if QUAN_FXP_ENABLE_ADVANCED_API
    void btr_dump(const cpx &dump_val);
    std::string dec2bin(int dec_in);
    std::string dec2hex(int dec_in);
    std::string btr_hex_convert(std::string &bin_in, const QZ_OBJ &qz_obj);
#endif

    struct IN {
        double quan_in;
    }in;

    struct PAR {
        QZ_OBJ    qz_obj;
        long long   val_quan_ub;
        long long   val_quan_lb;
        int         bit_total;
        std::string btr_dump_path;
        std::string btr_name;
    }par;

    struct OUT {
        double quan_out;
    }out;
};

#endif