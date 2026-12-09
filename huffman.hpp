#ifndef HUFFMAN_HPP
#define HUFFMAN_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <limits>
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
inline FreqTable countFrequencies(const Bytes& data) {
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
// STEP 4: File format (`HUF1`).
//   [4 bytes "HUF1"] [8 bytes original size] [2 bytes #symbols]
//   [#symbols x (1 byte symbol + 4 bytes frequency)]
//   [packed bits, MSB first, last byte zero-padded]
// We store the frequency table (not the tree); the decoder rebuilds the
// identical tree from it thanks to the deterministic tie-breaking above.
// ---------------------------------------------------------------------------
inline void putU(Bytes& out, std::uint64_t v, int nbytes) {
    for (int i = 0; i < nbytes; ++i) out.push_back(static_cast<Byte>(v >> (8 * i)));
}

inline std::uint64_t getU(const Bytes& in, std::size_t& pos, int nbytes) {
    if (pos > in.size() || static_cast<std::size_t>(nbytes) > in.size() - pos)
        throw std::runtime_error("truncated file");
    std::uint64_t v = 0;
    for (int i = 0; i < nbytes; ++i) v |= static_cast<std::uint64_t>(in[pos++]) << (8 * i);
    return v;
}

struct HeaderInfo {
    std::uint64_t originalSize = 0;
    std::uint16_t distinct = 0;
    std::size_t headerBytes = 0;
    FreqTable freq{};
};

inline HeaderInfo parseHeader(const Bytes& in, std::size_t& payloadPos) {
    if (in.size() < 14 || in[0] != 'H' || in[1] != 'U' || in[2] != 'F' || in[3] != '1')
        throw std::runtime_error("not a HUF1 file");
    std::size_t pos = 4;
    HeaderInfo info;
    info.originalSize = getU(in, pos, 8);
    std::uint64_t distinct = getU(in, pos, 2);
    if (distinct > 256)
        throw std::runtime_error("corrupt header (invalid symbol count)");
    info.distinct = static_cast<std::uint16_t>(distinct);

    std::array<bool, 256> seen{};
    std::uint64_t totalFreq = 0;
    for (std::uint64_t i = 0; i < distinct; ++i) {
        Byte s = static_cast<Byte>(getU(in, pos, 1));
        if (seen[s]) throw std::runtime_error("corrupt header (duplicate symbol)");
        seen[s] = true;
        std::uint64_t f = getU(in, pos, 4);
        if (f == 0) throw std::runtime_error("corrupt header (zero frequency)");
        info.freq[s] = f;
        totalFreq += f;
    }
    if (totalFreq != info.originalSize)
        throw std::runtime_error("corrupt header (size mismatch)");

    info.headerBytes = pos;
    payloadPos = pos;
    return info;
}

inline Bytes compress(const Bytes& data) {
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

inline Bytes decompress(const Bytes& in) {
    std::size_t pos = 0;
    HeaderInfo info = parseHeader(in, pos);

    Bytes out;
    if (info.originalSize == 0) return out;

    // Every encoded symbol needs at least 1 bit, so payload needs >= ceil(originalSize / 8) bytes.
    std::uint64_t minPayloadBytes = (info.originalSize / 8) + (info.originalSize % 8 != 0 ? 1 : 0);
    if (static_cast<std::uint64_t>(in.size() - pos) < minPayloadBytes)
        throw std::runtime_error("corrupt data (too short)");
    if (info.originalSize > out.max_size())
        throw std::runtime_error("output size exceeds memory limit");

    HuffmanTree tree(info.freq);
    const Node* node = tree.root();
    if (!node) throw std::runtime_error("corrupt header (empty tree)");

    out.reserve(static_cast<std::size_t>(info.originalSize));

    // Decoding: follow bits down the tree; at a leaf emit the symbol and restart.
    for (; pos < in.size() && out.size() < info.originalSize; ++pos) {
        for (int bit = 7; bit >= 0 && out.size() < info.originalSize; --bit) {
            node = ((in[pos] >> bit) & 1) ? node->right : node->left;
            if (!node) throw std::runtime_error("corrupt data");
            if (node->isLeaf()) {
                out.push_back(static_cast<Byte>(node->symbol));
                node = tree.root();
            }
        }
    }
    if (out.size() != info.originalSize) throw std::runtime_error("corrupt data (too short)");
    return out;
}

inline std::string printable(int s) {
    if (s == ' ') return "' '";
    if (s == '\n') return "\\n";
    if (s == '\r') return "\\r";
    if (s == '\t') return "\\t";
    if (s < 32 || s > 126) {
        constexpr char hex[] = "0123456789abcdef";
        return std::string("0x") + hex[(s >> 4) & 0xF] + hex[s & 0xF];
    }
    return std::string("'") + static_cast<char>(s) + "'";
}

#endif  // HUFFMAN_HPP
