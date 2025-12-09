/**
 * @file main.cpp
 * @brief Test program for standalone CORDIC and QR decomposition
 * 
 * This demonstrates the standalone implementation that has no external
 * dependencies beyond the C++ standard library.
 * 
 * Build:
 *   g++ -std=c++17 -O2 main.cpp cordic.cpp qr2x2.cpp -o qr_cordic_test
 * 
 * Run:
 *   ./qr_cordic_test
 *   ./qr_cordic_test --verbose
 */

#include "cordic.h"
#include "qr2x2.h"

#include <cstring>
#include <iomanip>
#include <iostream>

void print_usage(const char* prog_name) {
    std::cout << "Usage: " << prog_name << " [options]\n"
              << "\n"
              << "Options:\n"
              << "  --verbose, -v    Show detailed test output\n"
              << "  --help, -h       Show this help message\n"
              << "\n"
              << "This program tests the standalone CORDIC and QR decomposition\n"
              << "implementations. All tests should pass for both floating-point\n"
              << "and fixed-point modes.\n";
}

void demo_cordic() {
    std::cout << "\n=== CORDIC Demo ===\n";
    
    CordicConfig cfg;
    cfg.iterations = 20;
    cfg.enable_fixed_point = false;
    Cordic cordic(cfg);
    
    // Vectoring demo
    double x = 3.0, y = 4.0;
    auto vec_result = cordic.vectoring(x, y);
    std::cout << std::fixed << std::setprecision(6);
    std::cout << "Vectoring (" << x << ", " << y << "):\n";
    std::cout << "  Magnitude: " << vec_result.magnitude << " (expected: 5.0)\n";
    std::cout << "  Angle: " << vec_result.angle << " rad (expected: ~0.9273)\n";
    
    // Trig demo
    double angle = 0.785398;  // π/4
    auto trig_result = cordic.trig(angle);
    std::cout << "\nTrig(π/4 = " << angle << " rad):\n";
    std::cout << "  cos: " << trig_result.first << " (expected: ~0.7071)\n";
    std::cout << "  sin: " << trig_result.second << " (expected: ~0.7071)\n";
}

void demo_qr_real() {
    std::cout << "\n=== Real QR Decomposition Demo ===\n";
    
    CordicConfig cfg;
    cfg.iterations = 24;
    cfg.enable_fixed_point = false;
    Cordic cordic(cfg);
    
    Matrix2x2 A = {3.0, 5.0, 4.0, 2.0};
    auto result = qr_decompose_2x2(A, cordic);
    
    std::cout << std::fixed << std::setprecision(4);
    std::cout << "Input A:\n";
    std::cout << "  [" << A.a00 << ", " << A.a01 << "]\n";
    std::cout << "  [" << A.a10 << ", " << A.a11 << "]\n";
    
    std::cout << "\nQ (orthogonal):\n";
    std::cout << "  [" << result.Q.a00 << ", " << result.Q.a01 << "]\n";
    std::cout << "  [" << result.Q.a10 << ", " << result.Q.a11 << "]\n";
    
    std::cout << "\nR (upper triangular):\n";
    std::cout << "  [" << result.R.a00 << ", " << result.R.a01 << "]\n";
    std::cout << "  [" << result.R.a10 << ", " << result.R.a11 << "]\n";
}

void demo_qr_complex() {
    std::cout << "\n=== Complex QR Decomposition Demo ===\n";
    
    CordicConfig cfg;
    cfg.iterations = 24;
    cfg.enable_fixed_point = false;
    Cordic cordic(cfg);
    
    CMatrix2x2 A = {
        Complex(3.0, 1.0), Complex(2.0, -1.0),
        Complex(1.0, 2.0), Complex(4.0, 3.0)
    };
    
    auto result = cqr_decompose_2x2(A, cordic);
    
    auto fmt = [](const Complex& c) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(4);
        oss << "(" << c.real() << ", " << c.imag() << ")";
        return oss.str();
    };
    
    std::cout << "Input A:\n";
    std::cout << "  [" << fmt(A.a00) << ", " << fmt(A.a01) << "]\n";
    std::cout << "  [" << fmt(A.a10) << ", " << fmt(A.a11) << "]\n";
    
    std::cout << "\nQ (unitary):\n";
    std::cout << "  [" << fmt(result.Q.a00) << ", " << fmt(result.Q.a01) << "]\n";
    std::cout << "  [" << fmt(result.Q.a10) << ", " << fmt(result.Q.a11) << "]\n";
    
    std::cout << "\nR (upper triangular):\n";
    std::cout << "  [" << fmt(result.R.a00) << ", " << fmt(result.R.a01) << "]\n";
    std::cout << "  [" << fmt(result.R.a10) << ", " << fmt(result.R.a11) << "]\n";
}

int main(int argc, char* argv[]) {
    bool verbose = false;
    
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--verbose") == 0 || std::strcmp(argv[i], "-v") == 0) {
            verbose = true;
        } else if (std::strcmp(argv[i], "--help") == 0 || std::strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            std::cerr << "Unknown option: " << argv[i] << "\n";
            print_usage(argv[0]);
            return 1;
        }
    }
    
    std::cout << "========================================\n";
    std::cout << " Standalone CORDIC & QR Decomposition\n";
    std::cout << "========================================\n";
    std::cout << "\nRunning tests...\n";
    
    try {
        // CORDIC tests
        run_cordic_tests(verbose);
        
        // Real QR tests
        run_qr2x2_tests(verbose);
        run_qr4x4_tests(verbose);
        
        // Complex QR tests
        run_cqr2x2_tests(verbose);
        run_cqr4x4_tests(verbose);
        
        // Full fixed-point tests (all operations quantized)
        run_qr4x4_fixed_tests(verbose);
        run_cqr4x4_fixed_tests(verbose);
        
        std::cout << "\n========================================\n";
        std::cout << " All tests passed!\n";
        std::cout << "========================================\n";
        
        // Show demos
        demo_cordic();
        demo_qr_real();
        demo_qr_complex();
        
        std::cout << "\n========================================\n";
        std::cout << " Demo complete.\n";
        std::cout << "========================================\n";
        
    } catch (const std::exception& e) {
        std::cerr << "\nTest FAILED: " << e.what() << "\n";
        return 1;
    }
    
    return 0;
}

