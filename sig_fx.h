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

#if (defined(__GNUC__) || defined(__clang__)) && defined(__OPTIMIZE__)
#define SIG_FX_INLINE inline __attribute__((always_inline))
#else
#define SIG_FX_INLINE inline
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

    SIG_FX_INLINE explicit Quantization(const fx_t& fx) {
        scale = powers[128 + fx.fb];
        inverse = powers[128 - fx.fb];
        const int bits = fx.tb - (fx.s != Unsigned);
        const double limit = bits <= 128 ? powers[128 + bits] : std::ldexp(1.0, bits);
        const double min_code = fx.s == Unsigned ? 0.0 : -limit;
        const double max_code = limit - 1.0;
        lower = min_code * inverse;
        upper = max_code * inverse;
    }

    SIG_FX_INLINE double quantized(double x, lsb_t mode) const {
        const double scaled = x * scale;
        // SIG Rnd takes ties towards +infinity (different from QUAN).
        const double rounded = mode == Rnd ? std::floor(scaled + 0.5)
                             : mode == Trun ? std::floor(scaled) : std::trunc(scaled);
        return rounded * inverse;
    }

    SIG_FX_INLINE double saturated(double x, lsb_t mode) const {
        const double y = quantized(x, mode);
        return std::clamp(y, lower, upper);
    }

    bool convert(double x, double& out, const fx_t& fx) const {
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

    SIG_FX_INLINE std::complex<double> saturated(const std::complex<double>& x, lsb_t mode) const {
        return {saturated(x.real(), mode), saturated(x.imag(), mode)};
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

    void run(double& out, const double& in)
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
    fx_t _ctrl;
    itpp::CFix _fix;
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

    SIG_FX_INLINE void run(std::complex<double>& out, const std::complex<double>& in)
    {
        if (!_ctrl.en) {
            out = in;
            return;
        }

        if (_ctrl.o == Sat && _ctrl.q == Rnd) {
            const auto clamp = [&](double x) {
                if (x >= _params.upper) return _params.upper;
                if (x <= _params.lower) return _params.lower;
                return _params.quantized(x, Rnd);
            };
            out = {clamp(in.real()), clamp(in.imag())};
            return;
        }

        run_other(out, in);
    }

    const fx_t& get_fx() const { return _ctrl; }

private:
    void run_other(std::complex<double>& out, const std::complex<double>& in) {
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
SIG_FX_INLINE T op(const T& in, const fx_t& fx)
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

#undef SIG_FX_INLINE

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
