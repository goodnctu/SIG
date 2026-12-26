# SIG fixed-point performance

## Reproduce the comparison

From a Linux checkout with GCC, Python 3 and IT++ installed, run the following commands.

```sh
REPEATS=7 tests/compare_perf.sh
REPEATS=7 tests/compare_perf.sh --batch
REPEATS=11 CXXFLAGS="-DNDEBUG -march=native -ffp-contract=off" tests/compare_perf.sh --scalar 16a83cd
```

The script reads commit `d6b1f90` from local Git history and builds both versions with the same flags and IT++ library. Pass a different baseline commit as the first argument if needed. Use `ITPP_CXXFLAGS` and `ITPP_LIBS` for a nonstandard IT++ install. The baseline needs `-include cstdint` on GCC 14. Both builds use that option. No fast-math or parallel execution is required.

```sh
REPEATS=5 CXXFLAGS="-DNDEBUG -march=native -ffp-contract=off" tests/compare_perf.sh
REPEATS=5 CXXFLAGS="-DNDEBUG -march=native -ffp-contract=off" tests/compare_perf.sh --batch
```

The first step compares raw double outputs byte for byte. It exercises signed and unsigned real and complex quantization, negative fractional widths, half steps, saturation, wrap, the public CORDIC with several modes and widths, SIG stage quantization, real QR matrices, and copying into same-size and oversized destinations. It checks that destination elements still quantize after cube copies. It does not establish equivalence for every possible input.

The script then alternates baseline and working-tree runs. It uses medians of elapsed times. The existing total sums the SIG column of the original timed benchmark loops in each run, including the optional cube copy once. It excludes STL, setup, the large standalone memory stress test, and three new microbenchmarks. Those microbenchmarks cover one million real and complex `SIG::op` calls each (signed 17-bit, 13 fractional bits, Sat/Rnd) and 200,000 calls to the public default `Cordic::vectoring`. This workload mix is specific to this repository.

Pass the baseline after the optional `--batch` argument, for example `tests/compare_perf.sh --batch 163cc0e`. With `--batch` the driver checks compound assignments, changing the word length and rounding mode, raw and fixed-point matrix products, mixed bindings, and file output. Each executable runs in its own temporary directory. A mismatch in the binary results, hex dump or text dump fails the comparison before timing.

## Scalar quantization and signal setup

The `--scalar` regression compares the same 67,344 double outputs and two file dumps before timing. Each reported time is in ns per call. Each container call processes 1,024 complex elements. The other drivers report milliseconds per loop. Avoid adding setup and steady-state timings without measuring their call frequencies in the application.

### When IT++ runs

- The [earlier implementation](https://github.com/goodnctu/SIG/blob/c117da6c/sig_fx.h#L22-L46) used IT++ for every enabled double conversion. Direct paths for [double](https://github.com/goodnctu/SIG/commit/1ae0fe2f) and [complex double](https://github.com/goodnctu/SIG/commit/aba2d525) were added later.
- A bound signal still owns a quantizer with an IT++ Fix or CFix. Its constructor and enabled format setup can call IT++ initialization. Numeric assignment via `se<T>` consults that binding. Direct writes to the public numeric payload, reset and some signal-copy overloads bypass quantization and file writes.
- In the default build, let `s = 2^fb`. The integer code for Rnd is `floor(x*s + 0.5)`, Trun uses `floor(x*s)` and Trun_Zero uses `trunc(x*s)`. Sat clips to the signed or unsigned code range before conversion back to double. For non-Sat modes, the original range check is preserved. An out-of-range component sends the original complex pair through IT++. Other rounding modes also use IT++. A build with `SIG_USE_ITPP_SIG_FX_DOUBLE=1` selects IT++ for every enabled conversion. Its RND_INF rule can differ on negative half steps.
- The in-range SymS optimization preserves the original two's-complement lower endpoint. The bundled IT++ 4.3.1 marks SAT_SYM as unimplemented. A separate check of signed 9-bit SymS/Trun with 4 fractional bits returned -16 for -16 and aborted with the IT++ illegal overflow mode error for +16 in both d6b1f90 and this revision. The tests cover the preserved lower endpoint and in-range SymS values. They do not establish an ideal symmetric clipping rule.
- A separate GNU linker wrap test counted calls for 10,000 writes to one enabled double signal. Rebinding at each iteration gave 10,000 format setups and 10,000 Fix_Base initializations. Binding once gave one of each. Both Sat/Rnd runs made zero numeric Fix::set calls and zero unfix calls. Rnd_Zero produced 10,000 of each. A reset-only loop made none of the four calls. Constructor initialization was counted separately.

### Setup and reuse

Bind persistent signals once where their format, dimension and lifetime allow. Use `apply_par()` for supported changes to existing bindings. Use `set()` to establish the shape and file layout. It rebuilds the operator bindings and resets the signal. Repeated `_bind_sx` also constructs names. The new implementation skips filename concatenation for ff_off, moves owned strings and fills the operator vector from one configured prototype. It still rebinds every element on set.

The following times are medians of eleven single-threaded runs on Linux x86-64 (AMD EPYC 9V74, GCC 14.2, C++17, -O3 -DNDEBUG -march=native -ffp-contract=off). Run order rotated between versions. Signal objects already existed before timing. Set includes reset. Container assignment here means a storage-order loop of numeric writes with quantization. Reset only fills the values.

| Operation | Previous 16a83cd ns | Updated ns |
|---|---:|---:|
| Double _bind_sx | 161.15 | 58.42 |
| Double set | 69.65 | 40.57 |
| Double apply_par | 9.65 | 9.74 |
| Double reset | 0.56 | 0.28 |
| Double assign | 3.92 | 3.69 |
| Complex Rnd, ff_off from initialization | 1.44 | 1.66 |
| Complex Rnd, buf_push(false) | 4.10 | 1.72 |
| Complex Rnd, format changed to ff_off | 3.90 | 1.68 |
| Complex Sat/Trun | 6.01 | 1.69 |
| Complex SymS/Trun | 5.71 | 1.97 |

| Container | Set ns | Reset ns | Numeric writes ns |
|---|---:|---:|---:|
| sa, 1024 | 1055 | 577 | 1837 |
| sb, 32 × 32 | 815 | 292 | 2073 |
| sc, 4 × 4 × 64 | 1066 | 292 | 2465 |

### Separate throughput experiment

A second driver used 4,096 generated input pairs, storing results into an output array. Each arithmetic operation was followed by quantization. Times in ns per item include input and output traffic. Four-operation averages give equal weight to add, subtract, multiply and divide. The two-stage operation uses S11.6 Trun after a complex product and again after subtracting that result from another complex value. All comparisons here use the same eleven rounds, CPU and flags as the setup measurements.

| Workload | Main d6b1f90 | Previous 16a83cd | Updated |
|---|---:|---:|---:|
| Complex Sat/Trun assignment | 5.626 | 20.465 | 2.202 |
| Complex SymS/Trun assignment | 5.088 | 20.008 | 2.521 |
| Complex Rnd assignment, paused | 4.984 | 10.666 | 2.327 |
| Complex Rnd assignment, switched off | 4.796 | 10.470 | 2.359 |
| Complex Rnd assignment, initially off | 4.446 | 1.923 | 2.196 |
| Double Rnd arithmetic average | 3.693 | 4.349 | 2.668 |
| Complex Rnd arithmetic average | 5.666 | 3.475 | 3.665 |
| Complex Trun arithmetic average | 6.844 | 19.418 | 3.650 |
| Four Rnd stages reusing one complex signal | 33.214 | 16.731 | 20.987 |
| Four Rnd stages with separate complex signals | 32.407 | 20.337 | 15.059 |
| Two-stage complex product and subtraction | 10.574 | 41.734 | 5.305 |

The update fixes the Trun and paused-dump regressions. Some Rnd cases still take longer than 16a83cd. The common arithmetic loops remain below 10x over main.

## Implementation and compatibility

**Rebuild SIG and all clients together.** The source interface is unchanged. Binary layout changed. Use the same SIMD flags and configuration macros in all translation units.

- `se<T>` holds the numeric value first and a pointer to the live operator. On the tested x86-64 build a complex element still occupies 24 bytes. Public `.v`, element access, raw values, binding copies and numerical assignment retain their existing meanings. The scalar path shares one store operation across assignment and compound updates.
- Complex Rnd and Trun up to 51 bits packs I and Q together on SSE2. SSE4.1 uses vector floor. SSE2 corrects integer rounding to obtain floor after bias. The portable version uses scalar floor. `SIG_DISABLE_SIMD` disables the explicit SIMD paths.
- Whole vector and matrix assignments, vector arithmetic, matrix addition/subtraction and eligible cube slices first validate the actual per-element bindings. When all destinations share one eligible quantizer and no file is actively receiving writes, the loop reuses one set of parameters. Otherwise the original element order and file handling apply. No setup call or special container is needed.
- Matrix products preserve the initial zero, the order of accumulation along the inner dimension, and the unbound result of the IT++ product. On supported x86-64 GCC/Clang builds with AVX2, a panel of eight rows separates real and imaginary values and processes independent outputs in parallel. Finite range checks protect complex overflow semantics. FMA builds also check for products that are exactly representable and use the IT++ loop when this check fails. This matters for direct writes to `.v`. Small matrices, partial panels and other platforms use ordinary complex arithmetic.
- Container operators still reuse static return storage. Copy results you need to retain across calls. No new thread-safety guarantees are implied.
- `SIG::op` evaluates common double and complex saturation formats directly. The quantizers use exact powers of two and retain the IT++ path for other modes as needed. The Sat/Rnd rule remains `floor(scaled + 0.5)`.
- `SIG::FixedCordic<21, 12>` in `sig_cordic.h` implements the stage-by-stage quantization used by the SIG CORDIC and QR benchmarks. It saturates before shifting and preserves the last half-LSB shift. Define `SIG_REFERENCE_CORDIC` to compare against the original signal-based engine. IT++ quantization and overflow reporting builds keep that original engine.
- The separate public `Cordic` class uses QUAN rounding, which sends half steps away from zero. The integer loop applies this rule to each sum. It runs only for bounded signed ROUND configurations with SYMSAT or ASYMSAT and an unambiguous angle table. Other configurations use the original loop. Rebuild clients because the private layout changed.
- Vector, matrix and cube fills and raw cube copies update values in storage order. Copies with dumping enabled keep the existing assignment order and quantization. No file logging is disabled.

## Historical measurements at 16a83cd

The existing SIG loops went from **5424.8 ms to 480.6 ms** (11.29x over main and 1.77x over the previous branch commit). Native builds measured 7.31x over main. The CORDIC and QR loops have a large weight in this total. The arithmetic subtotal below isolates complex multiply, complex FIR and all existing scalar, vector and matrix loops, including assignment and reset. The five new batch tests are reported separately. No application outside SIG was measured.

Main is `d6b1f90` and previous is `163cc0e`. Linux x86-64, AMD EPYC 9V74, GCC 14.2, C++17 and IT++ 4.3.1 from bundled sources. Single-thread runs pinned to one CPU on a shared VM with rotating execution order. The default build used `-O3` for seven rounds. Native added `-DNDEBUG -march=native -ffp-contract=off` for five rounds. All totals are medians of per-run sums. Small timing changes can reflect VM scheduling.

### Original loops and separate microbenchmarks

`Matrix.mul` is elementwise multiplication. The first three rows are standalone microbenchmarks excluded from the existing total.

| Workload | Main ms | Previous ms | Current ms | vs main | vs previous | Native main ms | Native current ms | Native vs main |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| op_real | 66.654 | 3.843 | 4.105 | 16.24x | 0.94x | 60.483 | 3.826 | 15.81x |
| op_complex | 79.517 | 4.493 | 5.556 | 14.31x | 0.81x | 71.230 | 3.815 | 18.67x |
| public_vectoring | 204.202 | 33.436 | 35.419 | 5.77x | 0.94x | 182.589 | 32.558 | 5.61x |
| to_sc(flat) | 122.012 | 7.701 | 9.039 | 13.50x | 0.85x | 5.653 | 5.705 | 0.99x |
| cmul | 19.146 | 20.616 | 7.147 | 2.68x | 2.88x | 9.657 | 3.156 | 3.06x |
| cfir | 7.328 | 3.712 | 2.961 | 2.47x | 1.25x | 1.419 | 1.596 | 0.89x |
| vectoring | 691.358 | 26.847 | 19.514 | 35.43x | 1.38x | 358.147 | 18.370 | 19.50x |
| trig | 683.614 | 29.109 | 19.879 | 34.39x | 1.46x | 346.462 | 21.155 | 16.38x |
| qr_decomp | 662.812 | 31.315 | 23.948 | 27.68x | 1.31x | 330.945 | 20.196 | 16.39x |
| qr4_decomp | 2083.065 | 92.138 | 67.951 | 30.66x | 1.36x | 1033.274 | 73.196 | 14.12x |
| Scalar.assign | 41.456 | 40.521 | 20.005 | 2.07x | 2.03x | 24.284 | 19.564 | 1.24x |
| Scalar.add | 159.716 | 107.228 | 61.454 | 2.60x | 1.74x | 69.520 | 31.112 | 2.23x |
| Scalar.sub | 174.026 | 122.847 | 65.895 | 2.64x | 1.86x | 70.373 | 30.792 | 2.29x |
| Scalar.mul | 178.035 | 109.189 | 74.449 | 2.39x | 1.47x | 74.442 | 40.868 | 1.82x |
| Scalar.reset | 18.180 | 19.484 | 18.602 | 0.98x | 1.05x | 19.313 | 19.638 | 0.98x |
| Vector.assign | 21.376 | 26.038 | 7.556 | 2.83x | 3.45x | 6.256 | 3.492 | 1.79x |
| Vector.add | 29.514 | 19.833 | 9.820 | 3.01x | 2.02x | 8.247 | 5.230 | 1.58x |
| Vector.sub | 36.289 | 27.807 | 8.615 | 4.21x | 3.23x | 8.561 | 4.236 | 2.02x |
| Vector.mul | 37.233 | 42.739 | 12.117 | 3.07x | 3.53x | 9.186 | 5.479 | 1.68x |
| Vector.reset | 5.994 | 1.352 | 1.382 | 4.34x | 0.98x | 1.156 | 1.237 | 0.93x |
| Matrix.assign | 27.683 | 16.347 | 5.653 | 4.90x | 2.89x | 5.121 | 2.948 | 1.74x |
| Matrix.add | 29.473 | 15.081 | 7.718 | 3.82x | 1.95x | 7.701 | 4.577 | 1.68x |
| Matrix.sub | 28.648 | 15.238 | 7.700 | 3.72x | 1.98x | 7.604 | 4.384 | 1.73x |
| Matrix.mul | 19.429 | 30.496 | 9.280 | 2.09x | 3.29x | 9.578 | 4.970 | 1.93x |
| Matrix.reset | 3.891 | 0.434 | 0.512 | 7.60x | 0.85x | 0.816 | 0.347 | 2.35x |
| existing total | 5424.764 | 853.039 | 480.586 | 11.29x | 1.77x | 2486.100 | 340.054 | 7.31x |
| arithmetic subtotal | 893.472 | 664.691 | 324.702 | 2.75x | 2.05x | 343.019 | 185.326 | 1.85x |

### Additional bulk operations

`matrix_product` measures 100 full complex 64 by 64 products with allocations and packing inside the call. Matrix assignment and subtraction use 2,000 iterations of 64 by 64. Vector assignment and addition use 8,000 iterations of 1,024 elements. These inputs use signed 9-bit Sat/Rnd with 4 fractional bits.

| Workload | Main ms | Previous ms | Current ms | vs main | vs previous | Native main ms | Native current ms | Native vs main |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| cmat_to_sb | 113.710 | 126.911 | 24.669 | 4.61x | 5.14x | 37.855 | 15.810 | 2.39x |
| matrix_sub | 70.694 | 92.011 | 34.698 | 2.04x | 2.65x | 42.396 | 22.941 | 1.85x |
| matrix_product | 82.661 | 88.241 | 6.604 | 12.52x | 13.36x | 48.951 | 7.029 | 6.96x |
| cvec_to_sa | 82.754 | 98.061 | 24.096 | 3.43x | 4.07x | 48.060 | 14.988 | 3.21x |
| vector_add | 76.788 | 96.335 | 35.194 | 2.18x | 2.74x | 50.147 | 20.870 | 2.40x |
| batch total | 434.941 | 502.636 | 127.104 | 3.42x | 3.95x | 221.966 | 85.145 | 2.61x |

### Verification

Both measured configurations and a third build with native FMA contraction left at the compiler default matched the main revision byte for byte for **2,807,528 doubles** (2,417,540 original regression outputs and 389,988 batch outputs) plus hex and text dumps. The batch driver also passed with `SIG_DISABLE_SIMD` under AddressSanitizer and UndefinedBehaviorSanitizer with leak detection off. The original demo passed all seven correctness groups. The separate memory stress exercise used 2,000,000 vector entries and a 4096 by 4096 matrix to fit the test VM. The timed workloads above used their full sizes.

Native FIR took about 12.5% longer than main. Native vector reset and both scalar reset comparisons also ran slightly slower. The default complex quantization microbenchmark and matrix reset were slower than the previous branch revision, while remaining faster than main. No speedup is guaranteed on a different compiler, CPU or workload.
