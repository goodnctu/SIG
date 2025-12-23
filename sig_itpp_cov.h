#ifndef SIG_ITPP_COV_H_
#define SIG_ITPP_COV_H_

#include "sig_vec.h"
#include "sig_oper.h"
#include "sig_json.h"
#include "sig_list.h"

using namespace std;
using namespace SIG;
using namespace itpp;
using json = nlohmann::json;

template<class T, class A>
void _to_sc(const Array<Mat<T>>& s, sc<A>& out, bool dump = true);

template<class T>
void _to_sc(const Vec<Mat<se<T>>>& s, sc<T>& out, bool dump = true);

// SIG container overload: sc<T> -> sc<T>
// (So callers can write `_to_sc(a, b, dump)` where a/b are SIG::sc<T>.)
template<class T>
inline void _to_sc(const sc<T>& in, sc<T>& out, bool dump = true)
{
    // Delegate to the existing conversion that operates on the underlying storage type.
    // This keeps the canonical implementation in `sig_itpp_cov.cpp` untouched.
    _to_sc(in.v, out, dump);
}

template<class T, class A>
void _to_sb(const Mat<T>& in, sb<A>& out, bool dump = true);

template<class T>
void _to_sb(const Mat<sc<T>>& in, sb<T>& out, bool dump = true);

template<class T, class A>
void _to_sa(const Vec<T>& s, sa<A>& a, bool dump = true);

template<class T>
void _to_sa(const Vec<sc<T>>& s, sa<T>& a, bool dump = true);

template<class T, class A>
void _to_sa(const vector<T>& s, sa<A>& a, bool dump = true);

template<class T, class A>
void _to_mat(const sb<T>& in, Mat<A>& out);

template<class T, class A>
void _to_mat(const sb<T>& in, const int rows, const int cols, Mat<A>& out);

template<class T, class A>
void _to_mat(const Mat<sc<T>>& in, Mat<A>& out);

template<class T, class A>
void _to_vec(const sa<T>& in, Vec<A>& out);

template<class T, class A>
void _to_vec(const vector<T>& in, Vec<A>& out);

template<class T, class A>
void _to_vec(const sa<T>& in, const int sizes, Vec<A>& out);

template<class T, class A>
void _to_vec(const Vec<sc<T>>& in, Vec<A>& out);

template<class T, class A>
void _to_cub(const sc<T>& in, Array<Mat<A>>& out);

template<class T, class A>
void _to_cub(const sc<T>& in,
             const int l,
             const int r,
             const int c,
             Array<Mat<A>>& out);

template<class T, class A>
void _to_cub(const Vec<Mat<sc<T>>>& in, Array<Mat<A>>& out);

#endif /* SIG_ITPP_COV_H_ */