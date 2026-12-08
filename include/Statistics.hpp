#ifndef STATISTICS_HPP
#define STATISTICS_HPP

#include "HuffmanTree.hpp"

#include <cstddef>
#include <cstdint>
#include <ostream>
#include <string>

namespace huffman {

/**
 * @brief Holds all compression, archive overhead, and information-theoretic metrics.
 */
struct CompressionStats {
    std::uint64_t originalSize = 0;
    std::size_t uniqueSymbols = 0;
    std::uint64_t totalEncodedBits = 0;
    double theoreticalCompressedSize = 0.0;
    std::uint64_t encodedPayloadSize = 0;
    std::uint64_t headerOverhead = 0;
    std::uint64_t actualCompressedSize = 0;
    double compressionRatio = 0.0;
    double spaceSavingsPercent = 0.0;
    double averageCodeLength = 0.0;
    double shannonEntropy = 0.0;
};

/**
 * @brief Computes and formats Huffman compression statistics and Shannon entropy.
 */
class Statistics {
public:
    /**
     * @brief Calculates full compression metrics from frequencies, code table, and header size.
     */
    static CompressionStats compute(const HuffmanTree::FrequencyTable& frequencies,
                                    const HuffmanTree::CodeTable& codeTable,
                                    std::uint64_t headerSizeBytes);

    /**
     * @brief Prints a formatted statistics table to the supplied output stream.
     */
    static void printReport(std::ostream& os, const CompressionStats& stats);

    /**
     * @brief Formats a CompressionStats object into a multi-line table string.
     */
    static std::string formatReport(const CompressionStats& stats);
};

}  // namespace huffman

#endif  // STATISTICS_HPP
