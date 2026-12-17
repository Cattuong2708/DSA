#include <cstdio>
#include <random>
#include "huffman.hpp"

using namespace huff;

static int checks = 0, failures = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        ++checks;                                                                \
        if (!(cond)) { ++failures; std::printf("  FAIL line %d: %s\n", __LINE__, #cond); } \
    } while (0)

static Bytes bytesOf(const std::string& s) { return Bytes(s.begin(), s.end()); }
static bool roundTrips(const Bytes& b) {
    bool ok = decompress(compress(b)) == b;
    if (!b.empty()) ok = ok && decompress(compressHuffman(b)) == b;
    return ok;
}
template <class F> static bool throwsError(F f) { try { f(); } catch (const std::exception&) { return true; } return false; }

static void run(const char* name, void (*fn)()) {
    int before = failures;
    fn();
    std::printf("[%s] %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void testHeapHandTrace() {
    Tree t;
    MinHeap h;
    auto freqs = [&] { std::vector<uint64_t> v; for (Node* n : h.data()) v.push_back(n->freq); return v; };
    for (int v : {9, 4, 7, 1, 8}) h.push(t.make(v, v, v));
    CHECK((freqs() == std::vector<uint64_t>{1, 4, 7, 9, 8}));
    Node* m = h.pop();
    CHECK(m->freq == 1);
    CHECK((freqs() == std::vector<uint64_t>{4, 8, 7, 9}));
}

static void testHeapSortsRandom() {
    std::mt19937 rng(12345);
    Tree t;
    MinHeap h;
    for (int i = 0; i < 2000; ++i) { uint64_t v = rng() % 500; h.push(t.make(v, i % 256, i)); }
    uint64_t prev = 0;
    bool sorted = true;
    while (!h.empty()) { uint64_t v = h.pop()->freq; if (v < prev) sorted = false; prev = v; }
    CHECK(sorted);
    CHECK(throwsError([&] { h.pop(); }));
}

static void testAbracadabraHandTrace() {
    Bytes in = bytesOf("ABRACADABRA");
    FreqTable f = countFrequencies(in);
    Tree t = buildTree(f);
    auto c = makeCodes(t);
    CHECK(c['A'] == "0");
    CHECK(c['R'] == "10");
    CHECK(c['B'] == "110");
    CHECK(c['C'] == "1110");
    CHECK(c['D'] == "1111");
    CHECK(payloadBits(f, c) == 23);
    uint64_t internal = 0;
    for (const auto& n : t.pool) if (!n->isLeaf()) internal += n->freq;
    CHECK(internal == 23);
    uint64_t kraft = 0;
    for (const auto& s : c) if (!s.empty()) kraft += 1ull << (4 - s.size());
    CHECK(kraft == (1ull << 4));
    CHECK(roundTrips(in));
    Stats st;
    Bytes packed = compressHuffman(in, &st);
    CHECK(st.payloadBits == 23);
    CHECK(packed.size() == st.headerBytes + 3);
    CHECK(decompress(packed) == in);
}

static void testEdgeCases() {
    CHECK(roundTrips(Bytes{}));
    CHECK(compress(Bytes{}).size() == kFixedHeader);
    CHECK(roundTrips(bytesOf("x")));
    Bytes aaaa = bytesOf("aaaa");
    Stats st;
    CHECK(decompress(compressHuffman(aaaa, &st)) == aaaa);
    CHECK(st.mode == 1 && st.payloadBits == 4);
    CHECK(compress(aaaa).size() == kFixedHeader + 4);
    CHECK(throwsError([&] { compressHuffman(Bytes{}); }));
    Bytes big(100000, 'z');
    CHECK(roundTrips(big));
    Stats s2;
    compress(big, &s2);
    CHECK(s2.mode == 1 && s2.payloadBits == 100000);
    Bytes abab = bytesOf("abab");
    FreqTable f = countFrequencies(abab);
    auto c = makeCodes(buildTree(f));
    CHECK(payloadBits(f, c) == 4);
    CHECK(roundTrips(abab));
}

static void testAll256() {
    Bytes in;
    for (int i = 0; i < 256; ++i) in.push_back((uint8_t)i);
    FreqTable f = countFrequencies(in);
    auto c = makeCodes(buildTree(f));
    bool all8 = true;
    for (const auto& s : c) if (s.size() != 8) all8 = false;
    CHECK(all8);
    CHECK(payloadBits(f, c) == 2048);
    CHECK(roundTrips(in));
}

static void testFibonacciDeepTree() {
    Bytes in;
    uint64_t a = 1, b = 1;
    const int k = 20;
    for (int s = 0; s < k; ++s) {
        in.insert(in.end(), (size_t)a, (uint8_t)s);
        uint64_t nx = a + b; a = b; b = nx;
    }
    FreqTable f = countFrequencies(in);
    auto c = makeCodes(buildTree(f));
    size_t longest = 0;
    for (const auto& s : c) longest = std::max(longest, s.size());
    CHECK(longest == (size_t)(k - 1));
    CHECK(roundTrips(in));
}

static void testRoundTripVarious() {
    std::mt19937 rng(7);
    for (int trial = 0; trial < 200; ++trial) {
        size_t n = rng() % 3000;
        int alphabet = 1 + (int)(rng() % 256);
        Bytes b(n);
        for (auto& x : b) x = (uint8_t)(rng() % alphabet);
        CHECK(roundTrips(b));
    }
    Bytes text = bytesOf("the quick brown fox jumps over the lazy dog. ");
    Bytes rep;
    for (int i = 0; i < 500; ++i) rep.insert(rep.end(), text.begin(), text.end());
    CHECK(roundTrips(rep));
    Stats st;
    compress(rep, &st);
    CHECK(st.mode == 1 && st.compressedSize < rep.size());
}

static void testStoredFallbackForRandom() {
    std::mt19937 rng(99);
    Bytes b(50000);
    for (auto& x : b) x = (uint8_t)rng();
    Stats st;
    Bytes out = compress(b, &st);
    CHECK(st.mode == 0);
    CHECK(out.size() == b.size() + kFixedHeader);
    CHECK(decompress(out) == b);
}

static void testDeterministic() {
    Bytes in = bytesOf("mississippi river banks and bridges");
    CHECK(compress(in) == compress(in));
}

static void testCorruptInputRejected() {
    Bytes text = bytesOf("ABRACADABRA ");
    Bytes in;
    for (int i = 0; i < 50; ++i) in.insert(in.end(), text.begin(), text.end());
    Bytes good = compressHuffman(in);
    CHECK(good[3] == 1);
    Bytes bad = good;
    bad[0] = 'X';
    CHECK(throwsError([&] { decompress(bad); }));
    bad = good; bad.resize(good.size() - 1);
    CHECK(throwsError([&] { decompress(bad); }));
    bad = good; bad[kFixedHeader + 2 + 1] ^= 0x01;
    CHECK(throwsError([&] { decompress(bad); }));
    bad = good; bad.push_back(0);
    CHECK(throwsError([&] { decompress(bad); }));
    CHECK(throwsError([&] { decompress(Bytes{1, 2, 3}); }));
}

int main() {
    run("heap: hand trace 9,4,7,1,8 + extract-min", testHeapHandTrace);
    run("heap: 2000 random pushes pop in sorted order", testHeapSortsRandom);
    run("ABRACADABRA: hand-traced codes, 23 bits, Kraft, cost identity", testAbracadabraHandTrace);
    run("edge cases: empty, 1 byte, one distinct byte, two bytes", testEdgeCases);
    run("all 256 byte values: balanced tree, 2048 bits", testAll256);
    run("Fibonacci frequencies: depth k-1 = 19", testFibonacciDeepTree);
    run("200 random inputs round-trip + repeated text", testRoundTripVarious);
    run("random data falls back to stored mode (+12 bytes)", testStoredFallbackForRandom);
    run("compression is deterministic", testDeterministic);
    run("corrupted files are rejected", testCorruptInputRejected);
    std::printf("\n%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
