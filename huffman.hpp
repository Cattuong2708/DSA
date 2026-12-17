#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace huff {

using Bytes = std::vector<uint8_t>;
using FreqTable = std::array<uint64_t, 256>;

struct Node {
    uint64_t freq;
    int symbol;
    int minSym;
    Node *left, *right;
    Node(uint64_t f, int s, int m, Node* l = nullptr, Node* r = nullptr)
        : freq(f), symbol(s), minSym(m), left(l), right(r) {}
    bool isLeaf() const { return symbol >= 0; }
};

inline bool lessNode(const Node* a, const Node* b) {
    if (a->freq != b->freq) return a->freq < b->freq;
    return a->minSym < b->minSym;
}

class MinHeap {
    std::vector<Node*> a;

    void siftUp(size_t i) {
        while (i > 0) {
            size_t p = (i - 1) / 2;
            if (!lessNode(a[i], a[p])) break;
            std::swap(a[i], a[p]);
            i = p;
        }
    }
    void siftDown(size_t i) {
        const size_t n = a.size();
        while (true) {
            size_t l = 2 * i + 1, r = l + 1, m = i;
            if (l < n && lessNode(a[l], a[m])) m = l;
            if (r < n && lessNode(a[r], a[m])) m = r;
            if (m == i) break;
            std::swap(a[i], a[m]);
            i = m;
        }
    }

public:
    bool empty() const { return a.empty(); }
    size_t size() const { return a.size(); }
    const std::vector<Node*>& data() const { return a; }
    void push(Node* x) { a.push_back(x); siftUp(a.size() - 1); }
    Node* pop() {
        if (a.empty()) throw std::logic_error("pop from empty heap");
        Node* top = a[0];
        a[0] = a.back();
        a.pop_back();
        if (!a.empty()) siftDown(0);
        return top;
    }
};

struct Tree {
    std::vector<std::unique_ptr<Node>> pool;
    Node* root = nullptr;
    Node* make(uint64_t f, int s, int m, Node* l = nullptr, Node* r = nullptr) {
        pool.push_back(std::make_unique<Node>(f, s, m, l, r));
        return pool.back().get();
    }
};

inline FreqTable countFrequencies(const Bytes& data) {
    FreqTable f{};
    for (uint8_t b : data) f[b]++;
    return f;
}

inline Tree buildTree(const FreqTable& freq) {
    Tree t;
    MinHeap heap;
    for (int s = 0; s < 256; ++s)
        if (freq[s] > 0) heap.push(t.make(freq[s], s, s));
    if (heap.empty()) return t;
    while (heap.size() > 1) {
        Node* x = heap.pop();
        Node* y = heap.pop();
        heap.push(t.make(x->freq + y->freq, -1, std::min(x->minSym, y->minSym), x, y));
    }
    t.root = heap.pop();
    return t;
}

inline void collectCodes(const Node* n, std::string& cur, std::array<std::string, 256>& codes) {
    if (n->isLeaf()) {
        codes[n->symbol] = cur.empty() ? "0" : cur;
        return;
    }
    cur.push_back('0'); collectCodes(n->left, cur, codes); cur.pop_back();
    cur.push_back('1'); collectCodes(n->right, cur, codes); cur.pop_back();
}

inline std::array<std::string, 256> makeCodes(const Tree& t) {
    std::array<std::string, 256> codes;
    if (t.root) { std::string cur; collectCodes(t.root, cur, codes); }
    return codes;
}

inline uint64_t payloadBits(const FreqTable& f, const std::array<std::string, 256>& codes) {
    uint64_t bits = 0;
    for (int s = 0; s < 256; ++s) bits += f[s] * codes[s].size();
    return bits;
}

class BitWriter {
    Bytes& out;
    uint8_t cur = 0;
    int nbits = 0;
public:
    explicit BitWriter(Bytes& o) : out(o) {}
    void put(bool bit) {
        cur = (uint8_t)((cur << 1) | (bit ? 1 : 0));
        if (++nbits == 8) { out.push_back(cur); cur = 0; nbits = 0; }
    }
    void flush() {
        if (nbits > 0) { out.push_back((uint8_t)(cur << (8 - nbits))); cur = 0; nbits = 0; }
    }
};

class BitReader {
    const uint8_t* p;
    size_t len;
    uint64_t pos = 0;
public:
    BitReader(const uint8_t* data, size_t n) : p(data), len(n) {}
    int get() {
        if (pos >= (uint64_t)len * 8) throw std::runtime_error("unexpected end of bitstream");
        int bit = (p[pos >> 3] >> (7 - (pos & 7))) & 1;
        ++pos;
        return bit;
    }
    uint64_t bitsRead() const { return pos; }
};

constexpr size_t kFixedHeader = 12;

inline void put64(Bytes& o, uint64_t v) { for (int i = 0; i < 8; ++i) o.push_back((uint8_t)(v >> (8 * i))); }
inline void put16(Bytes& o, uint16_t v) { o.push_back((uint8_t)v); o.push_back((uint8_t)(v >> 8)); }
inline uint64_t get64(const Bytes& b, size_t at) { uint64_t v = 0; for (int i = 7; i >= 0; --i) v = (v << 8) | b[at + i]; return v; }

struct Stats {
    uint64_t originalSize = 0, compressedSize = 0;
    int mode = 0;
    int distinct = 0;
    uint64_t payloadBits = 0;
    size_t headerBytes = 0;
};

inline Bytes encodeStored(const Bytes& in) {
    Bytes out{'H', 'F', 'M', 0};
    put64(out, in.size());
    out.insert(out.end(), in.begin(), in.end());
    return out;
}

inline Bytes encodeHuffman(const Bytes& in, const FreqTable& f, const Tree& t, Stats* st) {
    auto codes = makeCodes(t);
    Bytes out{'H', 'F', 'M', 1};
    put64(out, in.size());
    int k = 0;
    for (int s = 0; s < 256; ++s) if (f[s] > 0) ++k;
    put16(out, (uint16_t)k);
    for (int s = 0; s < 256; ++s)
        if (f[s] > 0) { out.push_back((uint8_t)s); put64(out, f[s]); }
    size_t header = out.size();
    BitWriter bw(out);
    for (uint8_t b : in)
        for (char c : codes[b]) bw.put(c == '1');
    bw.flush();
    if (st) { st->distinct = k; st->headerBytes = header; st->payloadBits = huff::payloadBits(f, codes); }
    return out;
}

inline Bytes compressHuffman(const Bytes& in, Stats* st = nullptr) {
    if (in.empty()) throw std::invalid_argument("empty input has no Huffman tree");
    FreqTable f = countFrequencies(in);
    Tree t = buildTree(f);
    Stats local; Stats* s = st ? st : &local;
    *s = Stats{};
    Bytes out = encodeHuffman(in, f, t, s);
    s->mode = 1;
    s->originalSize = in.size();
    s->compressedSize = out.size();
    return out;
}

inline Bytes compress(const Bytes& in, Stats* st = nullptr) {
    Stats local; Stats* s = st ? st : &local;
    *s = Stats{};
    s->originalSize = in.size();
    Bytes best = encodeStored(in);
    s->mode = 0; s->headerBytes = kFixedHeader;
    if (!in.empty()) {
        Stats hs;
        Bytes huf = compressHuffman(in, &hs);
        if (huf.size() < best.size()) { best = std::move(huf); *s = hs; }
    }
    s->compressedSize = best.size();
    return best;
}

inline Bytes decompress(const Bytes& in) {
    if (in.size() < kFixedHeader || in[0] != 'H' || in[1] != 'F' || in[2] != 'M')
        throw std::runtime_error("not a HFM file (bad magic or too short)");
    const uint8_t mode = in[3];
    const uint64_t n = get64(in, 4);

    if (mode == 0) {
        if (in.size() - kFixedHeader != n) throw std::runtime_error("stored size mismatch");
        return Bytes(in.begin() + kFixedHeader, in.end());
    }
    if (mode != 1) throw std::runtime_error("unknown mode");

    size_t pos = kFixedHeader;
    if (in.size() < pos + 2) throw std::runtime_error("truncated header");
    const unsigned k = in[pos] | (in[pos + 1] << 8);
    pos += 2;
    if (k < 1 || k > 256) throw std::runtime_error("invalid symbol count");
    if (in.size() < pos + 9ull * k) throw std::runtime_error("truncated frequency table");

    FreqTable f{};
    uint64_t sum = 0;
    int prev = -1;
    for (unsigned i = 0; i < k; ++i, pos += 9) {
        int s = in[pos];
        if (s <= prev) throw std::runtime_error("symbols not strictly ascending");
        prev = s;
        f[s] = get64(in, pos + 1);
        if (f[s] == 0) throw std::runtime_error("zero frequency");
        if (sum + f[s] < sum) throw std::runtime_error("frequency overflow");
        sum += f[s];
    }
    if (sum != n) throw std::runtime_error("frequency sum does not match original size");

    Tree t = buildTree(f);
    BitReader br(in.data() + pos, in.size() - pos);
    Bytes out;
    out.reserve((size_t)n);
    for (uint64_t i = 0; i < n; ++i) {
        const Node* node = t.root;
        if (node->isLeaf()) {
            if (br.get() != 0) throw std::runtime_error("corrupt bitstream");
        } else {
            while (!node->isLeaf()) node = br.get() ? node->right : node->left;
        }
        out.push_back((uint8_t)node->symbol);
    }
    const uint64_t bits = br.bitsRead();
    if ((bits + 7) / 8 != in.size() - pos) throw std::runtime_error("trailing data after payload");
    if (bits % 8 != 0) {
        uint8_t lastByte = in.back();
        if (lastByte & (uint8_t)((1u << (8 - bits % 8)) - 1)) throw std::runtime_error("non-zero padding bits");
    }
    return out;
}

inline double entropy(const FreqTable& f, uint64_t n) {
    if (n == 0) return 0.0;
    double h = 0.0;
    for (int s = 0; s < 256; ++s)
        if (f[s]) { double p = (double)f[s] / (double)n; h -= p * std::log2(p); }
    return h;
}

}
