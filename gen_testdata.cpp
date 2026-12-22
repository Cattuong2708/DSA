#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <string_view>
#include <vector>

namespace fs = std::filesystem;

static void saveAndReport(const fs::path& p, const void* data, size_t n) {
    std::ofstream out(p, std::ios::binary);
    if (!out) throw std::runtime_error("Cannot open: " + p.string());
    if (n) out.write(static_cast<const char*>(data), static_cast<std::streamsize>(n));

    uint64_t freq[256] = {};
    const auto* bytes = static_cast<const uint8_t*>(data);
    for (size_t i = 0; i < n; ++i) ++freq[bytes[i]];

    int k = 0;
    double H = 0.0;
    for (uint64_t c : freq) {
        if (!c) continue;
        ++k;
        double prob = static_cast<double>(c) / static_cast<double>(n);
        H -= prob * std::log2(prob);
    }
    std::cout << std::left << std::setw(26) << p.filename().string()
              << std::right << std::setw(12) << n << std::setw(8) << k
              << std::setw(13) << std::fixed << std::setprecision(4) << H << "\n";
}
static void saveAndReport(const fs::path& p, std::string_view s) { saveAndReport(p, s.data(), s.size()); }
static void saveAndReport(const fs::path& p, const std::vector<uint8_t>& v) { saveAndReport(p, v.data(), v.size()); }

static void createPlainText(const fs::path& p, size_t targetBytes) {
    static const std::string_view sentences[] = {
        "Huffman coding builds an optimal prefix-free binary tree from byte frequencies.\n",
        "The quick brown fox jumps over the lazy dog while testing entropy bounds.\n",
        "Frequent symbols receive shorter bit codes, so skewed text files shrink well.\n",
        "Shannon entropy gives the theoretical lower bound H <= L < H + 1 per byte.\n"
    };
    std::mt19937 rng(20261222);
    std::uniform_int_distribution<size_t> dist(0, std::size(sentences) - 1);
    std::string out;
    out.reserve(targetBytes + 128);
    for (int i = 1; out.size() < targetBytes; ++i) {
        out += sentences[dist(rng)];
        if (i % 5 == 0) out += '\n';
    }
    saveAndReport(p, out);
}

static void createSourceCode(const fs::path& p, size_t targetBytes) {
    std::string out;
    out.reserve(targetBytes + 512);
    for (int i = 0; out.size() < targetBytes; ++i) {
        out += "#include <vector>\nstruct Node_" + std::to_string(i)
             + " { uint64_t freq; int sym; Node_" + std::to_string(i) + "* left; };\n"
             + "inline int hash_" + std::to_string(i) + "(int x) {\n"
             + "    int acc = x + " + std::to_string((i * 17) % 997) + ";\n"
             + "    for (int k = 0; k < 8; ++k) acc ^= (acc << 1) + k;\n"
             + "    return acc;\n}\n\n";
    }
    saveAndReport(p, out);
}

static void createUncompressedBmp(const fs::path& p, uint32_t w, uint32_t h) {
    const uint32_t stride = ((w * 3u + 3u) / 4u) * 4u, pixBytes = stride * h, fileSize = 54u + pixBytes;
    std::vector<uint8_t> bmp = {'B', 'M'};
    bmp.reserve(fileSize);

    for (auto [val, len] : std::initializer_list<std::pair<uint32_t, int>>{
             {fileSize, 4}, {0, 4}, {54, 4}, {40, 4}, {w, 4}, {h, 4},
             {1, 2}, {24, 2}, {0, 4}, {pixBytes, 4}, {2835, 4}, {2835, 4}, {0, 4}, {0, 4}})
        for (int i = 0; i < len; ++i) bmp.push_back(static_cast<uint8_t>((val >> (8 * i)) & 0xFFu));

    for (uint32_t y = 0; y < h; ++y) {
        for (uint32_t x = 0; x < w; ++x) {
            uint8_t r = 240, g = 244, b = 248;
            if (y < 60) { r = 35; g = 90; b = 150; }
            else if (x >= 40 && x < 140 && y >= 90 && y < 190) { r = 220; g = 80; b = 60; }
            else if (x >= 180 && x < 280 && y >= 90 && y < 190) {
                r = 40; g = static_cast<uint8_t>(120 + ((x - 180) / 10) * 10); b = 90;
            }
            bmp.insert(bmp.end(), {b, g, r});
        }
        bmp.insert(bmp.end(), stride - w * 3u, 0);
    }
    saveAndReport(p, bmp);
}

int main() {
    try {
        fs::path dir = "testdata";
        fs::create_directories(dir);
        std::cout << std::left << std::setw(26) << "File" << std::right << std::setw(12) << "Size (B)"
                  << std::setw(8) << "k" << std::setw(14) << "Entropy H\n" << std::string(60, '-') << "\n";

        saveAndReport(dir / "edge_empty.txt", "");
        saveAndReport(dir / "edge_single.txt", std::string(10000, 'A'));
        saveAndReport(dir / "edge_abracadabra.txt", "ABRACADABRA");
        std::vector<uint8_t> all256(256);
        std::iota(all256.begin(), all256.end(), uint8_t{0});
        saveAndReport(dir / "edge_all256.bin", all256);

        createPlainText(dir / "text_book.txt", 150000);
        createSourceCode(dir / "code_sample.cpp", 120000);
        createUncompressedBmp(dir / "image_uncompressed.bmp", 320, 240);

        std::mt19937 rng(987654321);
        std::uniform_int_distribution<int> dist(0, 255);
        std::vector<uint8_t> rnd(150000);
        for (auto& b : rnd) b = static_cast<uint8_t>(dist(rng));
        saveAndReport(dir / "compressed_random.bin", rnd);

        std::string log;
        log.reserve(200128);
        for (int id = 0; log.size() < 200000; ++id)
            log += (id % 10 == 0) ? "[WARN]  id=000000 status=RETRY\n" : "[INFO]  id=000000 status=OK   \n";
        saveAndReport(dir / "repetitive_log.txt", log);
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
}