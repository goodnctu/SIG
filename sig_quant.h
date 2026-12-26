/*
 * sig_quant.h
 *
 * Fixed-point quantizer used by sig_fx for floating-point signals.
 *
 * Produces bit-for-bit the same values as the std::floor / itpp::Fix code it
 * replaces, but
 *   - all format-dependent constants are worked out once, in set();
 *   - the common formats (saturating, up to 50 bits) are branch-free and need no
 *     library call, so run_block() can be auto-vectorized.
 */

#ifndef _SIG_QUANT_H_
#define _SIG_QUANT_H_

#include "sig_com.h"
#include <cmath>
#include <cstdint>
#include <itpp/itfixed.h>

#if defined(__GNUC__) || defined(__clang__)
#define SIG_LIKELY(x) __builtin_expect(!!(x), 1)
#else
#define SIG_LIKELY(x) (x)
#endif

namespace SIG{

itpp::e_mode to_emode(su_t s);
itpp::o_mode to_omode(msb_t o);
itpp::q_mode to_qmode(lsb_t q);

class fx_quant{
    enum path_t:uint8_t{
        p_sat_rnd,    // fast: saturate, floor(x + 1/2)
        p_sat_trun,   // fast: saturate, floor(x)
        p_sat_trunz,  // fast: saturate, toward zero
        p_general     // everything else, see general()
    };

    path_t _path = p_general;

    // Saturating formats, in units of the signal itself
    struct sat_t{
        double lsb = 1.0;         // 2^-fb
        double half = 0.5;        // lsb / 2
        double near_tie = 0.0;    // slightly less than half
        double magic = 0.0;       // 1.5 * 2^52 * lsb
        double min = 0.0;
        double max = 0.0;

        // Largest multiple of lsb that is <= x, for |x| < 2^51 * lsb.  Adding magic
        // leaves no room for bits below lsb, so the sum is rounded to a multiple of it.
        double floor(double x) const
        {
#if defined(__FAST_MATH__)
            return std::floor(x / lsb) * lsb;  // the trick below would be optimized away
#else
            const double r = (x + magic) - magic;
            // written so that both GCC and Clang vectorize it
            return (r - lsb) + (r > x ? 0.0 : lsb);
#endif
        }

        // Comparison order matters: NaN must pass through unchanged.
        double clamp(double x) const
        {
            x = x < min ? min : x;
            return x > max ? max : x;
        }

        // The bounds are multiples of lsb, so clamping first equals clamping last.
        // copysign keeps the sign of zero that std::floor / std::ceil give.
        double sat_rnd(double x) const { return floor(clamp(x) + half); }
        // Same result, for one value at a time.  Signal chains feed one quantized value
        // into the next, so latency counts: x - r tells whether rounding to nearest-even
        // differs from floor(x + 1/2), and as a predicted branch it costs none.
        double sat_rnd_scalar(double x) const
        {
#if !defined(__FAST_MATH__)
            const double c = clamp(x);
            const double r = (c + magic) - magic;     // nearest, ties to even
            if(SIG_LIKELY(c - r < near_tie))
                return r;
#endif
            return sat_rnd(x);
        }
        double sat_trun(double x) const
        {
            x = clamp(x);
            return std::copysign(floor(x), x);
        }
        double sat_trunz(double x) const
        {
            x = clamp(x);
            return std::copysign(floor(std::fabs(x)), x);
        }
    } _sat;

    // general path, in units of the LSB
    double _scale = 1.0;       // 2^fb
    double _lo = 0.0;
    double _hi = 0.0;
    fx_t   _ctrl{};
    itpp::Fix _fix;            // only for what the code below does not cover

    bool   _native(double in, double& out) const;
    double _itpp(double in);

public:
    void set(const fx_t& fx);

    // Any format.  general_pair quantizes the two parts of a complex value: if
    // one of them needs the IT++ rules (e.g. it wraps), both use them.
    double general(double in);
    void   general_pair(double& re, double& im);
    // IT++ rules only (integer signals)
    double itpp_rules(double in){ return _itpp(in); }

    double run(double in)
    {
        if(SIG_LIKELY(_path == p_sat_rnd))
            return _sat.sat_rnd_scalar(in);
        if(_path == p_sat_trun)
            return _sat.sat_trun(in);
        return general(in);
    }

    void run_pair(double& re, double& im)
    {
        if(SIG_LIKELY(_path == p_sat_rnd)){
            re = _sat.sat_rnd_scalar(re);
            im = _sat.sat_rnd_scalar(im);
        }
        else if(_path == p_sat_trun){
            re = _sat.sat_trun(re);
            im = _sat.sat_trun(im);
        }
        else
            general_pair(re, im);
    }

    // In-place block versions; n counts doubles.
    void run_block(double* x, int n);
    void run_block_pair(double* x, int n);
};

} // namespace SIG

#endif /* _SIG_QUANT_H_ */
