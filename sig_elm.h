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
public:
    T v;

private:
    // Keep the numeric payload first. Copies of se keep the original
    // binding, while numerical assignments always use the target binding.
    sig_op<T>* _op = nullptr;

    SIG_HOT_INLINE se& store(T value) {
        if constexpr (std::is_same_v<T, std::complex<double>>) {
            v = _op ? _op->apply(value) : value;
        } else {
            v = value;
            if (_op) _op->assign(v);
        }
        return *this;
    }

public:
    const sig_op<T>& op() const { return *_op; }
    const sig_op<T>* binding() const { return _op; }

    se() : v(0) {}

    template<class A>
    se(se<A>&& a) : v((T)a.v) {}

    template<class A>
    se(A in) : v(in) {}

    void set(T in){ v = in; }

    void set(sig_op<T>& op){
        _op = &op;
    }

    const fx_t& get_fx() const{
        return _op->get_fx();
    }

    template<class A>
    SIG_HOT_INLINE se& operator=(A in){
        return store((T)in);
    }

    template<class A>
    se& operator=(se<A>& in){
        return operator=(in.v);
    }

    template<class A>
    SIG_HOT_INLINE se& operator+=(A in){
        return store(v + (T)in);
    }
    template<class A>
    se& operator+=(se<A>& in){
        return operator+=(in.v);
    }
    template<class A>
    SIG_HOT_INLINE se& operator-=(A in){
        return store(v - (T)in);
    }
    template<class A>
    se& operator-=(se<A>& in){
        return operator-=(in.v);
    }
    template<class A>
    SIG_HOT_INLINE se& operator*=(A in){
        return store(v * (T)in);
    }
    template<class A>
    se& operator*=(se<A>& in){
        return operator*=(in.v);
    }
    template<class A>
    SIG_HOT_INLINE se& operator/=(A in){
        return store(v / (T)in);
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
