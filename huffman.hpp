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
#include <unordered_map>
#include <vector>

using Byte = unsigned char;
using Bytes = std::vector<Byte>;
using FreqTable = std::array<std::uint64_t, 256>;

inline FreqTable countFrequencies(const Bytes& data) {
    FreqTable freq{};
    for (Byte b : data) ++freq[b];
    return freq;
}

struct Node {
    std::uint64_t freq;
    int symbol;
    int order;
    Node* left = nullptr;
    Node* right = nullptr;
    bool isLeaf() const { return left == nullptr && right == nullptr; }
};

struct NodeGreater {
    bool operator()(const Node* a, const Node* b) const {
        if (a->freq != b->freq) return a->freq > b->freq;
        return a->order > b->order;
    }
};

class HuffmanTree {
public:
    explicit HuffmanTree(const FreqTable& freq) { build(freq); }
    HuffmanTree(const HuffmanTree&) = delete;
    HuffmanTree& operator=(const HuffmanTree&) = delete;

    const Node* root() const { return root_; }
    const std::array<std::string, 256>& codes() const { return codes_; }

private:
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

        if (pq.empty()) return;

        if (pq.size() == 1) {
            Node* only = pq.top();
            root_ = makeNode(only->freq, -1, order++, only, nullptr);
        } else {
            while (pq.size() > 1) {
                Node* a = pq.top(); pq.pop();
                Node* b = pq.top(); pq.pop();
                pq.push(makeNode(a->freq + b->freq, -1, order++, a, b));
            }
            root_ = pq.top();
        }
        std::string path;
        assignCodes(root_, path);
    }

    void assignCodes(const Node* n, std::string& path) {
        if (n->isLeaf()) { codes_[n->symbol] = path; return; }
        if (n->left)  { path.push_back('0'); assignCodes(n->left, path);  path.pop_back(); }
        if (n->right) { path.push_back('1'); assignCodes(n->right, path); path.pop_back(); }
    }
};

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

    Byte cur = 0;
    int nbits = 0;
    for (Byte b : data) {
        for (char c : tree.codes()[b]) {
            cur = static_cast<Byte>((cur << 1) | (c == '1'));
            if (++nbits == 8) { out.push_back(cur); cur = 0; nbits = 0; }
        }
    }
    if (nbits) out.push_back(static_cast<Byte>(cur << (8 - nbits)));
    return out;
}

inline Bytes decompress(const Bytes& in) {
    std::size_t pos = 0;
    HeaderInfo info = parseHeader(in, pos);

    Bytes out;
    if (info.originalSize == 0) return out;

    std::uint64_t minPayloadBytes = (info.originalSize / 8) + (info.originalSize % 8 != 0 ? 1 : 0);
    if (static_cast<std::uint64_t>(in.size() - pos) < minPayloadBytes)
        throw std::runtime_error("corrupt data (too short)");
    if (info.originalSize > out.max_size())
        throw std::runtime_error("output size exceeds memory limit");

    HuffmanTree tree(info.freq);
    const Node* node = tree.root();
    if (!node) throw std::runtime_error("corrupt header (empty tree)");

    out.reserve(static_cast<std::size_t>(info.originalSize));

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

namespace part5 {

inline void generateCodes(
    const Node* root,
    const std::string& code,
    std::unordered_map<char, std::string>& codes
) {
    if (root == nullptr)
        return;

    if (root->isLeaf()) {
        codes[static_cast<char>(root->symbol)] = code.empty() ? "0" : code;
        return;
    }

    generateCodes(root->left, code + "0", codes);
    generateCodes(root->right, code + "1", codes);
}

inline std::string encodeText(
    const std::string& text,
    const std::unordered_map<char, std::string>& codes
) {
    std::string encoded = "";

    for (char ch : text) {
        auto it = codes.find(ch);
        if (it != codes.end()) {
            encoded += it->second;
        }
    }

    return encoded;
}

inline std::string decodeText(const Node* root, const std::string& encoded) {
    if (root == nullptr || encoded.empty())
        return "";

    std::string decoded = "";
    const Node* current = root;

    for (char bit : encoded) {
        if (bit == '0')
            current = current->left;
        else if (bit == '1')
            current = current->right;
        else
            continue;

        if (current == nullptr)
            return "";

        if (current->isLeaf()) {
            decoded += static_cast<char>(current->symbol);
            current = root;
        }
    }

    return decoded;
}

}  // namespace part5

#endif  // HUFFMAN_HPP