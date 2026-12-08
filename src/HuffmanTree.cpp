#include "HuffmanTree.hpp"

#include <limits>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace huffman {

void HuffmanTree::build(const FrequencyTable& frequencies) {
    clear();

    std::priority_queue<HuffmanNode*, std::vector<HuffmanNode*>, NodePointerComparator> minHeap;
    std::vector<std::unique_ptr<HuffmanNode>> ownershipPool;
    ownershipPool.reserve(511);

    std::uint64_t nextOrder = 0;

    for (std::size_t i = 0; i < frequencies.size(); ++i) {
        if (frequencies[i] == 0) {
            continue;
        }

        if (totalFrequency_ > std::numeric_limits<std::uint64_t>::max() - frequencies[i]) {
            throw std::overflow_error("Error: Total input frequency exceeds 64-bit integer limit.");
        }

        totalFrequency_ += frequencies[i];
        ++uniqueSymbols_;

        std::unique_ptr<HuffmanNode> leaf(
            new HuffmanNode(static_cast<std::uint8_t>(i), frequencies[i], nextOrder));
        minHeap.push(leaf.get());
        ownershipPool.push_back(std::move(leaf));
        ++nextOrder;
    }

    if (minHeap.empty()) {
        return;
    }

    while (minHeap.size() > 1) {
        HuffmanNode* leftRaw = minHeap.top();
        minHeap.pop();
        HuffmanNode* rightRaw = minHeap.top();
        minHeap.pop();

        if (leftRaw->frequency > std::numeric_limits<std::uint64_t>::max() - rightRaw->frequency) {
            throw std::overflow_error("Error: Combined node frequency exceeds 64-bit integer limit.");
        }

        const std::uint64_t combinedFreq = leftRaw->frequency + rightRaw->frequency;
        std::unique_ptr<HuffmanNode> leftChild = std::move(ownershipPool[leftRaw->order]);
        std::unique_ptr<HuffmanNode> rightChild = std::move(ownershipPool[rightRaw->order]);

        std::unique_ptr<HuffmanNode> internalNode(
            new HuffmanNode(std::move(leftChild), std::move(rightChild), combinedFreq, nextOrder));
        minHeap.push(internalNode.get());
        ownershipPool.push_back(std::move(internalNode));
        ++nextOrder;
    }

    HuffmanNode* rootRaw = minHeap.top();
    minHeap.pop();
    root_ = std::move(ownershipPool[rootRaw->order]);

    if (root_->isLeaf()) {
        // Assign a deterministic 1-bit code when only one unique symbol exists.
        codeTable_[root_->byte] = "0";
    } else {
        generateCodesRecursive(root_.get(), "");
    }
}

void HuffmanTree::clear() noexcept {
    root_.reset();
    codeTable_.fill(std::string());
    uniqueSymbols_ = 0;
    totalFrequency_ = 0;
}

bool HuffmanTree::isEmpty() const noexcept {
    return root_ == nullptr;
}

std::size_t HuffmanTree::getUniqueSymbolCount() const noexcept {
    return uniqueSymbols_;
}

std::uint64_t HuffmanTree::getTotalFrequency() const noexcept {
    return totalFrequency_;
}

const HuffmanNode* HuffmanTree::getRoot() const noexcept {
    return root_.get();
}

const HuffmanTree::CodeTable& HuffmanTree::getCodeTable() const noexcept {
    return codeTable_;
}

const std::string& HuffmanTree::getCode(std::uint8_t byte) const noexcept {
    return codeTable_[byte];
}

void HuffmanTree::generateCodesRecursive(const HuffmanNode* node, const std::string& prefix) {
    if (node == nullptr) {
        return;
    }

    if (node->isLeaf()) {
        codeTable_[node->byte] = prefix;
        return;
    }

    generateCodesRecursive(node->left.get(), prefix + "0");
    generateCodesRecursive(node->right.get(), prefix + "1");
}

}  // namespace huffman
