#include <chrono>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

int main() {
  const std::size_t bits_per_frame = 10000;
  const std::size_t num_frames = 1000;

  std::vector<double> ebn0_dbs;
  for (double ebn0_db = 0.0; ebn0_db <= 10.0; ebn0_db += 0.5) {
    ebn0_dbs.push_back(ebn0_db);
  }

  std::mt19937_64 rng(0);
  std::bernoulli_distribution bit_dist(0.5);

  std::cout << "Frames per point: " << num_frames
            << " (" << bits_per_frame << " bits/frame)" << std::endl;
  std::cout << "Eb/N0(dB)	BER		PER" << std::endl;

  const auto sweep_start = std::chrono::steady_clock::now();

  for (double ebn0_db : ebn0_dbs) {
    const double ebn0_linear = std::pow(10.0, ebn0_db / 10.0);
    const double noise_variance = 1.0 / (2.0 * ebn0_linear);
    const double noise_std = std::sqrt(noise_variance);
    std::normal_distribution<double> noise_dist(0.0, noise_std);

    std::uint64_t bit_errors = 0;
    std::uint64_t frame_errors = 0;

    for (std::size_t frame = 0; frame < num_frames; ++frame) {
      bool frame_error = false;

      for (std::size_t bit_idx = 0; bit_idx < bits_per_frame; ++bit_idx) {
        const bool bit = bit_dist(rng);
        const double tx_symbol = bit ? 1.0 : -1.0;
        const double rx_symbol = tx_symbol + noise_dist(rng);
        const bool detected_bit = rx_symbol >= 0.0;

        if (detected_bit != bit) {
          ++bit_errors;
          frame_error = true;
        }
      }

      if (frame_error) {
        ++frame_errors;
      }
    }

    const double total_bits = static_cast<double>(bits_per_frame) *
                              static_cast<double>(num_frames);
    const double ber = static_cast<double>(bit_errors) / total_bits;
    const double per = static_cast<double>(frame_errors) /
                       static_cast<double>(num_frames);

    std::cout << std::fixed << std::setprecision(1) << ebn0_db << "	"
              << std::setprecision(8) << ber << "	"
              << per << std::endl;
  }

  const auto sweep_end = std::chrono::steady_clock::now();
  const std::chrono::duration<double> elapsed = sweep_end - sweep_start;
  std::cout << "Total elapsed time: " << elapsed.count() << " s"
            << std::endl;

  return 0;
}
