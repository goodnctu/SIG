#include <cmath>
#include <itpp/itcomm.h>
#include <iostream>
#include <vector>
#include <chrono>

int main() {
  using namespace itpp;

  const int bits_per_frame = 10000;
  const int num_frames = 1000;

  RNG_reset(0);

  BPSK bpsk;
  std::vector<double> ebn0_dbs;
  for (double ebn0_db = 0.0; ebn0_db <= 10.0; ebn0_db += 0.5) {
    ebn0_dbs.push_back(ebn0_db);
  }

  std::cout << "Frames per point: " << num_frames
            << " (" << bits_per_frame << " bits/frame)"
            << std::endl;
  std::cout << "Eb/N0(dB)	BER		PER" << std::endl;

  auto start_time = std::chrono::high_resolution_clock::now();

  for (double ebn0_db : ebn0_dbs) {
    AWGN_Channel awgn;
    const double ebn0_linear = std::pow(10.0, ebn0_db / 10.0);
    const double noise_variance = 1.0 / (2.0 * ebn0_linear);
    awgn.set_noise(noise_variance);

    BERC berc;
    BLERC blerc(bits_per_frame);

    for (int frame = 0; frame < num_frames; ++frame) {
      bvec tx_bits = randb(bits_per_frame);
      vec tx_symbols = bpsk.modulate_bits(tx_bits);
      vec rx_symbols = awgn(tx_symbols);
      bvec rx_bits = bpsk.demodulate_bits(rx_symbols);

      berc.count(tx_bits, rx_bits);
      blerc.count(tx_bits, rx_bits);
    }

    std::cout << ebn0_db << "	"
              << berc.get_errorrate() << "	"
              << blerc.get_errorrate() << std::endl;
  }

  auto end_time = std::chrono::high_resolution_clock::now();
  auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
  std::cout << "Time taken: " << duration.count() / 1000.0 << " seconds" << std::endl;

  return 0;
}
