/*
 * sig_oper.h
 *
 * Created on: Aug 16, 2017
 * Author: RS714
 */

#ifndef _SIG_OPER_H_
#define _SIG_OPER_H_

#include "sig_elm.h"
#include <itpp/base/vec.h>

namespace SIG{

template<class T>
inline itpp::Vec<se<T>>& operator+(itpp::Vec<se<T>>& a, itpp::Vec<se<T>>& b){
    static itpp::Vec<se<T>> out;
    out = a;
    out += b;
    return out;
}

template<class T, typename A>
inline itpp::Vec<se<T>>& operator+(itpp::Vec<se<T>>& a, A b){
    static itpp::Vec<se<T>> out;
    out = a;
    for(int k=0; k<out.size(); k++)
        out[k] += (T)b;
    return out;
}

template<class T, typename A>
inline itpp::Vec<se<T>>& operator+(A a, itpp::Vec<se<T>>& b){
    static itpp::Vec<se<T>> out;
    out = b;
    for(int k=0; k<out.size(); k++)
        out[k] += (T)a;
    return out;
}

template<class T>
inline itpp::Vec<se<T>>& operator-(itpp::Vec<se<T>>& a, itpp::Vec<se<T>>& b){
    static itpp::Vec<se<T>> out;
    out = a;
    out -= b;
    return out;
}

template<class T, class A>
inline itpp::Vec<se<T>>& operator-(itpp::Vec<se<T>>& a, A b){
    static itpp::Vec<se<T>> out;
    out = a;
    for(int k=0; k<out.size(); k++)
        out[k] -= (T)b;
    return out;
}

template<class T, class A>
inline itpp::Vec<se<T>>& operator-(A a, itpp::Vec<se<T>>& b){
    static itpp::Vec<se<T>> out;
    out.set_size(b.size(), false);
    for(int k=0; k<out.size(); k++)
        out[k] = static_cast<T>(a) - b[k].v;
    return out;
}

template<class T>
inline itpp::Vec<se<T>>& operator*(itpp::Vec<se<T>>& a, itpp::Vec<se<T>>& b){
    static itpp::Vec<se<T>> out;
    if(a.size() > b.size()){
        out = b;
        for(int k=0; k<out.size(); k++)
            out[k] *= a[k];
    }else{
        out = a;
        for(int k=0; k<out.size(); k++)
            out[k] *= b[k];
    }
    return out;
}

template<class T, class A>
inline itpp::Vec<se<T>>& operator*(itpp::Vec<se<T>>& a, A b){
    static itpp::Vec<se<T>> out;
    out = a;
    for(int k=0; k<out.size(); k++)
        out[k] *= (T)b;
    return out;
}

template<class T, class A>
inline itpp::Vec<se<T>>& operator*(A a, itpp::Vec<se<T>>& b){
    static itpp::Vec<se<T>> out;
    out = b;
    for(int k=0; k<out.size(); k++)
        out[k] *= (T)a;
    return out;
}

template<class T>
inline itpp::Vec<se<T>>& operator/(itpp::Vec<se<T>>& a, itpp::Vec<se<T>>& b){
    static itpp::Vec<se<T>> out;
    if (a.size() > b.size()){
        out = a;
        for(int k=0; k<out.size(); k++)
            out[k] /= b[k];
    }else{
        out.set_size(b.size(), false);
        for(int k=0; k<out.size(); k++)
            out[k] = a[k] / b[k];
    }
    return out;
}

template<class T, class A>
inline itpp::Vec<se<T>>& operator/(itpp::Vec<se<T>>& a, A b){
    static itpp::Vec<se<T>> out;
    out = a;
    for(int k=0; k<out.size(); k++)
        out[k] /= (T)b;
    return out;
}

template<class T, class A>
inline itpp::Vec<se<T>>& operator/(A a, itpp::Vec<se<T>>& b){
    static itpp::Vec<se<T>> out;
    out.set_size(b.size(), false);
    for(int k=0; k<out.size(); k++)
        out[k] = static_cast<T>(a) / b[k].v;
    return out;
}

template<class T, typename A>
inline itpp::Mat<se<T>>& operator+(itpp::Mat<se<T>>& a, itpp::Mat<se<T>>& b){
    static itpp::Mat<se<T>> out;
    out = a;
    out += b;
    return out;
}

template<class T, typename A>
inline itpp::Mat<se<T>>& operator+(itpp::Mat<se<T>>& a, A b){
    static itpp::Mat<se<T>> out;
    out = a;
    for(int r=0; r<out.rows(); r++)
        for(int c=0; c<out.cols(); c++)
            out(r,c) += (T)b;
    return out;
}

template<class T, typename A>
inline itpp::Mat<se<T>>& operator+(A a, itpp::Mat<se<T>>& b){
    static itpp::Mat<se<T>> out;
    out = b;
    for(int r=0; r<out.rows(); r++)
        for(int c=0; c<out.cols(); c++)
            out(r,c) += (T)a;
    return out;
}

template<class T>
inline itpp::Mat<se<T>>& operator-(itpp::Mat<se<T>>& a, itpp::Mat<se<T>>& b){
    static itpp::Mat<se<T>> out;
    out = a;
    out -= b;
    return out;
}

template<class T, class A>
inline itpp::Mat<se<T>>& operator-(itpp::Mat<se<T>>& a, A b){
    static itpp::Mat<se<T>> out;
    out = a;
    for(int r=0; r<out.rows(); r++)
        for(int c=0; c<out.cols(); c++)
            out(r,c) -= (T)b;
    return out;
}

template<class T, class A>
inline itpp::Mat<se<T>>& operator-(A a, itpp::Mat<se<T>>& b){
    static itpp::Mat<se<T>> out(b.rows(), b.cols());
    for(int r=0; r<out.rows(); r++)
        for(int c=0; c<out.cols(); c++)
            out(r,c) = static_cast<T>(a) - b(r,c).v;
    return out;
}

template<class T>
inline itpp::Mat<se<T>>& operator*(itpp::Mat<se<T>>& a, itpp::Mat<se<T>>& b){
    static itpp::Mat<se<T>> out;
    out = a;
    out *= b;
    return out;
}

template<class T, class A>
inline itpp::Mat<se<T>>& operator*(itpp::Mat<se<T>>& a, A b){
    static itpp::Mat<se<T>> out;
    for(int r=0; r<a.rows(); r++)
        for(int c=0; c<a.cols(); c++)
            out(r,c) = a(r,c) * (T)b;
    return out;
}

template<class T, class A>
inline itpp::Mat<se<T>>& operator*(A a, itpp::Mat<se<T>>& b){
    static itpp::Mat<se<T>> out;
    out = b;
    for(int r=0; r<out.rows(); r++)
        for(int c=0; c<out.cols(); c++)
            out(r,c) *= (T)a;
    return out;
}

template<class T>
inline itpp::Mat<se<T>>& operator/(itpp::Mat<se<T>>& a, itpp::Mat<se<T>>& b){
    static itpp::Mat<se<T>> out;
    out = a;
    out /= b;
    return out;
}

template<class T, class A>
inline itpp::Mat<se<T>>& operator/(itpp::Mat<se<T>>& a, A b){
    static itpp::Mat<se<T>> out;
    out = a;
    for(int r=0; r<out.rows(); r++)
        for(int c=0; c<out.cols(); c++)
            out(r,c) /= (T)b;
    return out;
}

template<class T, class A>
inline itpp::Mat<se<T>>& operator/(A a, itpp::Mat<se<T>>& b){
    static itpp::Mat<se<T>> out(b.rows(), b.cols());
    for(int r=0; r<out.rows(); r++)
        for(int c=0; c<out.cols(); c++)
            out(r,c) = static_cast<T>(a) / b(r,c).v;
    return out;
}

// Vector<Matrix> operators
template<class T>
inline void _assign(itpp::Vec< itpp::Mat<se<T>> >& out, itpp::Vec< itpp::Mat<se<T>> >& in){
    out.set_size(in.size());
    for(int k=0; k<out.size(); k++){
        out[k].set_size(in[k].rows(), in[k].cols());
        out[k] = in[k];
    }
}

template<class T>
inline void _assign_minus(itpp::Vec< itpp::Mat<se<T>> >& out, itpp::Vec< itpp::Mat<se<T>> >& in){
    out.set_size(in.size());
    for(int k=0; k<out.size(); k++){
        out[k].set_size(in[k].rows(), in[k].cols());
        out[k] = -in[k];
    }
}

template<class T>
inline void _assign_frac(itpp::Vec< itpp::Mat<se<T>> >& out, itpp::Vec< itpp::Mat<se<T>> >& in){
    out.set_size(in.size());
    for(int k=0; k<out.size(); k++){
        out[k].set_size(in[k].rows(), in[k].cols());
        out[k] = (T) 1.0 / in[k];
    }
}

template<class T>
inline void _add(itpp::Vec< itpp::Mat<se<T>> >& out, itpp::Vec< itpp::Mat<se<T>> >& in){
    for(int k=0; k<out.size(); k++)
        out[k] += in[k];
}

template<class T, typename A>
inline void _add(itpp::Vec< itpp::Mat<se<T>> >& out, A in){
    for(int k=0; k<out.size(); k++)
        out[k] += (T)in;
}

template<class T>
inline void _sub(itpp::Vec< itpp::Mat<se<T>> >& out, itpp::Vec< itpp::Mat<se<T>> >& in){
    for(int k=0; k<out.size(); k++)
        out[k] -= in[k];
}

template<class T, typename A>
inline void _sub(itpp::Vec< itpp::Mat<se<T>> >& out, A in){
    for(int k=0; k<out.size(); k++)
        out[k] -= (T)in;
}

template<class T>
inline void _mpy(itpp::Vec< itpp::Mat<se<T>> >& out, itpp::Vec< itpp::Mat<se<T>> >& in){
    for(int k=0; k<out.size(); k++)
        out[k] *= in[k];
}

template<class T, typename A>
inline void _mpy(itpp::Vec< itpp::Mat<se<T>> >& out, A in){
    for(int k=0; k<out.size(); k++)
        for(int r=0; r<out[k].rows(); r++)
            for(int c=0; c<out[k].cols(); c++)
                out[k](r,c) *= (T)in;
}

template<class T>
inline void _div(itpp::Vec< itpp::Mat<se<T>> >& out, itpp::Vec< itpp::Mat<se<T>> >& in){
    for(int k=0; k<out.size(); k++)
        out[k] /= in[k];
}

template<class T, typename A>
inline void _div(itpp::Vec< itpp::Mat<se<T>> >& out, A in){
    for(int k=0; k<out.size(); k++)
        out[k] /= (T)in;
}

template<class T>
inline itpp::Vec< itpp::Mat<se<T>> > operator+(itpp::Vec< itpp::Mat<se<T>> >& a, itpp::Vec< itpp::Mat<se<T>> >& b){
    static itpp::Vec< itpp::Mat<se<T>> > out;
    _assign(out, a);
    _add(out, b);
    return out;
}

template<class T, class A>
inline itpp::Vec< itpp::Mat<se<T>> > operator+(itpp::Vec< itpp::Mat<se<T>> >& a, A b){
    static itpp::Vec< itpp::Mat<se<T>> > out;
    _assign(out, a);
    _add(out, b);
    return out;
}

template<class T, class A>
inline itpp::Vec< itpp::Mat<se<T>> > operator+(A a, itpp::Vec< itpp::Mat<se<T>> >& b){
    static itpp::Vec< itpp::Mat<se<T>> > out;
    _assign(out, b);
    _add(out, a);
    return out;
}

// operation overloading for operator-
template<class T>
inline itpp::Vec< itpp::Mat<se<T>> > operator-(itpp::Vec< itpp::Mat<se<T>> >& a, itpp::Vec< itpp::Mat<se<T>> >& b){
    static itpp::Vec< itpp::Mat<se<T>> > out;
    _assign(out, a);
    _sub(out, b);
    return out;
}

template<class T, class A>
inline itpp::Vec< itpp::Mat<se<T>> > operator-(itpp::Vec< itpp::Mat<se<T>> >& a, A b){
    static itpp::Vec< itpp::Mat<se<T>> > out;
    _assign(out, a);
    _sub(out, b);
    return out;
}

template<class T, class A>
inline itpp::Vec< itpp::Mat<se<T>> > operator-(A a, itpp::Vec< itpp::Mat<se<T>> >& b){
    static itpp::Vec< itpp::Mat<se<T>> > out;
    _assign_minus(out, b);
    _add(out, a);
    return out;
}

// operation overloading for operator*
template<class T>
inline itpp::Vec< itpp::Mat<se<T>> > operator*(itpp::Vec< itpp::Mat<se<T>> >& a, itpp::Vec< itpp::Mat<se<T>> >& b){
    static itpp::Vec< itpp::Mat<se<T>> > out;
    _assign(out, a);
    _mpy(out, b);
    return out;
}
template<class T, class A>
inline itpp::Vec< itpp::Mat<se<T>> > operator*(itpp::Vec< itpp::Mat<se<T>> >& a, A b){
    static itpp::Vec< itpp::Mat<se<T>> > out;
    _assign(out, a);
    _mpy(out, (T)b);
    return out;
}
template<class T, class A>
inline itpp::Vec< itpp::Mat<se<T>> > operator*(A a, itpp::Vec< itpp::Mat<se<T>> >& b){
    static itpp::Vec< itpp::Mat<se<T>> > out;
    _assign(out, b);
    _mpy(out, a);
    return out;
}

// operation overloading for operator/
template<class T>
inline itpp::Vec< itpp::Mat<se<T>> > operator/(itpp::Vec< itpp::Mat<se<T>> >& a, itpp::Vec< itpp::Mat<se<T>> >& b){
    static itpp::Vec< itpp::Mat<se<T>> > out;
    _assign(out, a);
    _div(out, b);
    return out;
}
template<class T, class A>
inline itpp::Vec< itpp::Mat<se<T>> > operator/(itpp::Vec< itpp::Mat<se<T>> >& a, A b){
    static itpp::Vec< itpp::Mat<se<T>> > out;
    _assign(out, a);
    _div(out, b);
    return out;
}
template<class T, class A>
inline itpp::Vec< itpp::Mat<se<T>> > operator/(A a, itpp::Vec< itpp::Mat<se<T>> >& b){
    static itpp::Vec< itpp::Mat<se<T>> > out;
    _assign_frac(out, b);
    _mpy(out, a);
    return out;
}

}
#endif /* _SIG_OPER_H_ */
