# Priority Queue Application: Huffman Coding for Data Compression

**Course:** Data Structures and Algorithms (`DASA240179E_01FIE`) — Project #23 (`HEAP`)  
**University:** Ho Chi Minh City University of Technology and Engineering (HCM-UTE) — Faculty of Advanced Education  
**Supervising Lecturer:** Huỳnh Xuân Phụng  
**Student:** Lê Cát Tường (`25110074`)  
**Repository:** [https://github.com/Cattuong2708/DSA](https://github.com/Cattuong2708/DSA)

---

## Overview

This project implements a lossless file compression and decompression utility in C++17 based on **Huffman Coding** and a custom **Binary Min-Heap** priority queue. In addition to core encoding/decoding, the tool includes a self-contained binary archive format (`.hfm`), automatic `stored`-mode fallback to prevent expansion on tiny or high-entropy inputs, strict corrupt-archive validation, and an automated `--benchmark` suite that evaluates compression efficiency against Shannon's noiseless source coding theorem ($H \le L < H + 1$).

### Key Features

- **Custom Binary Min-Heap (`huffman.hpp`):** Array-backed Min-Heap (`siftUp`, `siftDown`) with deterministic tie-breaking `(freq, minSym)` so identical frequency tables always construct the exact same canonical tree.
- **Bit-Level Stream I/O (`BitWriter` & `BitReader`):** Packs variable-length prefix codes MSB-to-LSB with zero-padding in the final byte, stopping strictly at `original_size` during decoding.
- **Anti-Expansion Optimization (`stored` Mode):** Automatically switches to a compact 12-byte header + raw payload whenever Huffman coding cannot reduce file size, bounding worst-case overhead to `+12 bytes` and speeding up decompression on incompressible data by ~20×.
- **Corrupt-Archive Validation:** Detects invalid magic bytes, unknown modes, truncated headers or frequency tables, non-ascending symbol entries, frequency mismatches, unexpected EOF, non-zero trailing padding bits, and trailing garbage data.
- **Automated Benchmarking (`--benchmark`):** Profiles all 9 test files in `testdata/`, verifies 100% byte-for-byte restoration (`9/9 PASS`), and exports metrics to `docs/benchmark_results.csv`.

---

## Repository Structure

```text
DSA/
├── main.cpp                         # CLI subcommands, .hfm serialization, and --benchmark runner
├── huffman.hpp                      # Node, binary Min-Heap, buildTree, DFS code table, BitWriter/BitReader
├── testdata/                        # Reproducible 9-file benchmark corpus (4 edge cases + 5 real workloads)
│   ├── edge_empty.txt               # 0 B (k = 0)
│   ├── edge_single.txt              # 10,000 B repeated 'A' (k = 1, H = 0)
│   ├── edge_abracadabra.txt         # 11 B ("ABRACADABRA", k = 5)
│   ├── edge_all256.bin              # 256 B uniform permutation 0x00–0xFF (k = 256, H = 8.0)
│   ├── text_book.txt                # 152,383 B natural English prose
│   ├── code_sample.cpp              # 124,845 B C++ source code
│   ├── image_uncompressed.bmp       # 230,454 B uncompressed 24-bit bitmap image
│   ├── compressed_random.bin        # 150,000 B uniform pseudo-random binary stream
│   └── repetitive_log.txt           # 206,464 B structured server log file
└── docs/
    ├── benchmark_results.csv        # Exported Week 3 experimental benchmark table
    ├── chart1_entropy_vs_L.png      # Shannon entropy (H) vs. actual average code length (L)
    └── chart2_benchmark_summary.png # Space savings (%) and encoding/decoding speed (ms)
```

---

## Build & Compilation

Compile with any C++17-compliant compiler (zero external dependencies):

```bash
# Windows (MinGW / g++)
g++ -O2 -std=c++17 -Wall -Wextra -pedantic main.cpp -o huffman.exe

# Linux / macOS
g++ -O2 -std=c++17 -Wall -Wextra -pedantic main.cpp -o huffman
```

---

## CLI Usage

| Command | Description |
| :--- | :--- |
| `./huffman.exe codes <file>` | Count byte frequencies, build the Huffman tree, and display `(Byte, Char, Freq, Code)`. |
| `./huffman.exe compress <in> <out.hfm>` | Compress `<in>` into `.hfm` format and report original/compressed size, ratio, $H$, and $L$. |
| `./huffman.exe decompress <in.hfm> <out>` | Validate header, rebuild tree (or copy raw bytes in `stored` mode), and restore `<out>`. |
| `./huffman.exe verify <file>` | Run a full compress $\rightarrow$ decompress round-trip and verify 100% byte-for-byte equality. |
| `./huffman.exe --benchmark` | Execute the 9-file benchmark suite in `testdata/` and export `docs/benchmark_results.csv`. |

### Quick Example

```bash
# Inspect Huffman prefix codes
./huffman.exe codes testdata/edge_abracadabra.txt

# Compress and decompress a file
./huffman.exe compress testdata/text_book.txt text_book.hfm
./huffman.exe decompress text_book.hfm text_book_restored.txt

# Verify lossless round-trip integrity
./huffman.exe verify testdata/image_uncompressed.bmp

# Run full Week 3 benchmark suite
./huffman.exe --benchmark
```

---

## `.hfm` Binary Archive Format

Every `.hfm` file stores a self-contained header followed by the payload:

| Field | Size | Description |
| :--- | :--- | :--- |
| **Magic** | `3 bytes` | ASCII `"HFM"` (`0x48 0x46 0x4D`) identifying the archive format. |
| **Mode** | `1 byte` | `0` = Huffman compressed bitstream; `1` = Stored raw bytes. |
| **Original Size** | `8 bytes` (`uint64_t`) | Exact uncompressed byte length $n$ so decoding stops before trailing padding bits. |
| **Symbol Count ($k$)** | `2 bytes` (`uint16_t`) | Number of distinct byte values ($0 \le k \le 256$). *(Huffman mode only)* |
| **Frequency Table** | `k × 9 bytes` | `(uint8_t byte, uint64_t freq)` pairs sorted in strictly ascending byte order. *(Huffman mode only)* |
| **Payload** | Variable | Packed Huffman bitstream (zero-padded in the final byte) or raw $n$ bytes (`stored` mode). |

---

## Benchmark Results (Week 3)

Compiled with `g++ -O2 -std=c++17` and evaluated across all 9 files in `testdata/` (`9/9 PASS` byte-for-byte verification):

| File | Mode | Orig (B) | Comp (B) | Saved% | $H$ (b/B) | $L$ (b/B) | Total (b/B) | Enc (ms) | Dec (ms) | Verify |
| :--- | :---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | :---: |
| `edge_empty.txt` | `stored` | 0 | 12 | 0.00% | 0.0000 | 0.0000 | 0.0000 | 0.001 | 0.000 | PASS |
| `edge_single.txt` | `huffman` | 10,000 | 1,273 | 87.27% | 0.0000 | 1.0000 | 1.0184 | 0.039 | 0.012 | PASS |
| `edge_abracadabra.txt` | `stored` | 11 | 23 | -109.09% | 2.0404 | 16.7273 | 16.7273 | 0.006 | 0.000 | PASS |
| `edge_all256.bin` | `stored` | 256 | 268 | -4.69% | 8.0000 | 8.3750 | 8.3750 | 0.122 | 0.000 | PASS |
| `text_book.txt` | `huffman` | 152,383 | 88,548 | 41.89% | 4.5999 | 4.6286 | 4.6487 | 1.465 | 1.366 | PASS |
| `code_sample.cpp` | `huffman` | 124,845 | 74,746 | 40.13% | 4.7366 | 4.7616 | 4.7897 | 1.043 | 0.869 | PASS |
| `image_uncompressed.bmp` | `huffman` | 230,454 | 99,007 | 57.04% | 3.3598 | 3.4271 | 3.4369 | 1.718 | 1.177 | PASS |
| `compressed_random.bin` | `stored` | 150,000 | 150,012 | -0.01% | 7.9986 | 8.0006 | 8.0006 | 1.692 | 0.069 | PASS |
| `repetitive_log.txt` | `huffman` | 206,464 | 102,256 | 50.47% | 3.9140 | 3.9533 | 3.9622 | 5.033 | 1.466 | PASS |

### Experimental Visualizations

![Comparison of Shannon Entropy (H) vs. Actual Average Code Length (L)](docs/chart1_entropy_vs_L.png)

![Compression Space Savings and Speed](docs/chart2_benchmark_summary.png)

### Key Observations

1. **Shannon Source Coding Bounds ($H \le L < H + 1$):** Across all structured workloads (`text_book.txt`, `code_sample.cpp`, `image_uncompressed.bmp`, `repetitive_log.txt`), the measured average codeword length $L$ stays within `0.025–0.067 bits/byte` of the theoretical Shannon entropy limit $H$.
2. **40.13%–57.04% Space Savings on Structured Data:** Uncompressed bitmap imagery (`image_uncompressed.bmp`) and repetitive server logs (`repetitive_log.txt`) achieve over 50% size reduction.
3. **Stored-Mode Fallback on Incompressible Data:** On `compressed_random.bin` ($H = 7.9986\text{ b/B}$), automatic `stored`-mode fallback avoids writing a 2,318-byte frequency table, limiting overhead to `+12 bytes` (`0.01%`) and reducing decompression latency to `0.069 ms`.

---

## Complexity Analysis

Let $n$ be the input file size in bytes and $k$ be the number of distinct byte values ($0 \le k \le 256$):

- **Frequency Counting:** $O(n)$ single pass over input bytes.
- **Min-Heap & Huffman Tree Construction:** $O(k \log k)$ using at most $k - 1 \le 255$ heap merges.
- **Code Table Generation (DFS):** $O(k + \sum l_i) = O(k^2)$ worst-case on skewed trees (bounded since $k \le 256$).
- **Encoding & Decoding:** $O(n + B) = O(n \cdot L)$ where $B = \sum f_i l_i$ is the total compressed bit count.
- **Auxiliary Space:** $O(k)$ for the frequency array and at most $2k - 1 \le 511$ tree nodes.