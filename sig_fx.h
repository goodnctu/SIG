/*
 * sig_fx.h
 *
 * Created on: Aug 18, 2017
 * Author: kchun
 */

#ifndef _SIG_FX_H_
#define _SIG_FX_H_

#include "sig_com.h"
#include "sig_quant.h"
#include <itpp/itfixed.h>
#include <math.h>

#ifndef SIG_USE_ITPP_SIG_FX_DOUBLE
#define SIG_USE_ITPP_SIG_FX_DOUBLE 0
#endif

namespace SIG{

// Every sig_fx also has run_block(x, n): run() on n contiguous values, in place.

template<class T>
class sig_fx{
    fx_t _ctrl;
    fx_quant _quant;
public:
    bool en(){ return _ctrl.en; }
    void set(const fx_t& fx)
    {
        _ctrl = fx;
        if(_ctrl.en)
            _quant.set(_ctrl);
    }

    void run(T& out, const T& in)
    {
        if(_ctrl.en)
            out = _quant.itpp_rules(in);
        else
            out = in;
    }

    void run_block(T* x, int n)
    {
        if(_ctrl.en)
            for(int i = 0; i < n; ++i)
                x[i] = _quant.itpp_rules(x[i]);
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

    void run_block(double* x, int n)
    {
        for (int i = 0; i < n; ++i)
            run(x[i], x[i]);
    }

    const fx_t& get_fx() const { return _ctrl; }
};

#else

template<>
class sig_fx<double> {
    fx_t _ctrl;
    fx_quant _quant;

public:
    bool en() { return _ctrl.en; }
    void set(const fx_t& fx)
    {
        _ctrl = fx;
        if (_ctrl.en)
            _quant.set(_ctrl);
    }

    void run(double& out, const double& in) { out = _ctrl.en ? _quant.run(in) : in; }

    void run_block(double* x, int n)
    {
        if (_ctrl.en)
            _quant.run_block(x, n);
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

    void run_block(uint64_t* x, int n)
    {
        for(int i = 0; i < n; ++i)
            run(x[i], x[i]);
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

    void run_block(std::complex<double>* x, int n)
    {
        for (int i = 0; i < n; ++i)
            run(x[i], x[i]);
    }

    const fx_t& get_fx() const { return _ctrl; }
};

#else

template<>
class sig_fx<std::complex<double>> {
    fx_t _ctrl;
    fx_quant _quant;

public:
    bool en() { return _ctrl.en; }
    void set(const fx_t& fx)
    {
        _ctrl = fx;
        if (_ctrl.en)
            _quant.set(_ctrl);
    }

    void run(std::complex<double>& out, const std::complex<double>& in)
    {
        double re = in.real();
        double im = in.imag();
        if (_ctrl.en)
            _quant.run_pair(re, im);
        out = std::complex<double>(re, im);
    }

    void run_block(std::complex<double>* x, int n)
    {
        if (_ctrl.en)
            _quant.run_block_pair(reinterpret_cast<double*>(x), 2 * n);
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
    void run_block(bool*, int){}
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
