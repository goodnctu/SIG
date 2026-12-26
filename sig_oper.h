/*
 * sig_oper.h
 *
 * Created on: Aug 16, 2017
 * Author: RS714
 */

#ifndef _SIG_OPER_H_
#define _SIG_OPER_H_

#include "sig_batch.h"
#include <functional>
#include <itpp/base/vec.h>
#include <itpp/base/mat.h>

// Keep IT++ bounds checks. Move construction of the diagnostic strings
// out of the accessors so the common index calculation stays in the loop.
namespace SIG::detail {
using ComplexElement = se<std::complex<double>>;
SIG_NOINLINE inline void bad_index(const char* message) {
    it_assert(false, message);
}
} // namespace SIG::detail

namespace itpp {
template<> SIG_HOT_INLINE SIG::detail::ComplexElement&
Vec<SIG::detail::ComplexElement>::operator[](int i) {
#ifndef NDEBUG
    if (!in_range(i)) SIG::detail::bad_index("Vec<>::operator[]: Index out of range");
#endif
    return _data()[i];
}
template<> SIG_HOT_INLINE const SIG::detail::ComplexElement&
Vec<SIG::detail::ComplexElement>::operator[](int i) const {
#ifndef NDEBUG
    if (!in_range(i)) SIG::detail::bad_index("Vec<>::operator[]: Index out of range");
#endif
    return _data()[i];
}
template<> SIG_HOT_INLINE SIG::detail::ComplexElement&
Mat<SIG::detail::ComplexElement>::operator()(int r, int c) {
#ifndef NDEBUG
    if (!in_range(r, c)) SIG::detail::bad_index("Mat<>::operator(): Indexing out of range");
#endif
    return _data()[r + c * rows()];
}
template<> SIG_HOT_INLINE const SIG::detail::ComplexElement&
Mat<SIG::detail::ComplexElement>::operator()(int r, int c) const {
#ifndef NDEBUG
    if (!in_range(r, c)) SIG::detail::bad_index("Mat<>::operator(): Indexing out of range");
#endif
    return _data()[r + c * rows()];
}
} // namespace itpp

namespace SIG{

template<class T>
inline itpp::Vec<se<T>>& operator+(itpp::Vec<se<T>>& a, itpp::Vec<se<T>>& b){
    static itpp::Vec<se<T>> out;
    out = a;
    if (out.size() == b.size() &&
        detail::combine_batch(out._data(), b._data(), out.size(), std::plus<T>{}))
        return out;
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
    if (out.size() == b.size() &&
        detail::combine_batch(out._data(), b._data(), out.size(), std::minus<T>{}))
        return out;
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
        if (detail::combine_batch(out._data(), a._data(), out.size(), std::multiplies<T>{}))
            return out;
        for(int k=0; k<out.size(); k++)
            out[k] *= a[k];
    }else{
        out = a;
        if (detail::combine_batch(out._data(), b._data(), out.size(), std::multiplies<T>{}))
            return out;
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

template<class T, typename A = T>
inline itpp::Mat<se<T>>& operator+(itpp::Mat<se<T>>& a, itpp::Mat<se<T>>& b){
    static itpp::Mat<se<T>> out;
    out = a;
    if (out.rows() == b.rows() && out.cols() == b.cols() &&
        detail::combine_batch(out._data(), b._data(), out.size(), std::plus<T>{}))
        return out;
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
    if (out.rows() == b.rows() && out.cols() == b.cols() &&
        detail::combine_batch(out._data(), b._data(), out.size(), std::minus<T>{}))
        return out;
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
    if constexpr (std::is_same_v<T, std::complex<double>> || std::is_same_v<T, double>) {
        if (&out != &a && &out != &b && a.cols() == b.rows()) {
            // IT++ accumulates into an unbound se<T>. Preserve its k order,
            // including the initial +0, without copying all of a or testing
            // a null binding for every multiply-accumulate.
            out.set_size(a.rows(), b.cols(), false);
            auto* dst = out._data();
            const auto* left = a._data();
            const auto* right = b._data();
            int done = 0;
            if constexpr (std::is_same_v<T, std::complex<double>>)
                done = detail::packed_rows(left, right, dst, a.rows(), a.cols(), b.cols());
            if (done == a.rows()) return out;
#if defined(__FMA__) || defined(__ARM_FEATURE_FMA)
            // Blocking can change which product std::complex contracts
            // with an add. Keep the IT++ loop for unverified products.
            if (!done) {
                out = a;
                out *= b;
                return out;
            }
#endif
            for (int col = 0; col < b.cols(); ++col) {
                dst += done;
                int row = done;
                for (; row <= a.rows() - 4; row += 4) {
                    T sums[4]{};
                    for (int k = 0; k < a.cols(); ++k) {
                        const auto* block = left + k * a.rows() + row;
                        const auto rhs = right[col * b.rows() + k].v;
                        for (int r = 0; r < 4; ++r) sums[r] += block[r].v * rhs;
                    }
                    for (const auto& sum : sums) *dst++ = se<T>(sum);
                }
                for (; row < a.rows(); ++row) {
                    T sum{};
                    for (int k = 0; k < a.cols(); ++k)
                        sum += left[k * a.rows() + row].v * right[col * b.rows() + k].v;
                    *dst++ = se<T>(sum);
                }
            }
            return out;
        }
    }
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
