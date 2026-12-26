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

namespace SIG{

inline int idx(int r, int c, int l, int Row, int Col){
    return c + (l * Row + r) * Col;
}
inline int idx(int r, int c, int Col){
    return c + r * Col;
}

template<class S>
void _alloc(std::vector<S>& v, int len){
    v.assign(len, S());
}

template<class S, class A>
inline void _set(S& x, A y){
    x.set(y);
}

template<class S, class A>
inline void _set(itpp::Vec<S>& v, A x){
    S* const d = v._data();
    for(int k = 0; k < v.size(); ++k)
        d[k].set(x);
}

template<class S, class A>
inline void _set(itpp::Mat<S>& v, A x){
    S* const d = v._data();
    const int n = v.rows() * v.cols();
    for(int k = 0; k < n; ++k)
        d[k].set(x);
}

template<class S, class A>
inline void _set(itpp::Vec<itpp::Mat<S>>& v, A x){
    for(int l = 0; l < v.size(); ++l)
        _set(v[l], x);
}

// Attach the formats in x to the elements of v.  x holds either one entry for
// all the elements or one entry per element.
template<class S, class A>
inline void _set(itpp::Vec<S>& v, std::vector<A>& x){
    const bool shared = x.size() == 1;
    for(int k = 0; k < v.size(); ++k)
        v[k].set(x[shared ? 0 : k]);
}

template<class S, class A>
inline void _set(itpp::Mat<S>& v, std::vector<A>& x){
    const bool shared = x.size() == 1;
    for(int c = 0; c < v.cols(); ++c)
        for(int r = 0; r < v.rows(); ++r)
            v(r,c).set(x[shared ? 0 : idx(r, c, v.cols())]);
}

template<class S, class A>
inline void _set(itpp::Vec<itpp::Mat<S>>& v, std::vector<A>& x){
    const bool shared = x.size() == 1;
    for(int l = 0; l < v.size(); ++l)
        for(int c = 0; c < v[0].cols(); ++c)
            for(int r = 0; r < v[0].rows(); ++r)
                v(l)(r,c).set(x[shared ? 0 : idx(r,c,l, v[0].rows(), v[0].cols())]);
}


template<class T>
class sig_base{
    par_t _ctrl;
    sig_fx<T> _fx;
    std::vector<sig_file<T>> _file;
    std::vector<sig_op<T>> _op;     // one for all elements, or one per element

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
};

template<class T>
class sig : public sig_base<T>{
    T reset_val;
public:
    se<T> v;
    sig():reset_val(0){}

    void set_reset_val(T in){ reset_val = in; }
    void reset(){ v.v = reset_val; }
    void reset(T val){ v.v = val; }
    void ones(){ _set(v, 1); }
    void zeros(){ _set(v, 0); }

    void set(par_t p){
        if(p.dim.d != 0){
            it_error(p.name.module + ":" + p.name.node + " binding size error");
        }
        this->set_par(p);
        v.set(this->op()[0]);
        reset();
    }

    sig<T>& operator=(const T in){
        v = in;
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

    void _fill(const T& value){
        se_set_raw(v._data(), v.size(), value);
    }

public:
    itpp::Vec<se<T>> v;
    sa():reset_val(0){}

    void set_reset_val(T in){ reset_val = in; }
    void reset(){ _fill(reset_val); }
    void reset(T val){ _fill(val); }
    void ones(){ _set(v, 1); }
    void zeros(){ _set(v, 0); }

    void set(par_t p){
        if(p.dim.d != 1){
            it_error(p.name.module + ":" + p.name.node + " binding size error");
        }

        this->set_par(p);
        v.set_size(this->size(), false);
        _set(v, this->op());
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
        it_assert_debug(in.length() <= v.size(), "sa::operator=(): Wrong size");
        const T* const x = in._data();
        se_apply(v._data(), in.length(), [=](int l){ return x[l]; });
        return *this;
    }

    sa<T>& operator=(const sa<T>& in){
        return operator=(in.v);
    }
};

template<class T>
class sb : public sig_base<T>{
    T reset_val;

    void _fill(const T& value){
        const int rows = this->row();
        const int cols = this->col();
        if(v.rows() == rows && v.cols() == cols){
            se_set_raw(v._data(), rows * cols, value);
            return;
        }
        for(int r = 0; r < rows; ++r){
            for(int c = 0; c < cols; ++c){
                v(r,c).v = value;
            }
        }
    }

public:
    itpp::Mat<se<T>> v;
    sb():reset_val(0){}

    void set_reset_val(T in){ reset_val = in; }
    void reset(){ _fill(reset_val); }
    void reset(T val){ _fill(val); }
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
        const int n = in.rows() * in.cols();
        if(v.rows() == in.rows() && v.cols() == in.cols() && !se_dumping(v._data(), n)){
            const T* const x = in._data();
            se_apply(v._data(), n, [=](int k){ return x[k]; });
            return *this;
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
    void reset(){ _set(v, reset_val); }
    void reset(T val){ _set(v, val); }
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
