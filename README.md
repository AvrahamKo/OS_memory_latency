# OS Memory Latency

This benchmark estimates how array size affects random and sequential access latency.

## Build

Build with GNU Make and a C++11 compiler.

```bash
make
```

On Windows, use a compiler such as MinGW-w64's `g++`. The executable is `memory_latency.exe`.

## Run

```bash
./memory_latency 16777216 2 1000000 > results.csv
```

The arguments are `max_size` in bytes, a growth `factor` greater than 1, and a positive `repeat` count. The sweep starts at one 8-byte element and multiplies the element count by `factor`, rounding up to a whole element at each step. Each measurement uses at least as many iterations as the array has elements.

Each CSV row contains the array size in bytes, the random access estimate, and the sequential access estimate. There is no header. Both estimates subtract a matching loop baseline and are reported in nanoseconds per access. Timing noise can produce small negative values.

## Plot

```bash
python3 -m pip install matplotlib
python3 plot_example.py results.csv --output results.png
```

Omit `--output` to open the plot interactively. Supply `--l1`, `--l2`, or `--l3` with cache sizes in bytes to add reference lines. The latency axis uses a symmetric log scale to display zero and negative estimates.
