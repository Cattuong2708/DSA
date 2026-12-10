#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

struct Node {
    uint64_t freq;
    int symbol;
    int minSym;
    Node* left;
    Node* right;

    Node(uint64_t f, int s, int m, Node* l = nullptr, Node* r = nullptr)
        : freq(f), symbol(s), minSym(m), left(l), right(r) {}
};

static bool nodeLess(const Node* a, const Node* b) {
    if (a->freq != b->freq) return a->freq < b->freq;
    return a->minSym < b->minSym;
}

class MinHeap {
private:
    std::vector<Node*> data;

    void siftUp(size_t index) {
        while (index > 0) {
            size_t parent = (index - 1) / 2;
            if (!nodeLess(data[index], data[parent])) break;
            std::swap(data[index], data[parent]);
            index = parent;
        }
    }

    void siftDown(size_t index) {
        size_t n = data.size();
        while (true) {
            size_t leftChild = 2 * index + 1;
            size_t rightChild = leftChild + 1;
            size_t smallest = index;

            if (leftChild < n && nodeLess(data[leftChild], data[smallest]))
                smallest = leftChild;
            if (rightChild < n && nodeLess(data[rightChild], data[smallest]))
                smallest = rightChild;
            if (smallest == index) break;

            std::swap(data[index], data[smallest]);
            index = smallest;
        }
    }

public:
    bool empty() const { return data.empty(); }
    size_t size() const { return data.size(); }

    void push(Node* node) {
        if (node == nullptr)
            throw std::invalid_argument("Cannot insert a null node into MinHeap.");
        data.push_back(node);
        siftUp(data.size() - 1);
    }

    Node* pop() {
        if (data.empty())
            throw std::out_of_range("Cannot pop from an empty MinHeap.");

        Node* minimum = data.front();
        if (data.size() == 1) {
            data.pop_back();
            return minimum;
        }

        data.front() = data.back();
        data.pop_back();
        siftDown(0);
        return minimum;
    }
};

using FreqTable = std::array<uint64_t, 256>;

FreqTable countFrequencies(const std::string& path) {
    FreqTable frequencies{};
    std::ifstream input(path, std::ios::binary);

    if (!input)
        throw std::runtime_error("Cannot open input file: " + path);

    char buffer[1 << 16];
    while (input.read(buffer, sizeof(buffer)) || input.gcount() > 0) {
        std::streamsize bytesRead = input.gcount();
        for (std::streamsize i = 0; i < bytesRead; ++i) {
            unsigned char byte = static_cast<unsigned char>(buffer[i]);
            ++frequencies[byte];
        }
    }

    if (input.bad())
        throw std::runtime_error("An I/O error occurred while reading: " + path);

    return frequencies;
}

Node* buildTree(const FreqTable& frequencies) {
    MinHeap heap;

    for (int symbol = 0; symbol < 256; ++symbol) {
        if (frequencies[symbol] > 0)
            heap.push(new Node(frequencies[symbol], symbol, symbol));
    }

    if (heap.empty()) return nullptr;

    while (heap.size() > 1) {
        Node* first = heap.pop();
        Node* second = heap.pop();
        uint64_t combinedFrequency = first->freq + second->freq;
        int smallestSymbol = std::min(first->minSym, second->minSym);
        heap.push(new Node(combinedFrequency, -1, smallestSymbol, first, second));
    }

    return heap.pop();
}

void collectCodes(const Node* node,
                  std::string& currentCode,
                  std::vector<std::string>& codes) {
    if (node == nullptr) return;

    if (node->symbol >= 0) {
        codes[node->symbol] = currentCode.empty() ? "0" : currentCode;
        return;
    }

    currentCode.push_back('0');
    collectCodes(node->left, currentCode, codes);
    currentCode.pop_back();

    currentCode.push_back('1');
    collectCodes(node->right, currentCode, codes);
    currentCode.pop_back();
}

void freeTree(Node* node) {
    if (node == nullptr) return;
    freeTree(node->left);
    freeTree(node->right);
    delete node;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <file>\n";
        return 1;
    }

    Node* root = nullptr;

    try {
        FreqTable frequencies = countFrequencies(argv[1]);
        root = buildTree(frequencies);

        if (root == nullptr) {
            std::cout << "Empty input: no Huffman tree is required.\n";
            return 0;
        }

        std::vector<std::string> codes(256);
        std::string currentCode;
        collectCodes(root, currentCode, codes);

        uint64_t totalBits = 0;
        uint64_t totalBytes = 0;

        std::cout << "Byte\tChar\tFrequency\tHuffman Code\n";

        for (int symbol = 0; symbol < 256; ++symbol) {
            if (frequencies[symbol] == 0) continue;

            std::string character =
                (symbol >= 32 && symbol <= 126)
                    ? std::string(1, static_cast<char>(symbol))
                    : "-";

            std::cout << symbol << '\t'
                      << character << '\t'
                      << frequencies[symbol] << '\t'
                      << codes[symbol] << '\n';

            totalBits += frequencies[symbol] * codes[symbol].size();
            totalBytes += frequencies[symbol];
        }

        std::cout << "\nOriginal data: " << totalBytes * 8 << " bits\n";
        std::cout << "Encoded payload: " << totalBits << " bits\n";

        freeTree(root);
        root = nullptr;
    } catch (const std::exception& error) {
        freeTree(root);
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
