#ifndef HUFFMAN_NODE_HPP
#define HUFFMAN_NODE_HPP

#include <cstdint>
#include <memory>
#include <utility>

namespace huffman {

/**
 * @brief Represents a single node in a Huffman binary tree.
 *
 * Leaf nodes correspond to actual byte symbols observed in the input and have
 * no children. Internal nodes represent the merged subtrees of two child nodes;
 * their byte field is unused and their frequency equals the sum of their
 * left and right child frequencies.
 */
struct HuffmanNode {
    std::uint8_t byte;
    std::uint64_t frequency;
    std::uint64_t order;  ///< Deterministic creation sequence for tie-breaking.
    std::unique_ptr<HuffmanNode> left;
    std::unique_ptr<HuffmanNode> right;

    /**
     * @brief Constructs a leaf node representing a single byte symbol.
     */
    HuffmanNode(std::uint8_t value, std::uint64_t freq, std::uint64_t nodeOrder)
        : byte(value),
          frequency(freq),
          order(nodeOrder),
          left(nullptr),
          right(nullptr) {}

    /**
     * @brief Constructs an internal node by merging two child subtrees.
     */
    HuffmanNode(std::unique_ptr<HuffmanNode> leftChild,
                std::unique_ptr<HuffmanNode> rightChild,
                std::uint64_t combinedFreq,
                std::uint64_t nodeOrder)
        : byte(0),
          frequency(combinedFreq),
          order(nodeOrder),
          left(std::move(leftChild)),
          right(std::move(rightChild)) {}

    /**
     * @brief Returns true if this node is a leaf (represents a symbol).
     */
    bool isLeaf() const noexcept {
        return left == nullptr && right == nullptr;
    }

    /**
     * @brief Returns true if this node is an internal merge node.
     */
    bool isInternal() const noexcept {
        return !isLeaf();
    }

    std::uint8_t getByte() const noexcept {
        return byte;
    }

    std::uint64_t getFrequency() const noexcept {
        return frequency;
    }

    std::uint64_t getOrder() const noexcept {
        return order;
    }

    const HuffmanNode* getLeft() const noexcept {
        return left.get();
    }

    const HuffmanNode* getRight() const noexcept {
        return right.get();
    }
};

}  // namespace huffman

#endif  // HUFFMAN_NODE_HPP
