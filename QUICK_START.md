# Quick Start Guide - SIG Library

## Current Status
✅ **Core library compiled successfully!**

The following components are ready to use:
- JSON serialization/deserialization
- Fixed-point arithmetic
- File I/O operations
- JSON list utilities

## What Works

### Compiled Object Files
```
sig_json.o        - JSON operations
sig_fx.o          - Fixed-point arithmetic
sig_file.o        - File I/O
sig_json_list.o   - JSON list utilities
```

### Usage Example

#### 1. Create a simple program using the core library:

```cpp
// test_core.cpp
#include "sig_json.h"
#include "sig_fx.h"
#include <iostream>

int main() {
    // Test fixed-point arithmetic
    SIG::sig_fx<double> fxp;
    SIG::fx_t config = SIG::fx_(true, SIG::Signed, 16, 8, SIG::Sat, SIG::Rnd);
    fxp.set(config);
    
    double input = 3.14159;
    double output;
    fxp.run(output, input);
    
    std::cout << "Input: " << input << std::endl;
    std::cout << "Fixed-point output: " << output << std::endl;
    
    // Test JSON serialization
    SIG::par_t params;
    params.name = SIG::name_("test_module", "test_signal");
    params.fx = config;
    
    nlohmann::json j;
    SIG::to_json(j, params);
    std::cout << "JSON: " << j.dump(2) << std::endl;
    
    return 0;
}
```

#### 2. Compile and link:

```bash
g++ -std=c++17 test_core.cpp sig_json.o sig_fx.o sig_file.o sig_json_list.o \
  -I. \
  -I./itpp-4.3.1.tar/itpp-4.3.1/itpp-install/include \
  -I./external/nlohmann_json/include \
  -L./itpp-4.3.1.tar/itpp-4.3.1/build/itpp \
  -litpp \
  -Wl,-rpath,./itpp-4.3.1.tar/itpp-4.3.1/build/itpp \
  -o test_core
```

#### 3. Run:
```bash
./test_core
```

## What Doesn't Work Yet

⚠️ **Avoid these until fixed:**
- Signal array types (`sa<T>`, `sb<T>`, `sc<T>`)
- Vector operations in `sig_vec.cpp`
- Full test suite in `sig_test.cpp`

These have architectural issues that require design changes.

## Build Commands

### Recompile core library:
```bash
g++ -std=c++17 -c sig_json.cpp sig_fx.cpp sig_file.cpp sig_json_list.cpp \
  -I. \
  -I./itpp-4.3.1.tar/itpp-4.3.1/itpp-install/include \
  -I./external/nlohmann_json/include
```

### Check what's compiled:
```bash
ls -lh *.o
```

## Documentation

- **BUILD_REPORT.md** - Complete compilation report
- **CHANGES.md** - Detailed list of all changes made
- **QUICK_START.md** - This file

## Need Help?

The core library is working. If you need the vector operations:
1. Review the "Known Remaining Issues" section in BUILD_REPORT.md
2. Implement the suggested architectural fixes
3. Or work around them by using the core library directly

## Success!

🎉 You now have a working SIG library core on macOS!
