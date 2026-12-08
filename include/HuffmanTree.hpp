#ifndef HUFFMAN_TREE_HPP
#define HUFFMAN_TREE_HPP

#include "HuffmanNode.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace huffman {

/**
 * @brief Comparator ordering HuffmanNode pointers for a min-priority queue.
 *
 * Nodes with smaller frequencies have higher priority (popped first).
 * Equal frequencies are broken deterministically using the node's creation
 * sequence ID so tree construction is reproducible across platforms.
 */
struct NodePointerComparator {
    bool operator()(const HuffmanNode* lhs, const HuffmanNode* rhs) const noexcept {
        if (lhs->frequency != rhs->frequency) {
            return lhs->frequency > rhs->frequency;
        }
        return lhs->order > rhs->order;
    }
};

/**
 * @brief Builds and owns a Huffman binary tree and its 256-entry prefix code table.
 */
class HuffmanTree {
public:
    using FrequencyTable = std::array<std::uint64_t, 256>;
    using CodeTable = std::array<std::string, 256>;

    HuffmanTree() = default;

    /**
     * @brief Constructs the Huffman tree from a 256-entry byte frequency table.
     *
     * Handles empty inputs (all frequencies zero) and single-symbol inputs
     * (assigns the one-bit code "0") cleanly without throwing.
     * Throws std::overflow_error if frequency addition exceeds uint64_t limits.
     */
    void build(const FrequencyTable& frequencies);

    /**
     * @brief Resets the tree and clears all generated codes.
     */
    void clear() noexcept;

    /**
     * @brief Returns true if no symbols had non-zero frequency.
     */
    bool isEmpty() const noexcept;

    /**
     * @brief Returns the number of unique symbols with frequency > 0.
     */
    std::size_t getUniqueSymbolCount() const noexcept;

    /**
     * @brief Returns the sum of all symbol frequencies.
     */
    std::uint64_t getTotalFrequency() const noexcept;

    /**
     * @brief Returns a non-owning pointer to the root node (nullptr if empty).
     */
    const HuffmanNode* getRoot() const noexcept;

    /**
     * @brief Returns the 256-entry prefix code table indexed by byte value.
     */
    const CodeTable& getCodeTable() const noexcept;

    /**
     * @brief Returns the Huffman code string for a specific byte value.
     */
    const std::string& getCode(std::uint8_t byte) const noexcept;

private:
    void generateCodesRecursive(const HuffmanNode* node, const std::string& prefix);

    std::unique_ptr<HuffmanNode> root_;
    CodeTable codeTable_;
    std::size_t uniqueSymbols_ = 0;
    std::uint64_t totalFrequency_ = 0;
};

}  // namespace huffman

#endif  // HUFFMAN_TREE_HPP
