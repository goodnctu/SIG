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

#ifndef SIG_USE_ITPP_SIG_FX_DOUBLE
#define SIG_USE_ITPP_SIG_FX_DOUBLE 0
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

template<>
class sig_fx<double> {
    fx_t _ctrl;
    itpp::Fix _fix;
    double _max_val;
    double _min_val;
    double _scale_factor;
    double _inv_scale_factor;

public:
    bool en() { return _ctrl.en; }
    void set(const fx_t& fx)
    {
        _ctrl = fx;
        if (_ctrl.en) {
            _fix.set(_ctrl.tb, to_emode(_ctrl.s), to_omode(_ctrl.o), to_qmode(_ctrl.q));

            _scale_factor = std::pow(2.0, _ctrl.fb);
            _inv_scale_factor = 1.0 / _scale_factor;

            if (_ctrl.s == Unsigned) {
                _min_val = 0.0;
                _max_val = (std::pow(2.0, _ctrl.tb) - 1.0) * _inv_scale_factor;
            } else {
                double max_int = std::pow(2.0, _ctrl.tb - 1);
                _min_val = -max_int * _inv_scale_factor;
                _max_val = (max_int - 1.0) * _inv_scale_factor;
            }
        }
    }

    void run(double& out, const double& in)
    {
        if (!_ctrl.en) {
            out = in;
            return;
        }

        double scaled = in * _scale_factor;

        double rounded;
        if (_ctrl.q == Rnd) {
            rounded = std::floor(scaled + 0.5);
        } else if (_ctrl.q == Trun) {
            rounded = std::floor(scaled);
        } else if (_ctrl.q == Trun_Zero) {
            rounded = (scaled >= 0) ? std::floor(scaled) : std::ceil(scaled);
        } else {
            _fix.set(in, _ctrl.fb);
            out = _fix.unfix();
            return;
        }

        double final_val = rounded * _inv_scale_factor;

        if (_ctrl.o == Sat) {
            if (final_val > _max_val) out = _max_val;
            else if (final_val < _min_val) out = _min_val;
            else out = final_val;
        } else {
            if (final_val > _max_val || final_val < _min_val) {
                _fix.set(in, _ctrl.fb);
                out = _fix.unfix();
            } else {
                out = final_val;
            }
        }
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
    double _max_val;
    double _min_val;
    double _scale_factor;
    double _inv_scale_factor;

    bool quantize_component(double value, double& out_component)
    {
        double scaled = value * _scale_factor;

        double rounded;
        if (_ctrl.q == Rnd) {
            rounded = std::floor(scaled + 0.5);
        } else if (_ctrl.q == Trun) {
            rounded = std::floor(scaled);
        } else if (_ctrl.q == Trun_Zero) {
            rounded = (scaled >= 0) ? std::floor(scaled) : std::ceil(scaled);
        } else {
            return false;
        }

        double final_val = rounded * _inv_scale_factor;

        if (_ctrl.o == Sat) {
            if (final_val > _max_val) {
                out_component = _max_val;
            } else if (final_val < _min_val) {
                out_component = _min_val;
            } else {
                out_component = final_val;
            }
            return true;
        }

        if (final_val > _max_val || final_val < _min_val) {
            return false;
        }

        out_component = final_val;
        return true;
    }

public:
    bool en() { return _ctrl.en; }
    void set(const fx_t& fx)
    {
        _ctrl = fx;
        if (_ctrl.en) {
            _fix.set(_ctrl.tb, to_emode(_ctrl.s), to_omode(_ctrl.o), to_qmode(_ctrl.q));

            _scale_factor = std::pow(2.0, _ctrl.fb);
            _inv_scale_factor = 1.0 / _scale_factor;

            if (_ctrl.s == Unsigned) {
                _min_val = 0.0;
                _max_val = (std::pow(2.0, _ctrl.tb) - 1.0) * _inv_scale_factor;
            } else {
                double max_int = std::pow(2.0, _ctrl.tb - 1);
                _min_val = -max_int * _inv_scale_factor;
                _max_val = (max_int - 1.0) * _inv_scale_factor;
            }
        }
    }

    void run(std::complex<double>& out, const std::complex<double>& in)
    {
        if (!_ctrl.en) {
            out = in;
            return;
        }

        double real_out;
        double imag_out;
        bool real_ok = quantize_component(in.real(), real_out);
        bool imag_ok = quantize_component(in.imag(), imag_out);

        if (real_ok && imag_ok) {
            out = std::complex<double>(real_out, imag_out);
            return;
        }

        _fix.set(in, _ctrl.fb);
        out = _fix.unfix();
    }

    const fx_t& get_fx() const { return _ctrl; }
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

template<class T>
T op(const T& in, const fx_t& fx)
{
    sig_fx<T> _fx;
    _fx.set(fx);
    T out;
    _fx.run(out, in);
    return out;
}

template<class T>
unsigned int op_idx(const T& in, const fx_t& fx)
{
    sig_fx<T> _fx;
    _fx.set(fx);
    T out_val;
    _fx.run(out_val, in);

    unsigned int out_idx = (unsigned int)(out_val * pow(2., fx.fb));
    return out_idx;
}

double op_idx2val(const unsigned int& idx, const fx_t& fx);
double max_val(const fx_t& fx);
double min_val(const fx_t& fx);

} // namespace SIG


#endif /* _SIG_FX_H_ */
