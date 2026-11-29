# OS 24 EX1
import argparse
import csv
import math

import matplotlib.pyplot as plt


def positive_bytes(value):
    size = int(value)
    if size <= 0:
        raise argparse.ArgumentTypeError("cache size must be positive")
    return size


def main():
    parser = argparse.ArgumentParser(description="Plot memory latency benchmark results.")
    parser.add_argument("csv_file", help="CSV produced by memory_latency")
    parser.add_argument("--output", help="save the plot to a file instead of displaying it")
    parser.add_argument("--l1", type=positive_bytes, help="L1 cache size in bytes")
    parser.add_argument("--l2", type=positive_bytes, help="L2 cache size in bytes")
    parser.add_argument("--l3", type=positive_bytes, help="L3 cache size in bytes")
    args = parser.parse_args()

    sizes = []
    random_latencies = []
    sequential_latencies = []
    try:
        with open(args.csv_file, encoding="utf-8-sig", newline="") as source:
            for line, row in enumerate(csv.reader(source), start=1):
                try:
                    size, random, sequential = row
                    size, random, sequential = int(size), float(random), float(sequential)
                    if size <= 0 or not (math.isfinite(random) and math.isfinite(sequential)):
                        raise ValueError
                except ValueError:
                    parser.error(f"{args.csv_file}:{line}: expected byte count and two finite latencies")
                sizes.append(size)
                random_latencies.append(random)
                sequential_latencies.append(sequential)
    except (OSError, UnicodeError, csv.Error) as error:
        parser.error(str(error))
    if not sizes:
        parser.error(f"{args.csv_file}: no measurements found")

    fig, ax = plt.subplots(layout="constrained")
    ax.plot(sizes, random_latencies, ".-", label="Random access")
    ax.plot(sizes, sequential_latencies, ".-", label="Sequential access")
    ax.set_xscale("log", base=2)
    ax.set_yscale("symlog", linthresh=1)
    for label, size, color in (("L1", args.l1, "red"), ("L2", args.l2, "green"),
                               ("L3", args.l3, "brown")):
        if size is not None:
            ax.axvline(size, label=f"{label} ({size:,} B)", color=color, linestyle="--")
    ax.set_xlabel("Array size (bytes)")
    ax.set_ylabel("Estimated latency (ns per access)")
    ax.set_title("Memory access latency")
    ax.legend()

    if args.output:
        fig.savefig(args.output)
    else:
        plt.show()


if __name__ == "__main__":
    main()
