# Quick Start Guide - SIG Library

## Current Status
✅ Core scalar, vector, and matrix signal types compile and are exercised by the bundled tests and benchmarks. A lightweight fixed-point quantizer (`quan_fxp`) is integrated for comparing SIG's fixed-point pipeline against a pure STL implementation.

The repository does **not** ship IT++ binaries; install or build IT++ locally and update the include/library paths in the build commands below.

## What Works
- JSON serialization/deserialization (`sig_json*`)
- Fixed-point arithmetic (`sig_fx`, `sig_op`)
- Signal containers: scalar (`sig`), vector (`sa`), matrix (`sb`), and cube (`sc`)
- JSON list utilities with complex type support
- Fixed-point quantization helper (`quan_fxp`) and performance benchmarks

## Usage Example

### 1. Quantize a scalar and serialize parameters
```cpp
#include "sig_json.h"
#include "sig_fx.h"
#include "quan_fxp/header/quan_fxp.h"
#include <iostream>

int main() {
    // Configure SIG fixed-point control (s9.4 with saturation + rounding)
    SIG::fx_t fx_cfg = SIG::fx_(true, SIG::Signed, 9, 4, SIG::Sat, SIG::Rnd);

    // Quantize a value using the helper
    QUAN quan;
    QZ_OBJ qz = quan.set_qz(SIGNED, 4, 4, SYMSAT, ROUND, true);
    double input = 3.14159;
    double q_out = quan.quan(input, qz);

    // Serialize parameters for inspection
    SIG::par_t par = SIG::par_();
    par.name = SIG::name_("demo", "scalar");
    par.fx = fx_cfg;

    nlohmann::json j;
    SIG::to_json(j, par);

    std::cout << "Input:  " << input << "\n";
    std::cout << "Quantized output: " << q_out << "\n";
    std::cout << "Params JSON:\n" << j.dump(2) << std::endl;
    return 0;
}
```

### 2. Compile and link
Adjust the IT++ include/library paths to match your environment.
```bash
g++ -std=c++17 demo.cpp sig_json.cpp sig_fx.cpp sig_file.cpp sig_json_list.cpp \
  sig_vec.cpp sig_list.cpp quan_fxp/cpp/quan_fxp.cpp \
  -I. -I./external/nlohmann_json/include -I<path-to-itpp-include> \
  -L<path-to-itpp-lib> -litpp -o demo
```

### 3. Run
```bash
./demo
```

## Build Commands
- **Release build (macOS script):** `./build_sig_cmd_mac`
- **Debug build (macOS script):** `./build_sig_cmd_mac_debug`

Both scripts compile the core SIG sources plus the quantization helper. Update the IT++ paths inside each script before running.

## Notes
- Some demonstration code in `sig_test.cpp` remains commented until helper functions like `disp()` and additional operator overloads are implemented.
- Performance exercises in `bench_perf.cpp` can be extended to cover more workloads after IT++ is available locally.
