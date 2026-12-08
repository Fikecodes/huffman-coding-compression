#include "HuffmanCodec.hpp"
#include "HuffmanTree.hpp"

#include <array>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace {

bool check(bool condition, const std::string& testName, int& failures) {
    if (!condition) {
        std::cerr << "  [FAIL] " << testName << "\n";
        ++failures;
        return false;
    }
    std::cout << "  [PASS] " << testName << "\n";
    return true;
}

bool isPrefixFree(const huffman::HuffmanTree::FrequencyTable& freq,
                  const huffman::HuffmanTree::CodeTable& codes) {
    std::vector<std::string> activeCodes;
    for (std::size_t i = 0; i < freq.size(); ++i) {
        if (freq[i] > 0) {
            if (codes[i].empty()) {
                return false;
            }
            activeCodes.push_back(codes[i]);
        }
    }

    for (std::size_t i = 0; i < activeCodes.size(); ++i) {
        for (std::size_t j = 0; j < activeCodes.size(); ++j) {
            if (i == j) {
                continue;
            }
            const std::string& a = activeCodes[i];
            const std::string& b = activeCodes[j];
            if (b.size() >= a.size() && b.compare(0, a.size(), a) == 0) {
                return false;
            }
        }
    }
    return true;
}

}  // namespace

int runHuffmanTreeTests() {
    std::cout << "[Suite] HuffmanTree Tests\n";
    int failures = 0;

    // Test: Empty frequency table
    {
        huffman::HuffmanTree tree;
        huffman::HuffmanTree::FrequencyTable emptyFreq;
        emptyFreq.fill(0);
        tree.build(emptyFreq);
        check(tree.isEmpty(), "Empty frequency table builds empty tree", failures);
        check(tree.getUniqueSymbolCount() == 0, "Empty tree has 0 unique symbols", failures);
        check(tree.getRoot() == nullptr, "Empty tree root is nullptr", failures);
    }

    // Test: Single unique symbol gets 1-bit code "0"
    {
        huffman::HuffmanTree tree;
        huffman::HuffmanTree::FrequencyTable freq;
        freq.fill(0);
        freq['A'] = 12;
        tree.build(freq);
        check(!tree.isEmpty(), "Single-symbol tree is non-empty", failures);
        check(tree.getUniqueSymbolCount() == 1, "Single-symbol tree has 1 unique symbol", failures);
        check(tree.getRoot() != nullptr && tree.getRoot()->isLeaf(),
              "Single-symbol root is a leaf node", failures);
        check(tree.getCode('A') == "0", "Single-symbol gets 1-bit code '0'", failures);
    }

    // Test: Different character frequencies ("AAABBC")
    {
        const std::string text = "AAABBC";
        std::vector<std::uint8_t> data(text.begin(), text.end());
        const auto freq = huffman::HuffmanCodec::calculateFrequencies(data);

        huffman::HuffmanTree tree;
        tree.build(freq);

        const auto& codes = tree.getCodeTable();
        check(tree.getUniqueSymbolCount() == 3, "AAABBC has 3 unique symbols", failures);
        check(tree.getTotalFrequency() == 6, "AAABBC total frequency is 6", failures);
        check(codes['A'].size() <= codes['B'].size(),
              "Frequent symbol 'A' code length <= 'B' code length", failures);
        check(codes['A'].size() <= codes['C'].size(),
              "Frequent symbol 'A' code length <= 'C' code length", failures);
        check(isPrefixFree(freq, codes), "AAABBC generated codes are prefix-free", failures);
    }

    // Test: Repeated characters ("AAAAABBBBBCCCCCC")
    {
        const std::string text = "AAAAABBBBBCCCCCC";
        std::vector<std::uint8_t> data(text.begin(), text.end());
        const auto freq = huffman::HuffmanCodec::calculateFrequencies(data);

        huffman::HuffmanTree tree;
        tree.build(freq);
        check(freq['A'] == 5 && freq['B'] == 5 && freq['C'] == 6,
              "Repeated characters frequency counts accurate", failures);
        check(isPrefixFree(freq, tree.getCodeTable()),
              "Repeated characters generated codes are prefix-free", failures);
    }

    // Test: Equal frequencies ("ABCDEFGH") deterministic ordering
    {
        const std::string text = "ABCDEFGH";
        std::vector<std::uint8_t> data(text.begin(), text.end());
        const auto freq = huffman::HuffmanCodec::calculateFrequencies(data);

        huffman::HuffmanTree tree1;
        huffman::HuffmanTree tree2;
        tree1.build(freq);
        tree2.build(freq);

        bool allEqual = true;
        for (char c = 'A'; c <= 'H'; ++c) {
            const std::uint8_t byte = static_cast<std::uint8_t>(c);
            if (tree1.getCode(byte) != tree2.getCode(byte) || tree1.getCode(byte).size() != 3) {
                allEqual = false;
                break;
            }
        }
        check(allEqual, "Equal frequencies produce deterministic 3-bit codes", failures);
        check(isPrefixFree(freq, tree1.getCodeTable()),
              "Equal frequency codes are prefix-free", failures);
    }

    return failures;
}
