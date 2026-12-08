// huffman.cpp  --  Huffman coding from scratch (C++17)
//
// Build:  g++ -std=c++17 -O2 -Wall -Wextra -o huffman huffman.cpp
// Use:    ./huffman                       -> demo on a built-in sentence
//         ./huffman demo "any text"       -> demo on your own text
//         ./huffman compress   in.txt out.huf
//         ./huffman decompress out.huf back.txt

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>

using Byte = unsigned char;
using Bytes = std::vector<Byte>;
using FreqTable = std::array<std::uint64_t, 256>;

// ---------------------------------------------------------------------------
// STEP 1: Count how often each byte value occurs.
// A plain array of 256 counters is O(n) and faster than a hash map,
// because the "alphabet" (all byte values) is tiny and fixed.
// ---------------------------------------------------------------------------
FreqTable countFrequencies(const Bytes& data) {
    FreqTable freq{};  // zero-initialised
    for (Byte b : data) ++freq[b];
    return freq;
}

// ---------------------------------------------------------------------------
// STEP 2: The tree node.
// Leaves hold a symbol; internal nodes only hold the combined frequency.
// `order` is a tie-breaker so that the compressor and the decompressor
// always build the *exact same* tree from the same frequencies.
// ---------------------------------------------------------------------------
struct Node {
    std::uint64_t freq;
    int symbol;  // 0..255 for leaves, -1 for internal nodes
    int order;   // creation order, used only to break ties
    Node* left = nullptr;
    Node* right = nullptr;
    bool isLeaf() const { return left == nullptr && right == nullptr; }
};

// std::priority_queue is a MAX-heap by default. We want the SMALLEST
// frequency on top, so our comparator says "a is lower priority than b
// when a has the larger frequency".
struct NodeGreater {
    bool operator()(const Node* a, const Node* b) const {
        if (a->freq != b->freq) return a->freq > b->freq;
        return a->order > b->order;
    }
};

// ---------------------------------------------------------------------------
// STEP 3: Build the tree with a min-heap, then read the codes off it.
// ---------------------------------------------------------------------------
class HuffmanTree {
public:
    explicit HuffmanTree(const FreqTable& freq) { build(freq); }
    HuffmanTree(const HuffmanTree&) = delete;  // nodes point into arena_
    HuffmanTree& operator=(const HuffmanTree&) = delete;

    const Node* root() const { return root_; }
    const std::array<std::string, 256>& codes() const { return codes_; }

private:
    // std::deque never moves existing elements when we push_back, so the
    // raw Node* pointers stay valid, and the arena frees everything for us
    // (no manual new/delete, no leaks).
    std::deque<Node> arena_;
    Node* root_ = nullptr;
    std::array<std::string, 256> codes_;

    Node* makeNode(std::uint64_t f, int sym, int order, Node* l, Node* r) {
        arena_.push_back(Node{f, sym, order, l, r});
        return &arena_.back();
    }

    void build(const FreqTable& freq) {
        std::priority_queue<Node*, std::vector<Node*>, NodeGreater> pq;
        int order = 0;

        for (int s = 0; s < 256; ++s)
            if (freq[s] > 0) pq.push(makeNode(freq[s], s, order++, nullptr, nullptr));

        if (pq.empty()) return;  // empty input -> empty tree

        if (pq.size() == 1) {
            // Only one distinct symbol: a lone leaf would get an EMPTY code
            // (0 bits). Give it a parent so its code is "0" (1 bit).
            Node* only = pq.top();
            root_ = makeNode(only->freq, -1, order++, only, nullptr);
        } else {
            while (pq.size() > 1) {  // the greedy step
                Node* a = pq.top(); pq.pop();  // least frequent
                Node* b = pq.top(); pq.pop();  // second least frequent
                pq.push(makeNode(a->freq + b->freq, -1, order++, a, b));
            }
            root_ = pq.top();
        }
        std::string path;
        assignCodes(root_, path);
    }

    // Depth-first walk: left edge = '0', right edge = '1'.
    void assignCodes(const Node* n, std::string& path) {
        if (n->isLeaf()) { codes_[n->symbol] = path; return; }
        if (n->left)  { path.push_back('0'); assignCodes(n->left, path);  path.pop_back(); }
        if (n->right) { path.push_back('1'); assignCodes(n->right, path); path.pop_back(); }
    }
};

// ---------------------------------------------------------------------------
// STEP 4: File format.
//   [4 bytes "HUF1"] [8 bytes original size] [2 bytes #symbols]
//   [#symbols x (1 byte symbol + 4 bytes frequency)]
//   [packed bits, MSB first, last byte zero-padded]
// We store the frequency table (not the tree); the decoder rebuilds the
// identical tree from it thanks to the deterministic tie-breaking above.
// ---------------------------------------------------------------------------
void putU(Bytes& out, std::uint64_t v, int nbytes) {
    for (int i = 0; i < nbytes; ++i) out.push_back(static_cast<Byte>(v >> (8 * i)));
}
std::uint64_t getU(const Bytes& in, std::size_t& pos, int nbytes) {
    if (pos + nbytes > in.size()) throw std::runtime_error("truncated file");
    std::uint64_t v = 0;
    for (int i = 0; i < nbytes; ++i) v |= static_cast<std::uint64_t>(in[pos++]) << (8 * i);
    return v;
}

Bytes compress(const Bytes& data) {
    FreqTable freq = countFrequencies(data);
    HuffmanTree tree(freq);

    Bytes out = {'H', 'U', 'F', '1'};
    putU(out, data.size(), 8);

    std::uint16_t distinct = 0;
    for (auto f : freq) if (f) ++distinct;
    putU(out, distinct, 2);
    for (int s = 0; s < 256; ++s) {
        if (!freq[s]) continue;
        if (freq[s] > 0xFFFFFFFFull) throw std::runtime_error("input too large for 32-bit counts");
        out.push_back(static_cast<Byte>(s));
        putU(out, freq[s], 4);
    }

    // Bit packing: collect bits in `cur`, flush every 8.
    Byte cur = 0;
    int nbits = 0;
    for (Byte b : data) {
        for (char c : tree.codes()[b]) {
            cur = static_cast<Byte>((cur << 1) | (c == '1'));
            if (++nbits == 8) { out.push_back(cur); cur = 0; nbits = 0; }
        }
    }
    if (nbits) out.push_back(static_cast<Byte>(cur << (8 - nbits)));  // pad with zeros
    return out;
}

Bytes decompress(const Bytes& in) {
    std::size_t pos = 0;
    if (in.size() < 14 || in[0] != 'H' || in[1] != 'U' || in[2] != 'F' || in[3] != '1')
        throw std::runtime_error("not a HUF1 file");
    pos = 4;
    std::uint64_t originalSize = getU(in, pos, 8);
    std::uint64_t distinct = getU(in, pos, 2);

    FreqTable freq{};
    for (std::uint64_t i = 0; i < distinct; ++i) {
        Byte s = static_cast<Byte>(getU(in, pos, 1));
        freq[s] = getU(in, pos, 4);
    }

    Bytes out;
    if (originalSize == 0) return out;
    HuffmanTree tree(freq);
    out.reserve(originalSize);

    // Decoding: follow bits down the tree; at a leaf emit the symbol and restart.
    const Node* node = tree.root();
    for (; pos < in.size() && out.size() < originalSize; ++pos) {
        for (int bit = 7; bit >= 0 && out.size() < originalSize; --bit) {
            node = ((in[pos] >> bit) & 1) ? node->right : node->left;
            if (!node) throw std::runtime_error("corrupt data");
            if (node->isLeaf()) {
                out.push_back(static_cast<Byte>(node->symbol));
                node = tree.root();
            }
        }
    }
    if (out.size() != originalSize) throw std::runtime_error("corrupt data (too short)");
    return out;
}

// ---------------------------------------------------------------------------
// STEP 5: Measure efficiency.
// Shannon entropy H = -sum p*log2(p) is the theoretical minimum average
// bits/symbol for coding each byte independently. Huffman guarantees
//        H  <=  average code length  <  H + 1.
// ---------------------------------------------------------------------------
std::string printable(int s) {
    if (s == ' ') return "' '";
    if (s == '\n') return "\\n";
    if (s == '\t') return "\\t";
    if (s < 32 || s > 126) return "0x" + std::to_string(s);
    return std::string("'") + static_cast<char>(s) + "'";
}

void report(const Bytes& data) {
    FreqTable freq = countFrequencies(data);
    HuffmanTree tree(freq);
    const double n = static_cast<double>(data.size());

    std::vector<int> syms;
    for (int s = 0; s < 256; ++s) if (freq[s]) syms.push_back(s);
    std::stable_sort(syms.begin(), syms.end(), [&](int a, int b) { return freq[a] > freq[b]; });

    std::cout << "\nSymbol   Freq   Code\n---------------------\n";
    double entropy = 0, totalBits = 0;
    for (int s : syms) {
        std::cout << std::left << std::setw(8) << printable(s) << std::setw(7) << freq[s]
                  << tree.codes()[s] << '\n';
        double p = freq[s] / n;
        entropy -= p * std::log2(p);
        totalBits += static_cast<double>(freq[s]) * tree.codes()[s].size();
    }
    // A single-symbol input still costs 1 bit per symbol (see build()).
    double avg = n ? totalBits / n : 0;
    Bytes packed = compress(data);

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "\nOriginal size        : " << data.size() << " bytes (" << data.size() * 8 << " bits)\n"
              << "Payload (bits only)  : " << totalBits << " bits = " << std::ceil(totalBits / 8) << " bytes\n"
              << "Header               : " << 14 + 5 * syms.size() << " bytes\n"
              << "Total compressed     : " << packed.size() << " bytes\n"
              << "Entropy H            : " << entropy << " bits/symbol\n"
              << "Avg Huffman length   : " << avg << " bits/symbol\n"
              << "Payload ratio        : " << (n ? totalBits / (n * 8) * 100 : 0) << " % of original\n"
              << "Total ratio          : " << (n ? packed.size() / n * 100 : 0) << " % of original\n";

    std::cout << "Round-trip check     : " << (decompress(packed) == data ? "OK" : "FAILED") << '\n';
}

// ---------------------------------------------------------------------------
Bytes readFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot open " + path);
    return Bytes(std::istreambuf_iterator<char>(f), {});
}
void writeFile(const std::string& path, const Bytes& d) {
    std::ofstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot write " + path);
    f.write(reinterpret_cast<const char*>(d.data()), static_cast<std::streamsize>(d.size()));
}

int main(int argc, char** argv) {
    try {
        std::string mode = argc > 1 ? argv[1] : "demo";
        if (mode == "demo") {
            std::string text = argc > 2 ? argv[2] : "this is an example of a huffman tree";
            report(Bytes(text.begin(), text.end()));
        } else if (mode == "compress" && argc == 4) {
            Bytes in = readFile(argv[2]), out = compress(in);
            writeFile(argv[3], out);
            std::cout << in.size() << " -> " << out.size() << " bytes\n";
        } else if (mode == "decompress" && argc == 4) {
            writeFile(argv[3], decompress(readFile(argv[2])));
            std::cout << "done\n";
        } else {
            std::cerr << "usage: huffman [demo [text] | compress in out | decompress in out]\n";
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
}