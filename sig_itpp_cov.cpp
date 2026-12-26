#include "sig_itpp_cov.h"

using namespace SIG;
using namespace itpp;

void ivec_to_sa_i(const ivec& in, sa_i& out){
    for (int i = 0; i < in.size(); i++) {
        out.v(i) = in(i);
    }
}

template<class T, class A>
void _to_sa(const Vec<T>& in, sa<A>& out, bool dump){
    if (dump) {
        for (int i = 0; i < in.size(); i++) {
            out.v(i) = (A)in[i];
        }
    }
    else {
        for (int i = 0; i < in.size(); i++) {
            out.v(i).v = (A)in[i];
        }
    }
}


template<class T>
void _to_sa(const Vec<se<T>>& in, sa<T>& out, bool dump){
    if (dump) {
        for (int i = 0; i < in.size(); i++) {
            out.v(i) = in(i).v;
        }
    }
    else {
        for (int i = 0; i < in.size(); i++) {
            out.v(i).v = in(i).v;
        }
    }
}


template<class T, class A>
void _to_sa(const vector<T>& in, sa<A>& out, bool dump){
    if (dump) {
        for (unsigned int i = 0; i < in.size(); i++) {
            out.v(i) = (A)in[i];
        }
    }
    else {
        for (unsigned int i = 0; i < in.size(); i++) {
            out.v(i).v = (A)in[i];
        }
    }
}


template<class T, class A>
void _to_sa(const Vec<Mat<T>>& in, sa<A>& out, bool dump){
    if (dump) {
        for (int z = 0; z < in.length(); z++) {
            for (int i = 0; i < in(z).rows(); i++) {
                for (int j = 0; j < in(z).cols(); j++) {
                    out.v(z)(i, j) = (A)in(z)(i, j);
                }
            }
        }
    }
    else {
        for (int z = 0; z < in.length(); z++) {
            for (int i = 0; i < in(z).rows(); i++) {
                for (int j = 0; j < in(z).cols(); j++) {
                    out.v(z)(i, j).v = (A)in(z)(i, j);
                }
            }
        }
    }
}


template<class T>
void _to_sc(const Vec<Mat<se<T>>>& in, sc<T>& out, bool dump)
{
    if (dump) {
        for (int z = 0; z < in.length(); z++) {
            const auto& src = in(z);
            auto& dst = out.v(z);
            if (src.rows() == dst.rows() && src.cols() <= dst.cols() &&
                SIG::detail::assign_batch(dst._data(), src.size(),
                                         [&](int k) { return src._data()[k].v; }))
                continue;
            for (int i = 0; i < in(z).rows(); i++) {
                for (int j = 0; j < in(z).cols(); j++) {
                    out.v(z)(i, j) = in(z)(i, j).v;
                }
            }
        }
    }
    else {
        for (int z = 0; z < in.length(); z++) {
            const auto& src = in(z);
            auto& dst = out.v(z);
            // Keep destination operators bound. Larger outputs use a different
            // column stride, so copy just the requested rectangle in that case.
            if (src.rows() == dst.rows() && src.cols() <= dst.cols()) {
                const auto* from = src._data();
                auto* to = dst._data();
                for (int i = 0; i < src.size(); ++i)
                    to[i].v = from[i].v;
            } else {
                for (int j = 0; j < src.cols(); ++j)
                    for (int i = 0; i < src.rows(); ++i)
                        dst(i, j).v = src(i, j).v;
            }
        }
    }
}


template<class T, class A>
void _to_sb(const Mat<T>& in, sb<A>& out, bool dump)
{
    if (dump) {
        for (int i = 0; i < in.rows(); i++) {
            for (int j = 0; j < in.cols(); j++) {
                out.v(i, j) = (A)in(i, j);
            }
        }
    }
    else {
        for (int i = 0; i < in.rows(); i++) {
            for (int j = 0; j < in.cols(); j++) {
                out.v(i, j).v = (A)in(i, j);
            }
        }
    }
}

template<class T>
void _to_sb(const Mat<se<T>>& in, sb<T>& out, bool dump)
{
    if (dump) {
        for (int i = 0; i < in.rows(); i++) {
            for (int j = 0; j < in.cols(); j++) {
                out.v(i, j) = in(i, j).v;
            }
        }
    }
    else {
        for (int i = 0; i < in.rows(); i++) {
            for (int j = 0; j < in.cols(); j++) {
                out.v(i, j).v = in(i, j).v;
            }
        }
    }
}





template void _to_sc( const Vec<Mat<se<complex<double>>>>& in, sc<complex<double>>& out, bool dump);