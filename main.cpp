#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include "huffman.hpp"

using namespace huff;
namespace fs = std::filesystem;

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

static void runBenchmark(bool forceHuffman = false) {
    const char* files[] = {
        "edge_empty.txt", "edge_single.txt", "edge_abracadabra.txt", "edge_all256.bin",
        "text_book.txt", "code_sample.cpp", "image_uncompressed.bmp",
        "compressed_random.bin", "repetitive_log.txt"
    };
    auto msSince = [](auto t0) {
        return std::chrono::duration<double, std::milli>(
            std::chrono::high_resolution_clock::now() - t0).count();
    };

    fs::create_directories("docs");
    std::ofstream csv("docs/benchmark_results.csv");
    csv << "File,Mode,Orig_Bytes,Comp_Bytes,Saved_Pct,Entropy_H,Avg_Code_Len_L,Total_Bits_Per_Byte,Enc_ms,Dec_ms,Verify\n";

    std::printf("%-24s %-8s %9s %9s %8s %7s %7s %8s %8s %6s\n%s\n",
                "File", "Mode", "Orig(B)", "Comp(B)", "Saved%", "H", "L", "Enc(ms)", "Dec(ms)", "Status",
                std::string(103, '-').c_str());

    const int RUNS = 5;
    for (const char* name : files) {
        fs::path inPath = fs::path("testdata") / name;
        if (!fs::exists(inPath)) {
            std::fprintf(stderr, "missing: %s\n", inPath.string().c_str());
            continue;
        }

        Bytes data = readFile(inPath.string());
        FreqTable f = countFrequencies(data);
        Stats st{};
        Bytes packed, restored;
        double tEnc = 0.0, tDec = 0.0;

        for (int r = 0; r < RUNS; ++r) {
            auto t0 = std::chrono::high_resolution_clock::now();
            packed = (forceHuffman && !data.empty()) ? compressHuffman(data, &st) : compress(data, &st);
            tEnc += msSince(t0);

            t0 = std::chrono::high_resolution_clock::now();
            restored = decompress(packed);
            tDec += msSince(t0);
        }

        bool ok = (restored == data);
        double H = st.originalSize ? entropy(f, st.originalSize) : 0.0;
        double L = (st.originalSize && st.mode == 1) ? (double)st.payloadBits / (double)st.originalSize
                                                     : (st.originalSize ? (double)st.compressedSize * 8.0 / (double)st.originalSize : 0.0);
        double totalBpb = st.originalSize ? (double)st.compressedSize * 8.0 / (double)st.originalSize : 0.0;
        double savedPct = st.originalSize ? (1.0 - (double)st.compressedSize / (double)st.originalSize) * 100.0 : 0.0;
        const char* modeStr = st.mode ? "huffman" : "stored";

        std::printf("%-24s %-8s %9llu %9llu %7.2f%% %7.4f %7.4f %8.3f %8.3f %6s\n",
                    name, modeStr,
                    (unsigned long long)st.originalSize, (unsigned long long)st.compressedSize,
                    savedPct, H, L, tEnc / RUNS, tDec / RUNS, ok ? "PASS" : "FAIL");

        csv << name << ',' << modeStr << ',' << st.originalSize << ',' << st.compressedSize << ','
            << savedPct << ',' << H << ',' << L << ',' << totalBpb << ','
            << (tEnc / RUNS) << ',' << (tDec / RUNS) << ',' << (ok ? "PASS\n" : "FAIL\n");
    }
    std::printf("\nSaved CSV to docs/benchmark_results.csv\n");
}

int main(int argc, char** argv) {
    try {
        if (argc >= 2 && (std::string(argv[1]) == "--benchmark" || std::string(argv[1]) == "benchmark")) {
            const bool force = (argc >= 3 && std::string(argv[2]) == "--huffman");
            runBenchmark(force);
        } else if (argc >= 3 && std::string(argv[1]) == "codes") {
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
            std::cerr << "usage:\n  huffman codes <file>\n  huffman compress <in> <out> [--huffman]\n"
                         "  huffman decompress <in> <out>\n  huffman verify <file>\n"
                         "  huffman --benchmark [--huffman]\n";
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}