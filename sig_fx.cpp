/*
 * sig_fx.cpp
 *
 * Created on: Aug 18, 2017
 * Author: kchun
 */

#include "sig_fx.h"

using namespace std;

namespace SIG{

itpp::e_mode to_emode(su_t s)
{
    itpp::e_mode e_itpp;
    switch(s){
        case Signed1c:
            // e_itpp = itpp::OC;
            abort();
            break;
        case Unsigned:
            e_itpp = itpp::US;
            break;
        default:
        case Signed:
            e_itpp = itpp::TC;
            break;
    }
    return e_itpp;
}

itpp::o_mode to_omode(msb_t o)
{
    itpp::o_mode o_itpp;
    switch(o)
    {
        case Sat:
            o_itpp = itpp::SAT;
            break;
        case SymS:
            o_itpp = itpp::SAT_SYM;
            break;
        default:
        case Wrap:
            o_itpp = itpp::WRAP;
            break;
    }
    return o_itpp;
}

itpp::q_mode to_qmode(lsb_t q)
{
    itpp::q_mode q_itpp;
    switch(q)
    {
        case Trun:
            q_itpp = itpp::TRN;
            break;
        case Rnd_Zero:
            q_itpp = itpp::RND_ZERO;
            break;
        case Trun_Zero:
            q_itpp = itpp::TRN_ZERO;
            break;
        default:
        case Rnd:
            q_itpp = itpp::RND_INF;
            break;
        case Biased_Rnd:
            q_itpp = itpp::RND;
            break;
    }
    return q_itpp;
}

void fx_quant::set(const fx_t& fx)
{
    _ctrl = fx;
    _fix.set(_ctrl.tb, to_emode(_ctrl.s), to_omode(_ctrl.o), to_qmode(_ctrl.q));

    _scale = std::pow(2.0, _ctrl.fb);
    _sat.lsb = 1.0 / _scale;
    if(_ctrl.s == Unsigned){
        _lo = 0.0;
        _hi = std::pow(2.0, _ctrl.tb) - 1.0;
    }
    else{
        const double max_int = std::pow(2.0, _ctrl.tb - 1);
        _lo = -max_int;
        _hi = max_int - 1.0;
    }
    _sat.half = 0.5 * _sat.lsb;
    _sat.near_tie = 0.4999 * _sat.lsb;
    _sat.magic = 6755399441055744.0 * _sat.lsb;
    _sat.min = _lo * _sat.lsb;
    _sat.max = _hi * _sat.lsb;

    _path = p_general;
    if(_ctrl.o == Sat && _ctrl.tb >= 1 && _ctrl.tb <= 50){
        if(_ctrl.q == Rnd)
            _path = p_sat_rnd;
        else if(_ctrl.q == Trun && _ctrl.fb >= 0)
            _path = p_sat_trun;
        else if(_ctrl.q == Trun_Zero && _ctrl.fb >= 0 && _ctrl.s == Signed)
            _path = p_sat_trunz;
    }
}

// Rnd / Trun / Trun_Zero on doubles.  Returns false when the value has to follow
// the IT++ rules instead: another rounding mode, or out of range without Sat.
bool fx_quant::_native(double in, double& out) const
{
    const double s = in * _scale;
    double r;
    if(_ctrl.q == Rnd)
        r = std::floor(s + 0.5);
    else if(_ctrl.q == Trun)
        r = std::floor(s);
    else if(_ctrl.q == Trun_Zero)
        r = (s >= 0) ? std::floor(s) : std::ceil(s);
    else
        return false;

    if(r > _hi || r < _lo){
        if(_ctrl.o != Sat)
            return false;
        r = r > _hi ? _hi : _lo;
    }
    out = r * _sat.lsb;
    return true;
}

// Same arithmetic as itpp::Fix::set(in, fb) followed by unfix(), without the
// out-of-line calls.  Formats IT++ rejects are still left to IT++.
double fx_quant::_itpp(double in)
{
    const bool is_unsigned = _ctrl.s == Unsigned;
    if(_ctrl.o == SymS || _ctrl.tb < 1 || _ctrl.tb > (is_unsigned ? 63 : 64)){
        _fix.set(in, _ctrl.fb);
        return _fix.unfix();
    }

    const double s = in * _scale;
    int64_t re;
    switch(_ctrl.q){
        case Trun:
            re = (int64_t)std::floor(s);
            break;
        case Trun_Zero:
            re = (int64_t)s;
            break;
        case Rnd_Zero:
            re = (int64_t)(in < 0 ? std::floor(s + 0.5) : -std::floor(-s + 0.5));
            break;
        case Biased_Rnd:
            re = (int64_t)std::floor(s + 0.5);
            break;
        default:    // Rnd
            re = (int64_t)(in < 0 ? s - 0.5 : s + 0.5);
            break;
    }

    const int64_t max = (int64_t)((uint64_t(1) << (is_unsigned ? _ctrl.tb : _ctrl.tb - 1)) - 1);
    const int64_t min = is_unsigned ? 0 : -max - 1;
    if(re < min || re > max){
        if(_ctrl.o == Sat)
            re = re < min ? min : max;
        else{
            const int unused = 64 - _ctrl.tb;
            re = (int64_t)((uint64_t)re << unused) >> unused;
        }
    }
    return (double)re * _sat.lsb;
}

double fx_quant::general(double in)
{
    double out;
    return _native(in, out) ? out : _itpp(in);
}

void fx_quant::general_pair(double& re, double& im)
{
    double re_out, im_out;
    if(_native(re, re_out) && _native(im, im_out)){
        re = re_out;
        im = im_out;
    }
    else{
        re = _itpp(re);
        im = _itpp(im);
    }
}

void fx_quant::run_block(double* x, int n)
{
    const sat_t q = _sat;    // local copy: x[] cannot alias the constants
    switch(_path){
        case p_sat_rnd:
            for(int i = 0; i < n; ++i) x[i] = q.sat_rnd(x[i]);
            break;
        case p_sat_trun:
            for(int i = 0; i < n; ++i) x[i] = q.sat_trun(x[i]);
            break;
        case p_sat_trunz:
            for(int i = 0; i < n; ++i) x[i] = q.sat_trunz(x[i]);
            break;
        default:
            for(int i = 0; i < n; ++i) x[i] = general(x[i]);
            break;
    }
}

void fx_quant::run_block_pair(double* x, int n)
{
    if(_path != p_general)
        run_block(x, n);
    else
        for(int i = 0; i < n; i += 2)
            general_pair(x[i], x[i + 1]);
}

double op_idx2val(const unsigned int& idx, const fx_t& fx){
    unsigned int bitmask = (1 << fx.tb) - 1;
    unsigned int valid_idx = idx & bitmask;
    double val = 0.0;

    if(fx.s == Unsigned){
        val = valid_idx * pow(2., -fx.fb);
    }
    else if(fx.s == Signed){
        bool sign_bit = valid_idx >> (fx.tb - 1);
        if(sign_bit){
            int idx_v = (!valid_idx) + 1;
            val = -(idx_v) * pow(2., -fx.fb);
        }else{
            val = valid_idx * pow(2., -fx.fb);
        }
    }
    else if(fx.s == Signed1c){
        long int min_idx = -(1 << (fx.tb - 1));
        long int idx_v = valid_idx + min_idx;
        val = idx_v * pow(2., -fx.fb);
    }
    else{
        it_error("no such su_t");
    }

    return val;
}

double max_val(const fx_t& fx){
    double o = 0.0;
    long int max_idx = 0;

    if(fx.s == Unsigned){
        max_idx = (((long int)1) << fx.tb) - 1;
    }else{
        max_idx = (((long int)1) << (fx.tb - 1)) - 1;
    }

    o = max_idx * pow(2., -fx.fb);
    return o;
}

double min_val(const fx_t& fx){
    double o = 0.0;
    long int min_idx = 0;

    if(fx.s == Unsigned){
        min_idx = 0;
    }else{
        min_idx = -(((long int)1) << (fx.tb - 1));
    }

    o = min_idx * pow(2., -fx.fb);
    return o;
}

}
// ======================================================
// Class template explicit instantiation
// ======================================================
template class SIG::sig_fx<int>;
// template class SIG::sig_fx<double>; // Explicitly specialized in header
template class SIG::sig_fx<unsigned int>;
