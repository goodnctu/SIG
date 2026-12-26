# SIG fixed-point performance

## Reproduce the comparison

From a Linux checkout with GCC, Python 3 and IT++ installed, run the following command.

```sh
tests/compare_perf.sh
```

The script reads commit `d6b1f90` from local Git history and builds both versions with the same flags and IT++ library. Pass a different baseline commit as the first argument if needed. Use `ITPP_CXXFLAGS` and `ITPP_LIBS` for a nonstandard IT++ install. The baseline needs `-include cstdint` on GCC 14. Both builds use that option. No fast-math or parallel execution is required.

```sh
REPEATS=3 CXXFLAGS="-DNDEBUG -march=native -ffp-contract=off" tests/compare_perf.sh
```

The first step compares raw double outputs byte for byte. It exercises signed and unsigned real and complex quantization, negative fractional widths, half steps, saturation, wrap, the public CORDIC with several modes and widths, SIG stage quantization, real QR matrices, and copying into same-size and oversized destinations. It checks that destination elements still quantize after cube copies. It does not establish equivalence for every possible input.

The script then alternates baseline and working-tree runs. It uses medians of elapsed times. The existing total sums the SIG column of the original timed benchmark loops in each run, including the optional cube copy once. It excludes STL, setup, the large standalone memory stress test, and three new microbenchmarks. Those microbenchmarks cover one million real and complex `SIG::op` calls each (signed 17-bit, 13 fractional bits, Sat/Rnd) and 200,000 calls to the public default `Cordic::vectoring`. This workload mix is specific to this repository.

## Implementation and compatibility

- `SIG::op` evaluates common double and complex saturation formats directly. The quantizers use exact powers of two and retain the IT++ path for other modes as needed. The Sat/Rnd rule remains `floor(scaled + 0.5)`.
- `SIG::FixedCordic<21, 12>` in `sig_cordic.h` implements the stage-by-stage quantization used by the SIG CORDIC and QR benchmarks. It saturates before shifting and preserves the last half-LSB shift. Define `SIG_REFERENCE_CORDIC` to compare against the original signal-based engine. IT++ quantization and overflow reporting builds keep that original engine.
- The separate public `Cordic` class uses QUAN rounding, which sends half steps away from zero. The integer loop applies this rule to each sum. It runs only for bounded signed ROUND configurations with SYMSAT or ASYMSAT and an unambiguous angle table. Other configurations use the original loop. Rebuild clients because the private layout changed.
- Vector, matrix and cube fills and raw cube copies update values in storage order. Copies with dumping enabled keep the existing assignment order and quantization. No file logging is disabled.

## Measurements on this branch

AMD EPYC 9V74, Linux x86-64, GCC 14.2, C++17, IT++ 4.3.1 built from the bundled sources. Each comparison was pinned to one CPU. The two builds were timed on separate CPUs in a shared VM, so compare versions within each column group. The default build used five runs and the native build used three. Both matched 2,417,540 output doubles. The native configuration added `-DNDEBUG -march=native -ffp-contract=off`.

| Workload | O3 base ms | O3 new ms | Speedup | Native base ms | Native new ms | Speedup |
|---|---:|---:|---:|---:|---:|---:|
| op_real | 69.185 | 3.685 | 18.77x | 69.921 | 3.462 | 20.20x |
| op_complex | 83.843 | 5.389 | 15.56x | 84.103 | 3.488 | 24.11x |
| public_vectoring | 223.694 | 30.091 | 7.43x | 221.326 | 33.974 | 6.51x |
| to_sc(flat) | 128.097 | 8.446 | 15.17x | 7.452 | 6.338 | 1.18x |
| cmul | 21.296 | 18.101 | 1.18x | 13.598 | 10.606 | 1.28x |
| cfir | 8.287 | 4.695 | 1.77x | 2.141 | 2.239 | 0.96x |
| vectoring | 744.644 | 28.491 | 26.14x | 397.603 | 30.551 | 13.01x |
| trig | 714.477 | 29.520 | 24.20x | 416.039 | 28.959 | 14.37x |
| qr_decomp | 687.332 | 33.109 | 20.76x | 424.077 | 32.987 | 12.86x |
| qr4_decomp | 2080.884 | 102.608 | 20.28x | 1240.369 | 91.301 | 13.59x |
| Scalar.assign | 47.211 | 40.662 | 1.16x | 36.414 | 29.538 | 1.23x |
| Scalar.add | 203.051 | 132.162 | 1.54x | 100.253 | 76.975 | 1.30x |
| Scalar.sub | 207.021 | 130.275 | 1.59x | 109.320 | 79.166 | 1.38x |
| Scalar.mul | 213.663 | 128.563 | 1.66x | 108.580 | 70.001 | 1.55x |
| Scalar.reset | 19.720 | 18.841 | 1.05x | 17.528 | 17.208 | 1.02x |
| Vector.assign | 27.818 | 25.920 | 1.07x | 9.717 | 8.477 | 1.15x |
| Vector.add | 35.963 | 14.035 | 2.56x | 12.706 | 6.958 | 1.83x |
| Vector.sub | 48.062 | 19.203 | 2.50x | 12.148 | 9.057 | 1.34x |
| Vector.mul | 47.964 | 37.511 | 1.28x | 15.994 | 10.366 | 1.54x |
| Vector.reset | 7.791 | 1.333 | 5.84x | 1.334 | 1.326 | 1.01x |
| Matrix.assign | 27.075 | 16.430 | 1.65x | 7.710 | 5.284 | 1.46x |
| Matrix.add | 29.720 | 14.658 | 2.03x | 11.369 | 8.006 | 1.42x |
| Matrix.sub | 29.808 | 16.323 | 1.83x | 11.359 | 8.110 | 1.40x |
| Matrix.mul | 24.525 | 29.339 | 0.84x | 13.016 | 11.449 | 1.14x |
| Matrix.reset | 5.411 | 0.367 | 14.74x | 1.128 | 0.481 | 2.35x |
| existing total | 5334.382 | 987.402 | 5.40x | 2970.111 | 572.940 | 5.18x |

The overall benchmark did not reach 10x. Its largest remaining cost is the scalar complex arithmetic loop, which assigns three bound signals per iteration. The O3 matrix multiply row is the existing elementwise complex multiplication test, and took 19.6% longer. Native FIR took about 4.6% longer. The cube copy improvement depends on inlining and IT++ bounds checks. Ratios near one can vary with scheduling and code generation.

The original demo's seven correctness groups passed. For its separate memory stress exercise, both sides used 2,000,000 vector entries and a 4096 by 4096 matrix to fit the test VM. Only those stress sizes were reduced, outside the table. No application-level workload outside SIG was measured.
