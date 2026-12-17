#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include "huffman.hpp"

using namespace huff;

static Bytes readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open " + path);
    return Bytes(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}
static void writeFile(const std::string& path, const Bytes& b) {
    std::ofstream out(path, std::ios::binary);
    if (!out) throw std::runtime_error("cannot write " + path);
    out.write((const char*)b.data(), (std::streamsize)b.size());
}
static void report(const Stats& s, const FreqTable* f) {
    double ratio = s.originalSize ? 100.0 * (double)s.compressedSize / (double)s.originalSize : 0.0;
    std::printf("mode: %s\n", s.mode ? "huffman" : "stored");
    std::printf("original: %llu bytes, compressed: %llu bytes (%.2f%% of original)\n",
                (unsigned long long)s.originalSize, (unsigned long long)s.compressedSize, ratio);
    if (s.mode == 1) {
        std::printf("distinct bytes k=%d, header=%zu bytes, payload=%llu bits\n",
                    s.distinct, s.headerBytes, (unsigned long long)s.payloadBits);
        if (f) {
            double H = entropy(*f, s.originalSize);
            double L = (double)s.payloadBits / (double)s.originalSize;
            std::printf("entropy H=%.4f bit/byte, average code length L=%.4f bit/byte\n", H, L);
        }
    }
}

int main(int argc, char** argv) {
    try {
        if (argc >= 3 && std::string(argv[1]) == "codes") {
            Bytes data = readFile(argv[2]);
            FreqTable f = countFrequencies(data);
            Tree t = buildTree(f);
            if (!t.root) { std::cout << "Empty input: no tree.\n"; return 0; }
            auto codes = makeCodes(t);
            std::cout << "Byte\tChar\tFreq\tCode\n";
            for (int s = 0; s < 256; ++s) {
                if (!f[s]) continue;
                std::string ch = (s >= 33 && s <= 126) ? std::string(1, (char)s) : "-";
                std::cout << s << "\t" << ch << "\t" << f[s] << "\t" << codes[s] << "\n";
            }
            std::cout << "Original: " << data.size() * 8 << " bits, payload: " << payloadBits(f, codes) << " bits\n";
        } else if (argc >= 4 && std::string(argv[1]) == "compress") {
            const bool force = (argc >= 5 && std::string(argv[4]) == "--huffman");
            Bytes data = readFile(argv[2]);
            Stats st;
            Bytes out = (force && !data.empty()) ? compressHuffman(data, &st) : compress(data, &st);
            writeFile(argv[3], out);
            FreqTable f = countFrequencies(data);
            report(st, &f);
        } else if (argc >= 4 && std::string(argv[1]) == "decompress") {
            Bytes out = decompress(readFile(argv[2]));
            writeFile(argv[3], out);
            std::printf("restored %zu bytes\n", out.size());
        } else if (argc >= 3 && std::string(argv[1]) == "verify") {
            Bytes data = readFile(argv[2]);
            Stats st;
            Bytes packed = compress(data, &st);
            bool ok = (decompress(packed) == data);
            FreqTable f = countFrequencies(data);
            report(st, &f);
            std::printf("round trip: %s\n", ok ? "IDENTICAL (byte for byte)" : "MISMATCH");
            return ok ? 0 : 2;
        } else {
            std::cerr << "usage:\n  huffman codes <file>\n  huffman compress <in> <out>\n"
                         "  huffman decompress <in> <out>\n  huffman verify <file>\n";
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
