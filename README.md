# Huffman Coding for Data Compression

Final project for Data Structures and Algorithms (DASA240179E_01FIE).
Topic: Priority Queue Application - Huffman Coding for Data Compression.
Student: Le Cat Tuong - 25110074 (individual project).
Supervisor: Huynh Xuan Phung.

## Build and Run

Requirement: a C++17 compiler (g++).

```
g++ -O2 -std=c++17 -o huffman main.cpp
```

Commands (on Windows PowerShell use `.\huffman.exe` instead of `./huffman`):

```
./huffman codes <file>                       print frequency table and code table
./huffman compress <in> <out> [--huffman]    compress (--huffman: never fall back to stored mode)
./huffman decompress <in> <out>              restore the original file
./huffman verify <file>                      compress + decompress in memory and compare
```

Example:

```
./huffman compress test/data/text_synthetic.txt text.hfm
./huffman decompress text.hfm text_restored.txt
```

Check that the restored file is byte-for-byte identical:
`cmp a b` on Linux/macOS, `fc /b a b` on Windows (cmd), or `./huffman verify <file>`.

## Tests

```
python test/make_testdata.py          # creates test/data/ (fixed seed, reproducible)
g++ -O2 -std=c++17 -I. -o unit_tests test/unit_tests.cpp
./unit_tests
```

The unit tests include the week 1 hand traces (Min-Heap with 9, 4, 7, 1, 8 and the
ABRACADABRA code table, 23 bits), edge cases (empty file, one byte, one distinct
byte, all 256 byte values, Fibonacci frequencies), 200 random round trips and
rejection of corrupted files.

## Repository Structure

- `huffman.hpp`: core library (Node, hand-written MinHeap, tree building, code table, bit I/O, file format, compress/decompress).
- `main.cpp`: command line front end.
- `huffman_week1.cpp`: the week 1 prototype (kept for history).
- `test/unit_tests.cpp`: unit tests. `test/make_testdata.py`: test file generator.
- `docs/`: weekly reports and hand-written traces.

## File Format

| Offset | Size | Field |
| --- | --- | --- |
| 0 | 3 | magic `HFM` |
| 3 | 1 | mode: 0 = stored (raw copy), 1 = Huffman |
| 4 | 8 | original size n (little-endian) |
| 12 | 2 | (mode 1) k = number of distinct bytes, 1..256 |
| 14 | 9k | (mode 1) k pairs: byte (1) + frequency (8), bytes in ascending order |
| ... | | payload bitstream, most significant bit first, last byte padded with zero bits |

The decoder rebuilds the exact same tree from the frequency table, because nodes
are ordered by (frequency, smallest byte in the subtree) which is a strict total order.
`compress` keeps whichever of stored mode and Huffman mode is smaller.

## Status

Week 1: frequency count, hand-written Min-Heap, Huffman tree, code table.
Week 2: bitstream encoding, file header, decoding, stored-mode fallback, unit tests, round trip on all test files.
Week 3 (planned): benchmark harness, empirical vs theoretical analysis, one optimization attempt.
