/*
 * SIGx.h
 *
 * Created on: Aug 18, 2017
 * Author: kchun
 */

#ifndef _SIG_ELM_H_
#define _SIG_ELM_H_

#include "sig_op.h"

namespace SIG{

template<class T>
class se {
    sig_op<T>* _op;

public:
    T v;

    const sig_op<T>& op() const {
        return *_op;
    }

    // format attached to this element, NULL if none
    sig_op<T>* op_ptr() const { return _op; }

    se() : _op(NULL), v(0) {}

    template<class A>
    se(se<A>&& a){
        v = (T)a.v;
        if(static_cast<void*>(this) != static_cast<void*>(&a))
            _op = NULL;
    }

    template<class A>
    se(A in) : _op(NULL), v(in) {}

    void set(T in){ v = in; }

    void set(sig_op<T>& op){
        _op = &op;
    }

    const fx_t& get_fx() const{
        return _op->get_fx();
    }

    template<class A>
    se& operator=(A in){
        v = (T)in;
        if(_op)
            _op->assign(v);
        return *this;
    }

    template<class A>
    se& operator=(se<A>& in){
        return operator=(in.v);
    }

    template<class A>
    se& operator+=(A in){
        v += (T)in;
        if(_op)
            _op->assign(v);
        return *this;
    }
    template<class A>
    se& operator+=(se<A>& in){
        return operator+=(in.v);
    }
    template<class A>
    se& operator-=(A in){
        v -= (T)in;
        if(_op)
            _op->assign(v);
        return *this;
    }
    template<class A>
    se& operator-=(se<A>& in){
        return operator-=(in.v);
    }
    template<class A>
    se& operator*=(A in){
        v *= (T)in;
        if(_op)
            _op->assign(v);
        return *this;
    }
    template<class A>
    se& operator*=(se<A>& in){
        return operator*=(in.v);
    }
    template<class A>
    se& operator/=(A in){
        v /= (T)in;
        if(_op)
            _op->assign(v);
        return *this;
    }
    template<class A>
    se& operator/=(se<A>& in){
        return operator/=(in.v);
    }
    T operator-() const { return -v; }
};

// ===== Arithmetic Operators =====

template<class T, class A>
inline T operator+(se<T>& a, A b){
    return a.v + (T)b;
}

template<class T, class A>
inline T operator+(A a, se<T>& b){
    return (T)a + b.v;
}

template<class T, class A>
inline T operator+(se<T>& a, se<A>& b){
    return a.v + (T)b.v;
}

template<class T, class A>
inline T operator-(se<T>& a, A b){
    return a.v - (T)b;
}

template<class T, class A>
inline T operator-(A a, se<T>& b){
    return (T)a - b.v;
}

template<class T, class A>
inline T operator-(se<T>& a, se<A>& b){
    return a.v - (T)b.v;
}

template<class T, class A>
inline T operator*(se<T>& a, A b){
    return a.v * (T)b;
}

template<class T, class A>
inline T operator*(A a, se<T>& b){
    return (T)a * b.v;
}

template<class T, class A>
inline T operator*(se<T>& a, se<A>& b){
    return a.v * (T)b.v;
}

template<class T, class A>
inline T operator/(se<T>& a, A b){
    return a.v / (T)b;
}

template<class T, class A>
inline T operator/(A a, se<T>& b){
    return (T)a / b.v;
}

template<class T, class A>
inline T operator/(se<T>& a, se<A>& b){
    return a.v / (T)b.v;
}

// ===== Comparison Operators (commented out) =====

// template<class T, class A> inline bool operator==(se<T>& a, A b){ return a.v == (T)b; }
// template<class T, class A> inline bool operator==(A a, se<T>& b){ return (T)a == b.v; }
// template<class T, class A> inline bool operator==(se<T>& a, se<A>& b){ return a.v == (T)b.v; }

// template<class T, class A> inline bool operator!=(se<T>& a, A b){ return a.v != (T)b; }
// template<class T, class A> inline bool operator!=(A a, se<T>& b){ return (T)a != b.v; }
// template<class T, class A> inline bool operator!=(se<T>& a, se<A>& b){ return a.v != (T)b.v; }

} // namespace SIG
#endif /* _SIG_ELM_H_ */
