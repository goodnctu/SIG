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
