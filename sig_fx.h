/*
 * sig_fx.h
 *
 * Created on: Aug 18, 2017
 * Author: kchun
 */

#ifndef _SIG_FX_H_
#define _SIG_FX_H_

#include "sig_com.h"
#include <itpp/itfixed.h>
#include <math.h>
#include <array>
#include <algorithm>
#include <type_traits>

#ifndef SIG_USE_ITPP_SIG_FX_DOUBLE
#define SIG_USE_ITPP_SIG_FX_DOUBLE 0
#endif

#if defined(__SSE2__) && !defined(SIG_DISABLE_SIMD)
#include <emmintrin.h>
#if defined(__SSE4_1__)
#include <smmintrin.h>
#endif
#endif

namespace SIG{

itpp::e_mode to_emode(su_t s);
itpp::o_mode to_omode(msb_t o);
itpp::q_mode to_qmode(lsb_t q);

template<class T>
class sig_fx{
    fx_t _ctrl;
    itpp::Fix _fix;
public:
    bool en(){ return _ctrl.en; }
    void set(const fx_t& fx)
    {
        _ctrl = fx;
        if(_ctrl.en)
            //_fix = itpp::Fix(0.0, 0, _ctrl.tb, to_emode(_ctrl.s), to_omode(_ctrl.o), to_qmode(_ctrl.q));
            _fix.set(_ctrl.tb, to_emode(_ctrl.s), to_omode(_ctrl.o), to_qmode(_ctrl.q));
    }

    void run(T& out, const T& in)
    {
        if(_ctrl.en){
            _fix.set(in, _ctrl.fb);
            out = _fix.unfix();
        }
        else
            out = in;
    }

    const fx_t& get_fx() const
    {
        return _ctrl;
    }
};

#if SIG_USE_ITPP_SIG_FX_DOUBLE

template<>
class sig_fx<double> {
    fx_t _ctrl;
    itpp::Fix _fix;

public:
    bool en() { return _ctrl.en; }
    void set(const fx_t& fx)
    {
        _ctrl = fx;
        if (_ctrl.en) {
            _fix.set(_ctrl.tb, to_emode(_ctrl.s), to_omode(_ctrl.o), to_qmode(_ctrl.q));
        }
    }

    void run(double& out, const double& in)
    {
        if (_ctrl.en) {
            _fix.set(in, _ctrl.fb);
            out = _fix.unfix();
        } else {
            out = in;
        }
    }

    const fx_t& get_fx() const { return _ctrl; }
};

#else

namespace detail {
// fb is a signed byte. Include +128 for the reciprocal of 2^-128.
inline constexpr auto powers = [] {
    std::array<double, 257> values{};
    values[128] = 1.0;
    for (int i = 1; i <= 128; ++i) {
        values[128+i] = values[127+i] * 2.0;
        values[128-i] = values[129-i] * 0.5;
    }
    return values;
}();

struct Quantization {
    double lower, upper, scale, inverse;

    SIG_HOT_INLINE explicit Quantization(const fx_t& fx) {
        scale = powers[128 + fx.fb];
        inverse = powers[128 - fx.fb];
        const int bits = fx.tb - (fx.s != Unsigned);
        const double limit = bits <= 128 ? powers[128 + bits] : std::ldexp(1.0, bits);
        const double min_code = fx.s == Unsigned ? 0.0 : -limit;
        const double max_code = limit - 1.0;
        lower = min_code * inverse;
        upper = max_code * inverse;
    }

    SIG_HOT_INLINE double quantized(double x, lsb_t mode) const {
        const double scaled = x * scale;
        // SIG Rnd takes ties towards +infinity (different from QUAN).
        const double rounded = mode == Rnd ? std::floor(scaled + 0.5)
                             : mode == Trun ? std::floor(scaled) : std::trunc(scaled);
        return rounded * inverse;
    }

    SIG_HOT_INLINE double saturated(double x, lsb_t mode) const {
        const double y = quantized(x, mode);
        return std::clamp(y, lower, upper);
    }

    SIG_HOT_INLINE bool convert(double x, double& out, const fx_t& fx) const {
        if (fx.q != Rnd && fx.q != Trun && fx.q != Trun_Zero) return false;
        if (fx.o == Sat) {
            out = saturated(x, fx.q);
            return true;
        }
        const double y = quantized(x, fx.q);
        if (y > upper || y < lower) return false;
        out = y;
        return true;
    }

    SIG_HOT_INLINE std::complex<double> saturated(const std::complex<double>& x, lsb_t mode) const {
        return {saturated(x.real(), mode), saturated(x.imag(), mode)};
    }
};

// Parameters in code units. A complex value occupies two adjacent doubles.
struct RoundedPair {
#if defined(__SSE2__) && !defined(SIG_DISABLE_SIMD)
    __m128d scale, inverse, lo, hi, offset;
#else
    double scale, inverse, lo, hi, offset;
#endif

    void set(const Quantization& p, lsb_t mode) {
        // Adding negative zero preserves the sign of a truncated -0.0.
        const double add = mode == Rnd ? 0.5 : -0.0;
#if defined(__SSE2__) && !defined(SIG_DISABLE_SIMD)
        offset = _mm_set1_pd(add);
        scale = _mm_set1_pd(p.scale);
        inverse = _mm_set1_pd(p.inverse);
        lo = _mm_set1_pd(p.lower * p.scale);
        hi = _mm_set1_pd(p.upper * p.scale);
#else
        offset = add;
        scale = p.scale;
        inverse = p.inverse;
        lo = p.lower * p.scale;
        hi = p.upper * p.scale;
#endif
    }

    // Non-Sat formats must keep the legacy IT++ fallback when either
    // component overflows. Compare before clipping, with an exclusive top.
    SIG_HOT_INLINE bool in_range(const std::complex<double>& x) const {
#if defined(__SSE2__) && !defined(SIG_DISABLE_SIMD)
        const auto v = _mm_set_pd(x.imag(), x.real());
        const auto y = _mm_add_pd(_mm_mul_pd(v, scale), offset);
        const auto over = _mm_cmpge_pd(y, _mm_add_pd(hi, _mm_set1_pd(1.0)));
        return !_mm_movemask_pd(_mm_or_pd(_mm_cmplt_pd(y, lo), over));
#else
        const auto outside = [&](double v) {
            const double y = v * scale + offset;
            return y < lo || y >= hi + 1.0;
        };
        return !outside(x.real()) && !outside(x.imag());
#endif
    }

    SIG_HOT_INLINE std::complex<double> operator()(const std::complex<double>& x) const {
#if defined(__SSE2__) && !defined(SIG_DISABLE_SIMD)
        const auto value = _mm_set_pd(x.imag(), x.real());
        const auto scaled = _mm_mul_pd(value, scale);
        const auto biased = _mm_add_pd(scaled, offset);
        // Clip before flooring to bound the intermediate. Put data second
        // in min/max to propagate NaNs instead of replacing them by limits.
        const auto clipped = _mm_min_pd(hi, _mm_max_pd(lo, biased));
#if defined(__SSE4_1__)
        const auto codes = _mm_floor_pd(clipped);
#else
        // Clipped codes fit in 51 bits. At 1.5 * 2^52 the spacing is
        // exactly one. Correct a rounding up to implement floor.
        const auto bias = _mm_set1_pd(0x1.8p52);
        const auto nearest = _mm_sub_pd(_mm_add_pd(clipped, bias), bias);
        const auto adjust = _mm_and_pd(_mm_cmpgt_pd(nearest, clipped), _mm_set1_pd(1.0));
        const auto negative_zero = _mm_and_pd(_mm_cmpeq_pd(clipped, _mm_setzero_pd()), clipped);
        const auto codes = _mm_or_pd(_mm_sub_pd(nearest, adjust), negative_zero);
#endif
        const auto result = _mm_mul_pd(codes, inverse);
        return {_mm_cvtsd_f64(result), _mm_cvtsd_f64(_mm_unpackhi_pd(result, result))};
#else
        const auto lane = [&](double v) {
            return std::clamp(std::floor(v * scale + offset), lo, hi) * inverse;
        };
        return {lane(x.real()), lane(x.imag())};
#endif
    }
};

inline bool direct_sat(const fx_t& fx) {
    return fx.o == Sat && (fx.q == Rnd || fx.q == Trun || fx.q == Trun_Zero);
}
} // namespace detail

template<>
class sig_fx<double> {
    fx_t _ctrl;
    itpp::Fix _fix;
    detail::Quantization _params{fx_()};

public:
    bool en() { return _ctrl.en; }
    void set(const fx_t& fx)
    {
        _ctrl = fx;
        if (_ctrl.en) {
            _fix.set(_ctrl.tb, to_emode(_ctrl.s), to_omode(_ctrl.o), to_qmode(_ctrl.q));

            _params = detail::Quantization(fx);
        }
    }

    SIG_HOT_INLINE void run(double& out, const double& in)
    {
        if (!_ctrl.en) {
            out = in;
            return;
        }

        if (_params.convert(in, out, _ctrl)) return;
        _fix.set(in, _ctrl.fb);
        out = _fix.unfix();
    }

    const fx_t& get_fx() const { return _ctrl; }
};

#endif

template<>
class sig_fx<uint64_t>{
    fx_t _ctrl;
    uint64_t _fix_bitmap;
public:
    bool en(){ return _ctrl.en; }
    void set(const fx_t& fx)
    {
        _ctrl = fx;
        int remainbit = _ctrl.tb - _ctrl.fb;
        uint64_t one = 1;
        _fix_bitmap = 0;
        for(int i = 0; i < remainbit; i++){
            one = 1;
            _fix_bitmap = _fix_bitmap | (one << i);
        }
    }

    void run(uint64_t& out, const uint64_t& in)
    {
        if(_ctrl.en){
            out = in & _fix_bitmap;
        }
        else
            out = in;
    }

    const fx_t& get_fx() const
    {
        return _ctrl;
    }
};

#if SIG_USE_ITPP_SIG_FX_DOUBLE

template<>
class sig_fx<std::complex<double>> {
    fx_t _ctrl;
    itpp::CFix _fix;

public:
    bool en() { return _ctrl.en; }
    void set(const fx_t& fx)
    {
        _ctrl = fx;
        if (_ctrl.en) {
            _fix.set(_ctrl.tb, to_emode(_ctrl.s), to_omode(_ctrl.o), to_qmode(_ctrl.q));
        }
    }

    void run(std::complex<double>& out, const std::complex<double>& in)
    {
        if (_ctrl.en) {
            _fix.set(in, _ctrl.fb);
            out = _fix.unfix();
        } else {
            out = in;
        }
    }

    const fx_t& get_fx() const { return _ctrl; }
};

#else

template<>
class sig_fx<std::complex<double>> {
    fx_t _ctrl{};
    enum class Path : unsigned char { off, sat, checked, other };
    Path _path = Path::off;
    detail::RoundedPair _pair{};
    detail::Quantization _params{fx_()};
    itpp::CFix _fix;

public:
    bool en() const { return _ctrl.en; }
    void set(const fx_t& fx)
    {
        _ctrl = fx;
        _path = fx.en ? Path::other : Path::off;
        if (fx.en && (fx.q == Rnd || fx.q == Trun) && fx.tb <= 51)
            _path = fx.o == Sat ? Path::sat : Path::checked;
        if (fx.en) {
            _fix.set(fx.tb, to_emode(fx.s), to_omode(fx.o), to_qmode(fx.q));
            _params = detail::Quantization(fx);
            _pair.set(_params, fx.q);
        }
    }

    const detail::RoundedPair* rounded_pair() const {
        return _path == Path::sat ? &_pair : nullptr;
    }
    SIG_HOT_INLINE void run(std::complex<double>& out, const std::complex<double>& in) {
        if (_path == Path::sat) {
            out = _pair(in);
        } else if (_path == Path::off) {
            out = in;
        } else if (_path == Path::checked && _pair.in_range(in)) {
            out = _pair(in);
        } else {
            run_other(out, in);
        }
    }

    const fx_t& get_fx() const { return _ctrl; }

private:
    SIG_NOINLINE void run_other(std::complex<double>& out, const std::complex<double>& in) {
        double real_out;
        double imag_out;
        bool real_ok = _params.convert(in.real(), real_out, _ctrl);
        bool imag_ok = _params.convert(in.imag(), imag_out, _ctrl);

        if (real_ok && imag_ok) {
            out = std::complex<double>(real_out, imag_out);
            return;
        }

        _fix.set(in, _ctrl.fb);
        out = _fix.unfix();
    }
};

#endif

template<>
class sig_fx<bool>{
    fx_t _ctrl;
    itpp::CFix _fix;
public:
    bool en(){ return false; }
    void set(const fx_t& fx)
    {
        _ctrl = fx;
        if(_ctrl.en)
            _fix = itpp::CFix(0.0, 0.0, 0, _ctrl.tb, to_emode(_ctrl.s), to_omode(_ctrl.o), to_qmode(_ctrl.q));
            //_fix.set(_ctrl.tb, to_emode(_ctrl.s), to_omode(_ctrl.o), to_qmode(_ctrl.q));
    }

    void run(bool& out, const bool& in){ out = in; }
    const fx_t& get_fx() const { return _ctrl; }
};

namespace detail {
template<class T>
T configured_op(const T& in, const fx_t& fx)
{
    sig_fx<T> quantizer;
    quantizer.set(fx);
    T out;
    quantizer.run(out, in);
    return out;
}
} // namespace detail

template<class T>
SIG_HOT_INLINE T op(const T& in, const fx_t& fx)
{
#if !SIG_USE_ITPP_SIG_FX_DOUBLE
    if constexpr (std::is_same_v<T, double> || std::is_same_v<T, std::complex<double>>) {
        if (!fx.en) return in;
        if (detail::direct_sat(fx) && fx.s != Signed1c && fx.tb >= 1 &&
            fx.tb <= (fx.s == Unsigned ? 63 : 64))
            return detail::Quantization(fx).saturated(in, fx.q);
    }
#endif
    return detail::configured_op(in, fx);
}

template<class T>
unsigned int op_idx(const T& in, const fx_t& fx)
{
    T out_val = SIG::op(in, fx);
    unsigned int out_idx = (unsigned int)(out_val * std::ldexp(1.0, fx.fb));
    return out_idx;
}

double op_idx2val(const unsigned int& idx, const fx_t& fx);
double max_val(const fx_t& fx);
double min_val(const fx_t& fx);

} // namespace SIG


#endif /* _SIG_FX_H_ */
