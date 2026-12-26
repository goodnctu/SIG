/*
 * sig_bulk.h
 *
 * Block versions of the element-wise operations on arrays of se<T>.
 *
 * Results (values, attached formats and dump order) are the same as looping over
 * the elements with se<T>::operator= and friends; the values are just quantized
 * in blocks instead of one by one.
 */

#ifndef _SIG_BULK_H_
#define _SIG_BULK_H_

#include "sig_elm.h"
#include <algorithm>
#include <itpp/base/mat.h>
#include <itpp/base/vec.h>

namespace SIG{

// d[i] = f(i) for i in [0, n).  f(i) may read element i of the destination.
template<class T, class F>
inline void se_apply(se<T>* d, int n, F f)
{
    constexpr int block = 256;
    alignas(32) unsigned char raw[block * sizeof(T)];
    T* buf = reinterpret_cast<T*>(raw);

    for(int i = 0; i < n; ){
        // longest run (up to one block) of elements that share a format
        sig_op<T>* const op = d[i].op_ptr();
        const int end = std::min(n, i + block);
        int j = i + 1;
        while(j < end && d[j].op_ptr() == op)
            ++j;

        const int len = j - i;
        se<T>* const p = d + i;
        if(op == nullptr){
            for(int k = 0; k < len; ++k)
                p[k].v = f(i + k);
        }
        else{
            for(int k = 0; k < len; ++k)
                buf[k] = f(i + k);
            op->assign_block(buf, len);
            for(int k = 0; k < len; ++k)
                p[k].v = buf[k];
        }
        i = j;
    }
}

// d[i] = value for i in [0, n)
template<class T>
inline void se_fill(se<T>* d, int n, const T value)
{
    for(int i = 0; i < n; ){
        sig_op<T>* const op = d[i].op_ptr();
        T q = value;
        if(op != nullptr)
            op->assign(q);
        d[i++].v = q;

        // Same format: same result.  When dumping, every element is still logged.
#if defined(FX_OVERFLOW_CHECK_REPORT)
        const bool dump = op != nullptr;    // every element is reported as well
#else
        const bool dump = op != nullptr && op->dumping();
#endif
        for(; i < n && d[i].op_ptr() == op; ++i){
            if(dump)
                op->assign(q = value);
            d[i].v = q;
        }
    }
}

// Raw write, no quantization and no dump
template<class T>
inline void se_set_raw(se<T>* d, int n, const T value)
{
    for(int i = 0; i < n; ++i)
        d[i].v = value;
}

// true if assigning to any of the elements also writes to a file, i.e. if the
// order of the assignments can be observed
template<class T>
inline bool se_dumping(const se<T>* d, int n)
{
    const sig_op<T>* last = nullptr;
    for(int i = 0; i < n; ++i){
        const sig_op<T>* op = d[i].op_ptr();
        if(op != last){
            if(op != nullptr && op->dumping())
                return true;
            last = op;
        }
    }
    return false;
}

} // namespace SIG

// itpp::Vec / itpp::Mat members that loop over the elements, for se<T>
namespace itpp{

// SAME_SIZE(m): shape check of operator+= / -=, RESIZE(m): take over the shape of m
#define SIG_BULK_MEMBERS(C, T, SAME_SIZE, RESIZE) \
template<> inline C<SIG::se<T>>& C<SIG::se<T>>::operator=(SIG::se<T> t) \
{ \
    SIG::se_fill<T>(data, datasize, t.v); \
    return *this; \
} \
template<> inline C<SIG::se<T>>& C<SIG::se<T>>::operator+=(SIG::se<T> t) \
{ \
    SIG::se<T>* const d = data; \
    const T v = t.v; \
    SIG::se_apply(d, datasize, [=](int i){ return d[i].v + v; }); \
    return *this; \
} \
template<> inline C<SIG::se<T>>& C<SIG::se<T>>::operator-=(SIG::se<T> t) \
{ \
    SIG::se<T>* const d = data; \
    const T v = t.v; \
    SIG::se_apply(d, datasize, [=](int i){ return d[i].v - v; }); \
    return *this; \
} \
template<> inline C<SIG::se<T>>& C<SIG::se<T>>::operator+=(const C<SIG::se<T>>& m) \
{ \
    if(datasize == 0) \
        return operator=(m); \
    it_assert_debug(SAME_SIZE(m), "operator+=(): Wrong sizes"); \
    SIG::se<T>* const d = data; \
    const SIG::se<T>* const s = m.data; \
    SIG::se_apply(d, datasize, [=](int i){ return d[i].v + s[i].v; }); \
    return *this; \
} \
template<> inline C<SIG::se<T>>& C<SIG::se<T>>::operator-=(const C<SIG::se<T>>& m) \
{ \
    if(datasize == 0){ \
        if(this != &m){ \
            RESIZE(m); \
            for(int i = 0; i < datasize; ++i) \
                data[i].v = -m.data[i].v; \
        } \
        return *this; \
    } \
    it_assert_debug(SAME_SIZE(m), "operator-=(): Wrong sizes"); \
    SIG::se<T>* const d = data; \
    const SIG::se<T>* const s = m.data; \
    SIG::se_apply(d, datasize, [=](int i){ return d[i].v - s[i].v; }); \
    return *this; \
}

#define SIG_VEC_SAME(m)   (datasize == (m).datasize)
#define SIG_VEC_RESIZE(m) set_size((m).datasize, false)
#define SIG_MAT_SAME(m)   (no_rows == (m).no_rows && no_cols == (m).no_cols)
#define SIG_MAT_RESIZE(m) set_size((m).no_rows, (m).no_cols, false)

SIG_BULK_MEMBERS(Vec, double, SIG_VEC_SAME, SIG_VEC_RESIZE)
SIG_BULK_MEMBERS(Mat, double, SIG_MAT_SAME, SIG_MAT_RESIZE)
SIG_BULK_MEMBERS(Vec, std::complex<double>, SIG_VEC_SAME, SIG_VEC_RESIZE)
SIG_BULK_MEMBERS(Mat, std::complex<double>, SIG_MAT_SAME, SIG_MAT_RESIZE)

#undef SIG_VEC_SAME
#undef SIG_VEC_RESIZE
#undef SIG_MAT_SAME
#undef SIG_MAT_RESIZE
#undef SIG_BULK_MEMBERS

} // namespace itpp

#endif /* _SIG_BULK_H_ */
