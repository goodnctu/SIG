/*
 * sig_vec.h
 *
 * Created on: Dec 28, 2018
 * Author: kchun
 */

#ifndef _SIG_VEC_H_
#define _SIG_VEC_H_

#include "sig_oper.h"
#include <assert.h>     // TODO be del
#include <algorithm>    // TODO be del
#include <vector>
#include <thread>
#include <cstdint>

namespace SIG{

inline int idx(int r, int c, int l, int Row, int Col){
    return c + (l * Row + r) * Col;
}
inline int idx(int r, int c, int Col){
    return c + r * Col;
}

template<class S>
void _alloc(std::vector<S>& v, int len){
    S s;
    v.clear();
    v.reserve(len);
    for(int k = 0; k < len; ++k)
        v.push_back(s);
}

template<class S, class A>
inline void _set(S& x, A y){
    x.set(y);
}

template<class S, class A>
inline void _set(itpp::Vec<S>& v, A x){
    for(int k = 0; k < v.size(); ++k)
        v[k].set(x);
}

template<class S, class A>
inline void _set(itpp::Vec<S>& v, std::vector<A>& x){
    for(int k = 0; k < v.size(); ++k)
        v[k].set(x[k]);
}


template<class S, class A>
inline void _set(itpp::Mat<S>& v, A x){
    for(int r = 0; r < v.rows(); ++r)
        for(int c = 0; c < v.cols(); ++c)
            v(r,c).set(x);
}

template<class S, class A>
inline void _set(itpp::Mat<S>& v, std::vector<A>& x){
    for(int r = 0; r < v.rows(); ++r)
        for(int c = 0; c < v.cols(); ++c)
            v(r,c).set(x[idx(r, c, v.cols())]);
}

template<class S, class A>
inline void _set(itpp::Vec<itpp::Mat<S>>& v, A x){
    for(int l = 0; l < v.size(); ++l)
        for(int r = 0; r < v[0].rows(); ++r)
            for(int c = 0; c < v[0].cols(); ++c)
                v[0](r,c).set(x);
}

template<class S, class A>
inline void _set(itpp::Vec<itpp::Mat<S>>& v, std::vector<A>& x){
    for(int l = 0; l < v.size(); ++l)
        for(int r = 0; r < v[0].rows(); ++r)
            for(int c = 0; c < v[0].cols(); ++c)
                v(l)(r,c).set(x[idx(r,c,l, v[0].rows(), v[0].cols())]);
}

// Bind epoch/reset pointers for lazy reset
template<class T>
inline void _bind_epoch(se<T>& s, uint32_t* epoch_ptr, T* reset_ptr){
    s.bind_epoch(epoch_ptr, reset_ptr);
}

template<class T>
inline void _bind_epoch(itpp::Vec<se<T>>& v, uint32_t* epoch_ptr, T* reset_ptr){
    for(int k = 0; k < v.size(); ++k)
        _bind_epoch(v[k], epoch_ptr, reset_ptr);
}

template<class T>
inline void _bind_epoch(itpp::Mat<se<T>>& v, uint32_t* epoch_ptr, T* reset_ptr){
    for(int r = 0; r < v.rows(); ++r)
        for(int c = 0; c < v.cols(); ++c)
            _bind_epoch(v(r,c), epoch_ptr, reset_ptr);
}

template<class T>
inline void _bind_epoch(itpp::Vec<itpp::Mat<se<T>>>& v, uint32_t* epoch_ptr, T* reset_ptr){
    for(int l = 0; l < v.size(); ++l)
        for(int r = 0; r < v[0].rows(); ++r)
            for(int c = 0; c < v[0].cols(); ++c)
                _bind_epoch(v(l)(r,c), epoch_ptr, reset_ptr);
}


template<class T>
class sig_base{
    par_t _ctrl;
    sig_fx<T> _fx;
    std::vector<sig_file<T>> _file;
    std::vector<sig_op<T>> _op;
    uint32_t _epoch = 1;
    T _reset_val{};

    void _regular_dump();
    void _alloc_file();
    void _set_file_op();
    void _set_file_name(const std::string node);

public:
    virtual ~sig_base() = default;
    virtual void reset() {}

    const int size() const { return _ctrl.dim.l; }    // used in output operator
    const int col() const { return _ctrl.dim.c; }
    const int row() const { return _ctrl.dim.r; }
    const int dim() const { return _ctrl.dim.d; }
    const dim_t dims() const { return _ctrl.dim; }

    void set_par(par_t p);
    void apply_par();
    par_t& par() { return _ctrl; }
    std::vector<sig_op<T>>& op() { return _op; }

    void clear_WBuf();
    void flush();   // dump buffer
    void drop();    // dump buffer with clean flag
    void buf_push(const bool& en);

    uint32_t* epoch_ptr(){ return &_epoch; }
    T* reset_ptr(){ return &_reset_val; }
    void bump_epoch(const T& val){ _reset_val = val; ++_epoch; }
    void bump_epoch(){ ++_epoch; }
};

template<class T>
class sig : public sig_base<T>{
    T reset_val;
public:
    se<T> v;
    sig():reset_val(0){}

    void set_reset_val(T in){ reset_val = in; }
    void reset(){ this->bump_epoch(reset_val); }
    void reset(T val){ reset_val = val; this->bump_epoch(reset_val); }
    void ones(){ _set(v, 1); }
    void zeros(){ _set(v, 0); }

    void set(par_t p){
        if(p.dim.d != 0){
            it_error(p.name.module + ":" + p.name.node + " binding size error");
        }
        this->set_par(p);
        v.set(this->op()[0]);
        _bind_epoch(v, this->epoch_ptr(), this->reset_ptr());
        reset();
    }

    sig<T>& operator=(const T in){
        v = in;
        return *this;
    }

    sig<T>& operator=(const typename se<T>::lazy_val& in){
        v = static_cast<T>(in);
        return *this;
    }

    sig<T>& operator=(const se<T>& in){
        v.v = in.v;
        return *this;
    }

    sig<T>& operator=(const sig<T>& in){
        v.v = in.v.v;
        return *this;
    }

    operator T(){ return v.v; }
};

template<class T>
class sa : public sig_base<T>{
    T reset_val;

public:
    itpp::Vec<se<T>> v;
    sa():reset_val(0){}

    void set_reset_val(T in){ reset_val = in; }
    void reset(){ this->bump_epoch(reset_val); }
    void reset(T val){ reset_val = val; this->bump_epoch(reset_val); }
    void ones(){ _set(v, 1); }
    void zeros(){ _set(v, 0); }

    void set(par_t p){
        if(p.dim.d != 1){
            it_error(p.name.module + ":" + p.name.node + " binding size error");
        }

        this->set_par(p);
        v.set_size(this->size(), false);
        _set(v, this->op());
        _bind_epoch(v, this->epoch_ptr(), this->reset_ptr());
        reset();
    }

    sa<T>& operator=(const T in){
        v = in;
        return *this;
    }

    sa<T>& operator=(const se<T>& in){
        v = in.v;
        return *this;
    }

    sa<T>& operator=(const itpp::Vec<se<T>>& in){
        v = in;
        return *this;
    }

    sa<T>& operator=(const itpp::Vec<T>& in){
        if(this->size() != in.length()){
            v.set_size(this->par().dim.l, false);
            _set(v, this->op());
        }
        for(int l = 0; l < in.length(); ++l)
            v[l] = in[l];
        return *this;
    }

    sa<T>& operator=(const sa<T>& in){
        return operator=(in.v);
    }
};

template<class T>
class sb : public sig_base<T>{
    T reset_val;

public:
    itpp::Mat<se<T>> v;
    sb():reset_val(0){}

    void set_reset_val(T in){ reset_val = in; }
    void reset(){ this->bump_epoch(reset_val); }
    void reset(T val){ reset_val = val; this->bump_epoch(reset_val); }
    void ones(){ _set(v, 1); }
    void zeros(){ _set(v, 0); }
    void eye(){
        _set(v, 0);
        for(int l = 0; l < std::min(this->row(), this->col()); ++l)
            v(l,l) = 1;
    }

    void set(par_t p){
        if(p.dim.d != 2){
            it_error(p.name.module + ":" + p.name.node + " binding size error");
        }

        this->set_par(p);
        v.set_size(p.dim.r, p.dim.c, false);
        _set(v, this->op());
        _bind_epoch(v, this->epoch_ptr(), this->reset_ptr());
        reset();
    }

    sb<T>& operator=(const T in){
        v = in;
        return *this;
    }
    sb<T>& operator=(const itpp::Mat<se<T>>& in){
        v = in;
        return *this;
    }
    sb<T>& operator=(const itpp::Mat<T>& in){
        assert(this->row() == in.rows());
        if(this->col() < in.cols()){
            v.set_size(in.rows(), in.cols(), false);
            _set(v, this->op());
        }
        for(int r = 0; r < in.rows(); ++r)
            for(int c = 0; c < in.cols(); ++c)
                v(r,c) = in(r,c);
        return *this;
    }

    sb<T>& operator=(const sb<T>& in){
        return operator=(in.v);
    }
};

template<class T>
class sc : public sig_base<T>{
    T reset_val;

public:
    itpp::Vec<itpp::Mat<se<T>>> v;
    sc():reset_val(0){}

    void set_reset_val(T in){ reset_val = in; }
    void reset(){ this->bump_epoch(reset_val); }
    void reset(T val){ reset_val = val; this->bump_epoch(reset_val); }
    void ones(){
        for (int k = 0; k < this->size(); ++k)
            _set(v[k], 1);
    }
    void zeros(){
        for (int k = 0; k < this->size(); ++k)
            _set(v[k], 0);
    }
    void eye(){
        for(int k = 0; k < this->size(); ++k)
            for(int l = 0; l < std::min(this->row(), this->col()); ++l)
                _set(v[k](l,l), 0);
    }

    void set(par_t p){
        if(p.dim.d != 3){
            it_error(p.name.module + ":" + p.name.node + " binding size error");
        }
        this->set_par(p);
        v.set_size(p.dim.l, false);
        for(int l = 0; l < v.size(); ++l)
            v[l].set_size(p.dim.r, p.dim.c, false);
        _set(v, this->op());
        _bind_epoch(v, this->epoch_ptr(), this->reset_ptr());
        this->reset();
    }

    sc<T>& operator=(const T in){
        for(int l = 0; l < this->size(); ++l)
            v(l) = in;
        return *this;
    }

    sc<T>& operator=(const itpp::Vec<itpp::Mat<se<T>>>& in){
        for(int l = 0; l < this->size(); ++l)
            v(l) = in(l);
        return *this;
    }

    sc<T>& operator=(const sc<T>& in){
        return operator=(in.v);
    }
};

// ========== operator overloads for sa/sb/sc arithmetic ==========

// sa addition operator overload
template<class T, class A>
inline itpp::Vec<se<T>>& operator+(sa<T>& a, sa<T>& b){
    return operator+(a.v, b.v);
}
template<class T, class A>
inline itpp::Vec<se<T>>& operator+(sa<T>& a, A b){
    return operator+(a.v, b);
}
template<class T, class A>
inline itpp::Vec<se<T>>& operator+(A a, sa<T>& b){
    return operator+(a, b.v);
}

// complete sa subtraction operator overload
template<class T, class A>
inline itpp::Vec<se<T>>& operator-(sa<T>& a, sa<T>& b){
    return operator-(a.v, b.v);
}
template<class T, class A>
inline itpp::Vec<se<T>>& operator-(sa<T>& a, A b){
    return operator-(a.v, b);
}
template<class T, class A>
inline itpp::Vec<se<T>>& operator-(A a, sa<T>& b){
    return operator-(a, b.v);
}

// complete sa multiplication operator overload
template<class T, class A>
inline itpp::Vec<se<T>>& operator*(sa<T>& a, sa<T>& b){
    return operator*(a.v, b.v);
}
template<class T, class A>
inline itpp::Vec<se<T>>& operator*(sa<T>& a, A b){
    return operator*(a.v, b);
}
template<class T, class A>
inline itpp::Vec<se<T>>& operator*(A a, sa<T>& b){
    return operator*(a, b.v);
}

// complete sa division operator overload
template<class T, class A>
inline itpp::Vec<se<T>>& operator/(sa<T>& a, sa<T>& b){
    return operator/(a.v, b.v);
}
template<class T, class A>
inline itpp::Vec<se<T>>& operator/(sa<T>& a, A b){
    return operator/(a.v, b);
}
template<class T, class A>
inline itpp::Vec<se<T>>& operator/(A a, sa<T>& b){
    return operator/(a, b.v);
}

// complete sb addition operator overload
template<class T, class A>
inline itpp::Mat<se<T>>& operator+(sb<T>& a, sb<T>& b){
    return operator+(a.v, b.v);
}
template<class T, class A>
inline itpp::Mat<se<T>>& operator+(sb<T>& a, A b){
    return operator+(a.v, b);
}
template<class T, class A>
inline itpp::Mat<se<T>>& operator+(A a, sb<T>& b){
    return operator+(a, b.v);
}

// complete sb subtraction operator overload
template<class T, class A>
inline itpp::Mat<se<T>>& operator-(sb<T>& a, sb<T>& b){
    return operator-(a.v, b.v);
}
template<class T, class A>
inline itpp::Mat<se<T>>& operator-(sb<T>& a, A b){
    return operator-(a.v, b);
}
template<class T, class A>
inline itpp::Mat<se<T>>& operator-(A a, sb<T>& b){
    return operator-(a, b.v);
}

// complete sb multiplication operator overload
template<class T, class A>
inline itpp::Mat<se<T>>& operator*(sb<T>& a, sb<T>& b){
    return operator*(a.v, b.v);
}
template<class T, class A>
inline itpp::Mat<se<T>>& operator*(sb<T>& a, A b){
    return operator*(a.v, b);
}
template<class T, class A>
inline itpp::Mat<se<T>>& operator*(A a, sb<T>& b){
    return operator*(a, b.v);
}

// complete sb division operator overload
template<class T, class A>
inline itpp::Mat<se<T>>& operator/(sb<T>& a, sb<T>& b){
    return operator/(a.v, b.v);
}
template<class T, class A>
inline itpp::Mat<se<T>>& operator/(sb<T>& a, A b){
    return operator/(a.v, b);
}
template<class T, class A>
inline itpp::Mat<se<T>>& operator/(A a, sb<T>& b){
    return operator/(a, b.v);
}

// complete sc addition operator overload
template<class T, class A>
inline itpp::Vec<itpp::Mat<se<T>>>& operator+(sc<T>& a, sc<T>& b){
    return operator+(a.v, b.v);
}
template<class T, class A>
inline itpp::Vec<itpp::Mat<se<T>>>& operator+(sc<T>& a, A b){
    return operator+(a.v, b);
}
template<class T, class A>
inline itpp::Vec<itpp::Mat<se<T>>>& operator+(A a, sc<T>& b){
    return operator+(a, b.v);
}

// complete sc subtraction operator overload
template<class T, class A>
inline itpp::Vec<itpp::Mat<se<T>>>& operator-(sc<T>& a, sc<T>& b){
    return operator-(a.v, b.v);
}
template<class T, class A>
inline itpp::Vec<itpp::Mat<se<T>>>& operator-(sc<T>& a, A b){
    return operator-(a.v, b);
}
template<class T, class A>
inline itpp::Vec<itpp::Mat<se<T>>>& operator-(A a, sc<T>& b){
    return operator-(a, b.v);
}

// complete sc multiplication operator overload
template<class T, class A>
inline itpp::Vec<itpp::Mat<se<T>>>& operator*(sc<T>& a, sc<T>& b){
    return operator*(a.v, b.v);
}
template<class T, class A>
inline itpp::Vec<itpp::Mat<se<T>>>& operator*(sc<T>& a, A b){
    return operator*(a.v, b);
}
template<class T, class A>
inline itpp::Vec<itpp::Mat<se<T>>>& operator*(A a, sc<T>& b){
    return operator*(a, b.v);
}

// complete sc division operator overload
template<class T, class A>
inline itpp::Vec<itpp::Mat<se<T>>>& operator/(sc<T>& a, sc<T>& b){
    return operator/(a.v, b.v);
}
template<class T, class A>
inline itpp::Vec<itpp::Mat<se<T>>>& operator/(sc<T>& a, A b){
    return operator/(a.v, b);
}
template<class T, class A>
inline itpp::Vec<itpp::Mat<se<T>>>& operator/(A a, sc<T>& b){
    return operator/(a, b.v);
}

// Declaration of input and output streams for sig/sa/sb/sc
template<class T>
inline std::ostream& operator<<(std::ostream& os, const se<T>& a){
    os << a.v;
    return os;
}
template<class T>
inline std::ostream& operator<<(std::ostream& os, const sig<T>& s){
    os << s.v.v;
    return os;
}
template<class T>
inline std::ostream& operator<<(std::ostream& os, const sa<T>& s){
    os << "[ " << s.v[0].v;
    for(int t = 1; t < s.size(); ++t)
        os << ", " << s.v[t].v;
    os << " ]";
    return os;
}

template<class T>
inline std::ostream& operator<<(std::ostream& os, const sb<T>& s){
    os << "[ ";
    for(int r = 0; r < s.row(); ++r){
        os << std::endl << s.v(r,0).v;
        for(int c = 1; c < s.col(); ++c)
            os << ", " << s.v(r,c).v;
        os << ";";
    }
    os << " ]";
    return os;
}

template<class T>
inline std::ostream& operator<<(std::ostream& os, const sc<T>& s){
    for(int l = 0; l < s.size(); ++l){
        os << std::endl << l << ":" << "[ ";
        for(int r = 0; r < s.row(); ++r){
            os << std::endl << s.v(l)(r,0).v;
            for(int c = 1; c < s.col(); ++c)
                os << ", " << s.v(l)(r,c).v;
            os << ";";
        }
        os << " ]";
    }   
    return os;
}

// Type definitions of sx_b, sx_i, sx_f, sx_c, sx_ui, sx_ui64
typedef sig<bool>          sig_b;
typedef sig<int>           sig_i;
typedef sig<double>        sig_f;
typedef sig<std::complex<double>> sig_c;
typedef sig<unsigned int>   sig_ui;
typedef sig<uint64_t>      sig_ui64;

typedef sa<bool>           sa_b;
typedef sa<int>            sa_i;
typedef sa<double>         sa_f;
typedef sa<std::complex<double>> sa_c;
typedef sa<unsigned int>   sa_ui;
typedef sa<uint64_t>       sa_ui64;

typedef sb<bool>           sb_b;
typedef sb<int>            sb_i;
typedef sb<double>         sb_f;
typedef sb<std::complex<double>> sb_c;

typedef sc<bool>           sc_b;
typedef sc<int>            sc_i;
typedef sc<double>         sc_f;
typedef sc<std::complex<double>> sc_c;

} // namespace SIG

#endif /* _SIG_VEC_H_ */
