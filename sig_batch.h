#pragma once

#include "sig_elm.h"
#include <vector>
#include <cstring>
#include <cstdint>

namespace SIG::detail {

// Public IT++ storage permits rebinding any element and copying bindings
// between containers. Validate before the first write. On failure the caller
// can run the original loop in its original order (including file writes).
template<class T, class Read>
inline bool assign_batch(se<T>* dst, int count, Read read) {
#if !SIG_USE_ITPP_SIG_FX_DOUBLE && !defined(FX_OVERFLOW_CHECK_REPORT)
    if constexpr (std::is_same_v<T, std::complex<double>> || std::is_same_v<T, double>) {
        if (count <= 0) return true;
        const auto* first = dst[0].binding();
        if (!first) return false;
        const auto* fx = first->plain_fx();
        if (!fx) return false;
        for (int i = 1; i < count; ++i) {
            const auto* op = dst[i].binding();
            if (!op || op->plain_fx() != fx) return false;
        }
        if (!fx->get_fx().en) {
            for (int i = 0; i < count; ++i) dst[i].v = read(i);
            return true;
        }
        if constexpr (std::is_same_v<T, std::complex<double>>) {
            if (const auto* pair = fx->rounded_pair()) {
                const auto params = *pair;
                for (int i = 0; i < count; ++i) dst[i].v = params(read(i));
                return true;
            }
        } else if (direct_sat(fx->get_fx())) {
            const auto ctrl = fx->get_fx();
            const Quantization params(ctrl);
            for (int i = 0; i < count; ++i)
                dst[i].v = params.saturated(read(i), ctrl.q);
            return true;
        }
    }
#endif
    return false;
}

template<class T, class Binary>
inline bool combine_batch(se<T>* dst, const se<T>* rhs, int count, Binary combine) {
    return assign_batch(dst, count, [&](int i) { return combine(dst[i].v, rhs[i].v); });
}

// Pack a short panel of A as separate I and Q lanes. The innermost loop
// runs across output rows, never across k, so reductions keep their order.
using Number = std::complex<double>;
struct RowPanel { double real[8], imag[8]; };

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(SIG_DISABLE_SIMD)
__attribute__((target("avx2")))
inline void multiply_panel(const RowPanel* a, const se<Number>* b, se<Number>* out,
                           int inner, int cols, int rows) {
    using Four = double __attribute__((vector_size(32)));
    for (int col = 0; col < cols; ++col) {
        Four re[2]{}, im[2]{};
        for (int k = 0; k < inner; ++k) {
            const Number v = b[col * inner + k].v;
            for (int half = 0; half < 2; ++half) {
                Four x, y;
                std::memcpy(&x, a[k].real + 4 * half, sizeof(x));
                std::memcpy(&y, a[k].imag + 4 * half, sizeof(y));
                re[half] += x * v.real() - y * v.imag();
                im[half] += y * v.real() + x * v.imag();
            }
        }
        for (int r = 0; r < 8; ++r)
            out[col * rows + r] = se<Number>(Number(re[r/4][r%4], im[r/4][r%4]));
    }
}

inline int packed_rows(const se<Number>* a, const se<Number>* b, se<Number>* dst,
                       int rows, int inner, int cols) {
    if (rows < 8 || cols < 8 || inner < 4) return 0;
    if (!__builtin_cpu_supports("avx2")) return 0;
    // General complex multiplication has special handling for infinities.
    // Leave ample headroom even for a sum with INT_MAX terms.
    auto safe = [](double x) {
#ifdef __FMA__
        // A fused and a separate multiply-add can differ by one ULP.
        // Require products to be exact even when callers wrote .v directly.
        // Two 26-bit significands need at most 52 bits for their product.
        std::uint64_t bits;
        std::memcpy(&bits, &x, sizeof(bits));
        if (x == 0.0) return true;
        if ((bits & ((1ULL << 27) - 1)) || std::abs(x) < 0x1p-480) return false;
#endif
        return std::abs(x) < 0x1p480;
    };
    auto bounded = [&](const se<Number>* data, int n) {
        for (int i = 0; i < n; ++i)
            if (!safe(data[i].v.real()) || !safe(data[i].v.imag())) return false;
        return true;
    };
    if (!bounded(a, rows * inner) || !bounded(b, inner * cols)) return 0;
    std::vector<RowPanel> panel(inner);
    int row = 0;
    for (; row <= rows - 8; row += 8) {
        for (int k = 0; k < inner; ++k) {
            for (int r = 0; r < 8; ++r) {
                const auto x = a[k * rows + row + r].v;
                panel[k].real[r] = x.real();
                panel[k].imag[r] = x.imag();
            }
        }
        multiply_panel(panel.data(), b, dst + row, inner, cols, rows);
    }
    return row;
}

#else
// The regular std::complex kernel preserves native contraction semantics.
inline int packed_rows(const se<Number>*, const se<Number>*, se<Number>*, int, int, int) {
    return 0;
}
#endif

} // namespace SIG::detail
