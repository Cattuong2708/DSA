# Huffman Coding for Data Compression

Final project for Data Structures and Algorithms (DASA240179E_01FIE).
Topic: Priority Queue Application - Huffman Coding for Data Compression.
Student: Le Cat Tuong - 25110074 (individual project).
Supervisor: Huynh Xuan Phung.

## Build and Run

Requirement: a C++17 compiler (g++).

```
g++ -O2 -std=c++17 -o huffman_week1 huffman_week1.cpp
./huffman_week1 tests/abracadabra.txt
```

On Windows (PowerShell), run `.\huffman_week1.exe tests\abracadabra.txt` if the program was compiled to an .exe file.

The program reads the input file byte by byte and prints a table with each byte, its frequency and its Huffman code. It then prints the original size and the total payload size in bits after encoding.

## Repository Structure

- `huffman_week1.cpp`: week 1 prototype source code.
- `tests/`: test inputs: `abracadabra.txt`, `sample.txt`, `single.txt` (one distinct byte) and `empty.txt` (empty file).
- `docs/`: week 1 report and handwritten trace images.

## Current Status (Week 1)

Implemented:
- Byte frequency counting over all 256 byte values.
- Hand-written binary Min-Heap (push, pop, siftUp, siftDown); no library heap is used.
- Huffman tree construction by repeatedly merging the two lowest-frequency nodes.
- Code table generation by tree traversal (left = 0, right = 1).
- Edge cases: empty input and input with a single distinct byte.

Not implemented yet (planned for week 2):
- Bitstream encoding, file header design, padding handling and decoding.

## Test Results

| Input | Result |
| --- | --- |
| `ABRACADABRA` | 23-bit payload (original 88 bits), matches the hand trace |
| `AAAAABBBCC` | 15-bit payload (original 80 bits) |
| Empty file | No tree is built, no error |
| `aaaa` | Code `0`, 4-bit payload |