/*
 * sig_oper.h
 *
 * Created on: Aug 16, 2017
 * Author: RS714
 */

#ifndef _SIG_OPER_H_
#define _SIG_OPER_H_

#include "sig_elm.h"
#include "sig_bulk.h"
#include <itpp/base/vec.h>

namespace SIG{

// out[k] = f(out[k], k) for every element, k = index in storage order
template<class T, class F>
inline void _update(itpp::Vec<se<T>>& out, F f){
    se<T>* const d = out._data();
    se_apply(d, out.size(), [=](int k){ return f(d[k].v, k); });
}

template<class T, class F>
inline void _update(itpp::Mat<se<T>>& out, F f){
    se<T>* const d = out._data();
    const int rows = out.rows(), cols = out.cols();
    if(se_dumping(d, rows * cols)){     // the dump is written row by row
        for(int r=0; r<rows; r++)
            for(int c=0; c<cols; c++)
                d[r + c*rows] = static_cast<T>(f(d[r + c*rows].v, r + c*rows));
    }
    else
        se_apply(d, rows * cols, [=](int k){ return f(d[k].v, k); });
}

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
    const T t = (T)b;
    _update(out, [=](const T& x, int){ return x + t; });
    return out;
}

template<class T, typename A>
inline itpp::Vec<se<T>>& operator+(A a, itpp::Vec<se<T>>& b){
    static itpp::Vec<se<T>> out;
    out = b;
    const T t = (T)a;
    _update(out, [=](const T& x, int){ return x + t; });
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
    const T t = (T)b;
    _update(out, [=](const T& x, int){ return x - t; });
    return out;
}

template<class T, class A>
inline itpp::Vec<se<T>>& operator-(A a, itpp::Vec<se<T>>& b){
    static itpp::Vec<se<T>> out;
    out.set_size(b.size(), false);
    const T t = static_cast<T>(a);
    const se<T>* const y = b._data();
    _update(out, [=](const T&, int k){ return t - y[k].v; });
    return out;
}

template<class T>
inline itpp::Vec<se<T>>& operator*(itpp::Vec<se<T>>& a, itpp::Vec<se<T>>& b){
    static itpp::Vec<se<T>> out;
    if(a.size() > b.size()){
        out = b;
        const se<T>* const y = a._data();
        _update(out, [=](const T& x, int k){ return x * y[k].v; });
    }else{
        out = a;
        const se<T>* const y = b._data();
        _update(out, [=](const T& x, int k){ return x * y[k].v; });
    }
    return out;
}

template<class T, class A>
inline itpp::Vec<se<T>>& operator*(itpp::Vec<se<T>>& a, A b){
    static itpp::Vec<se<T>> out;
    out = a;
    const T t = (T)b;
    _update(out, [=](const T& x, int){ return x * t; });
    return out;
}

template<class T, class A>
inline itpp::Vec<se<T>>& operator*(A a, itpp::Vec<se<T>>& b){
    static itpp::Vec<se<T>> out;
    out = b;
    const T t = (T)a;
    _update(out, [=](const T& x, int){ return x * t; });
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
        it_assert_debug(a.size() == b.size(), "operator/(): Wrong sizes");
        const se<T>* const x = a._data();
        const se<T>* const y = b._data();
        _update(out, [=](const T&, int k){ return x[k].v / y[k].v; });
    }
    return out;
}

template<class T, class A>
inline itpp::Vec<se<T>>& operator/(itpp::Vec<se<T>>& a, A b){
    static itpp::Vec<se<T>> out;
    out = a;
    const T t = (T)b;
    _update(out, [=](const T& x, int){ return x / t; });
    return out;
}

template<class T, class A>
inline itpp::Vec<se<T>>& operator/(A a, itpp::Vec<se<T>>& b){
    static itpp::Vec<se<T>> out;
    out.set_size(b.size(), false);
    const T t = static_cast<T>(a);
    const se<T>* const y = b._data();
    _update(out, [=](const T&, int k){ return t / y[k].v; });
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
    const T t = (T)b;
    _update(out, [=](const T& x, int){ return x + t; });
    return out;
}

template<class T, typename A>
inline itpp::Mat<se<T>>& operator+(A a, itpp::Mat<se<T>>& b){
    static itpp::Mat<se<T>> out;
    out = b;
    const T t = (T)a;
    _update(out, [=](const T& x, int){ return x + t; });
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
    const T t = (T)b;
    _update(out, [=](const T& x, int){ return x - t; });
    return out;
}

template<class T, class A>
inline itpp::Mat<se<T>>& operator-(A a, itpp::Mat<se<T>>& b){
    static itpp::Mat<se<T>> out(b.rows(), b.cols());
    if(out.rows() == b.rows() && out.cols() == b.cols()){
        const T t = static_cast<T>(a);
        const se<T>* const y = b._data();
        _update(out, [=](const T&, int k){ return t - y[k].v; });
    }
    else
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
    const T t = (T)a;
    _update(out, [=](const T& x, int){ return x * t; });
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
    const T t = (T)b;
    _update(out, [=](const T& x, int){ return x / t; });
    return out;
}

template<class T, class A>
inline itpp::Mat<se<T>>& operator/(A a, itpp::Mat<se<T>>& b){
    static itpp::Mat<se<T>> out(b.rows(), b.cols());
    if(out.rows() == b.rows() && out.cols() == b.cols()){
        const T t = static_cast<T>(a);
        const se<T>* const y = b._data();
        _update(out, [=](const T&, int k){ return t / y[k].v; });
    }
    else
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
    const T t = (T)in;
    for(int k=0; k<out.size(); k++)
        _update(out[k], [=](const T& x, int){ return x * t; });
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
