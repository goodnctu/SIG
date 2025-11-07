#!/usr/bin/env python3
'''Plot BER/PER curves for the ITPP BPSK AWGN sweep.'''
import argparse
import re
from pathlib import Path
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt


def parse_results(path: Path):
    if not path.exists():
        raise FileNotFoundError(f"Results file '{path}' not found. Run the BPSK test first.")

    ebno = []
    ber = []
    per = []

    for line in path.read_text().splitlines():
        line = line.strip()
        if not line or line.startswith('Frames') or line.startswith('Eb/N0') or line.startswith('Total'):
            continue
        parts = re.split(r"\s+", line)
        if len(parts) < 3:
            continue
        ebno.append(float(parts[0]))
        ber.append(float(parts[1]))
        per.append(float(parts[2]))

    if not ebno:
        raise ValueError("No data points parsed from the results file.")

    return ebno, ber, per


def main():
    parser = argparse.ArgumentParser(description="Plot BER/PER vs. Eb/N0 from bpsk_results.txt")
    parser.add_argument('-i', '--input', default='bpsk_results.txt', help='Input text file (default: bpsk_results.txt)')
    parser.add_argument('-o', '--output', default='bpsk_performance.png', help='Output image file (default: bpsk_performance.png)')
    args = parser.parse_args()

    ebno, ber, per = parse_results(Path(args.input))

    fig, ax = plt.subplots()
    ax.semilogy(ebno, ber, marker='o', label='BER')
    ax.semilogy(ebno, per, marker='s', label='PER')
    ax.set_xlabel('Eb/N0 (dB)')
    ax.set_ylabel('Error Rate (log scale)')
    ax.set_title('BPSK over AWGN Performance (ITPP)')
    ax.grid(True, which='both', linestyle='--', alpha=0.5)
    ax.legend()

    fig.savefig(args.output, dpi=150, bbox_inches='tight')
    print(f"Saved plot to {args.output}")


if __name__ == '__main__':
    main()
