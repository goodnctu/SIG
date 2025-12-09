# Standalone CORDIC and QR Decomposition

A self-contained C++ implementation of CORDIC algorithm and QR decomposition
with no external dependencies beyond the C++ standard library.

## Features

- **CORDIC Algorithm**
  - Vectoring mode: Convert (x,y) to polar coordinates (magnitude, angle)
  - Rotation mode: Rotate a vector by a given angle
  - Trigonometric functions: Compute cos/sin using CORDIC
  - Optional fixed-point quantization support

- **QR Decomposition**
  - 2x2 and 4x4 real matrix decomposition
  - 2x2 and 4x4 complex matrix decomposition
  - Uses CORDIC-based Givens rotations
  - Supports both floating-point and fixed-point modes

## Files

| File | Description |
|------|-------------|
| `cordic.h` | CORDIC class definition with built-in quantizer |
| `cordic.cpp` | CORDIC implementation |
| `qr2x2.h` | QR decomposition class definitions (real and complex) |
| `qr2x2.cpp` | QR decomposition implementation |
| `main.cpp` | Test program and demos |
| `build.sh` | Build script |

## Build

### Using build script (Linux/macOS)

```bash
chmod +x build.sh
./build.sh          # Build release version
./build.sh debug    # Build debug version with sanitizers
./build.sh clean    # Clean build artifacts
```

### Manual build

```bash
g++ -std=c++17 -O3 main.cpp cordic.cpp qr2x2.cpp -o qr_cordic_test
```

## Run

```bash
./qr_cordic_test           # Run all tests
./qr_cordic_test --verbose # Run with detailed output
./qr_cordic_test --help    # Show help
```

## Usage Example

### CORDIC

```cpp
#include "cordic.h"

// Create CORDIC instance
CordicConfig cfg;
cfg.iterations = 20;
cfg.enable_fixed_point = false;  // Use floating-point
Cordic cordic(cfg);

// Vectoring: Convert (x,y) to polar coordinates
auto vec = cordic.vectoring(3.0, 4.0);
// vec.magnitude ≈ 5.0, vec.angle ≈ 0.927 rad

// Trig: Compute cos and sin
auto [cos_val, sin_val] = cordic.trig(0.785398);  // π/4
// cos_val ≈ 0.7071, sin_val ≈ 0.7071
```

### Real QR Decomposition

```cpp
#include "qr2x2.h"

Cordic cordic(config);
Matrix2x2 A = {3.0, 5.0, 4.0, 2.0};
auto result = qr_decompose_2x2(A, cordic);
// result.Q is orthogonal (Q^T * Q = I)
// result.R is upper triangular
// A = Q * R
```

### Complex QR Decomposition

```cpp
#include "qr2x2.h"

Cordic cordic(config);
CMatrix2x2 A = {
    Complex(3.0, 1.0), Complex(2.0, -1.0),
    Complex(1.0, 2.0), Complex(4.0, 3.0)
};
auto result = cqr_decompose_2x2(A, cordic);
// result.Q is unitary (Q^H * Q = I)
// result.R is upper triangular
// A = Q * R
```

## Fixed-Point Mode

To enable fixed-point simulation:

```cpp
CordicConfig cfg;
cfg.iterations = 18;
cfg.enable_fixed_point = true;
cfg.integer_bits = 8;
cfg.fractional_bits = 12;
cfg.saturation = SYMMETRIC_SAT;
cfg.rounding = ROUND_NEAREST;
Cordic cordic(cfg);
```

## Algorithm Details

### CORDIC

The CORDIC algorithm uses iterative pseudo-rotations to compute various
functions. Each iteration involves only shifts, additions, and table lookups.

**Vectoring Mode**: Given (x, y), compute r = √(x² + y²) and θ = atan2(y, x)

**Rotation Mode**: Given (x, y, θ), rotate the vector by angle θ

### QR Decomposition

QR decomposition factors a matrix A into Q (orthogonal/unitary) and R
(upper triangular) such that A = Q × R.

This implementation uses Givens rotations computed via CORDIC to zero out
elements below the diagonal one at a time.

For complex matrices, the Givens rotation becomes:
- G = [[conj(c), conj(s)], [-s, c]]
- where c = a/r, s = b/r, r = √(|a|² + |b|²)

## License

This code is provided as-is for educational and research purposes.

