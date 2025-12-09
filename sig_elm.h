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
    struct lazy_val {
        mutable T data{};
        mutable uint32_t local_epoch{0};
        uint32_t* global_epoch{nullptr};
        T* reset_ptr{nullptr};

        lazy_val() = default;
        template<class A>
        explicit lazy_val(A in){ data = static_cast<T>(in); }

        void bind(uint32_t* epoch_ptr, T* reset_val_ptr){
            global_epoch = epoch_ptr;
            reset_ptr = reset_val_ptr;
        }

        inline void ensure() const {
            if (global_epoch && local_epoch != *global_epoch) {
                data = reset_ptr ? *reset_ptr : T{};
                local_epoch = *global_epoch;
            }
        }

        operator T() const {
            ensure();
            return data;
        }

        lazy_val& operator=(const T& in){
            ensure();
            data = in;
            return *this;
        }

        template<class A>
        lazy_val& operator+=(A in){
            ensure();
            data += static_cast<T>(in);
            return *this;
        }
        template<class A>
        lazy_val& operator-=(A in){
            ensure();
            data -= static_cast<T>(in);
            return *this;
        }
        template<class A>
        lazy_val& operator*=(A in){
            ensure();
            data *= static_cast<T>(in);
            return *this;
        }
        template<class A>
        lazy_val& operator/=(A in){
            ensure();
            data /= static_cast<T>(in);
            return *this;
        }

        // Accessors for complex<T>
        auto real() const {
            ensure();
            return data.real();
        }
        auto imag() const {
            ensure();
            return data.imag();
        }

        template<class A>
        friend T operator+(const lazy_val& lv, A b){
            lv.ensure();
            return lv.data + static_cast<T>(b);
        }
        template<class A>
        friend T operator+(A a, const lazy_val& lv){
            lv.ensure();
            return static_cast<T>(a) + lv.data;
        }
        friend T operator+(const lazy_val& a, const lazy_val& b){
            a.ensure(); b.ensure();
            return a.data + b.data;
        }

        template<class A>
        friend T operator-(const lazy_val& lv, A b){
            lv.ensure();
            return lv.data - static_cast<T>(b);
        }
        template<class A>
        friend T operator-(A a, const lazy_val& lv){
            lv.ensure();
            return static_cast<T>(a) - lv.data;
        }
        friend T operator-(const lazy_val& a, const lazy_val& b){
            a.ensure(); b.ensure();
            return a.data - b.data;
        }

        template<class A>
        friend T operator*(const lazy_val& lv, A b){
            lv.ensure();
            return lv.data * static_cast<T>(b);
        }
        template<class A>
        friend T operator*(A a, const lazy_val& lv){
            lv.ensure();
            return static_cast<T>(a) * lv.data;
        }
        friend T operator*(const lazy_val& a, const lazy_val& b){
            a.ensure(); b.ensure();
            return a.data * b.data;
        }

        template<class A>
        friend T operator/(const lazy_val& lv, A b){
            lv.ensure();
            return lv.data / static_cast<T>(b);
        }
        template<class A>
        friend T operator/(A a, const lazy_val& lv){
            lv.ensure();
            return static_cast<T>(a) / lv.data;
        }
        friend T operator/(const lazy_val& a, const lazy_val& b){
            a.ensure(); b.ensure();
            return a.data / b.data;
        }

        friend inline std::ostream& operator<<(std::ostream& os, const lazy_val& lv){
            lv.ensure();
            os << lv.data;
            return os;
        }
    };

private:
    sig_op<T>* _op;

public:
    lazy_val v;

    const sig_op<T>& op() const {
        return *_op;
    }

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

    void bind_epoch(uint32_t* epoch_ptr, T* reset_val_ptr){
        v.bind(epoch_ptr, reset_val_ptr);
    }

    const fx_t& get_fx() const{
        return _op->get_fx();
    }

    template<class A>
    se& operator=(A in){
        v = (T)in;
        if(_op){
            v.ensure();
            _op->assign(v.data);
        }
        return *this;
    }

    template<class A>
    se& operator=(se<A>& in){
        return operator=(in.v);
    }

    template<class A>
    se& operator+=(A in){
        v += (T)in;
        if(_op){
            v.ensure();
            _op->assign(v.data);
        }
        return *this;
    }
    template<class A>
    se& operator+=(se<A>& in){
        return operator+=(in.v);
    }
    template<class A>
    se& operator-=(A in){
        v -= (T)in;
        if(_op){
            v.ensure();
            _op->assign(v.data);
        }
        return *this;
    }
    template<class A>
    se& operator-=(se<A>& in){
        return operator-=(in.v);
    }
    template<class A>
    se& operator*=(A in){
        v *= (T)in;
        if(_op){
            v.ensure();
            _op->assign(v.data);
        }
        return *this;
    }
    template<class A>
    se& operator*=(se<A>& in){
        return operator*=(in.v);
    }
    template<class A>
    se& operator/=(A in){
        v /= (T)in;
        if(_op){
            v.ensure();
            _op->assign(v.data);
        }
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
