#ifndef HUFFMAN_CODEC_HPP
#define HUFFMAN_CODEC_HPP

#include "HuffmanTree.hpp"
#include "Statistics.hpp"

#include <array>
#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

namespace huffman {

/**
 * @brief Result returned by frequency/code/statistics analysis of an input source.
 */
struct AnalysisResult {
    HuffmanTree::FrequencyTable frequencies;
    HuffmanTree::CodeTable codeTable;
    CompressionStats stats{};

    AnalysisResult() {
        frequencies.fill(0);
    }
};

/**
 * @brief Coordinates frequency analysis, tree construction, bit-level archive
 *        creation, validation, decompression, and reporting.
 */
class HuffmanCodec {
public:
    static const char MAGIC_SIGNATURE[4];
    static constexpr std::uint8_t FORMAT_VERSION = 1;
    static constexpr std::uint64_t HEADER_SIZE_BYTES = 4 + 1 + 8 + (256 * 8) + 8;  // 2069 bytes

    /**
     * @brief Compresses inputPath to outputPath using the custom .huff archive format.
     *
     * Uses two streaming passes over inputPath to keep memory usage constant.
     * Throws std::runtime_error on I/O, path conflict, or overwrite policy errors.
     */
    CompressionStats compress(const std::string& inputPath,
                              const std::string& outputPath,
                              bool overwrite = true);

    /**
     * @brief Decompresses inputPath (.huff archive) to outputPath.
     *
     * Validates magic signature, version, header integrity, frequency totals,
     * bit count, and payload length before and during decoding.
     */
    CompressionStats decompress(const std::string& inputPath,
                                const std::string& outputPath,
                                bool overwrite = true);

    /**
     * @brief Analyzes a file without writing an archive and returns frequencies, codes, and stats.
     */
    AnalysisResult analyzeFile(const std::string& inputPath);

    /**
     * @brief Analyzes an in-memory byte buffer and returns frequencies, codes, and stats.
     */
    AnalysisResult analyzeBuffer(const std::vector<std::uint8_t>& data);

    /**
     * @brief Computes byte frequencies across a file using streaming reads.
     */
    static HuffmanTree::FrequencyTable calculateFrequencies(const std::string& inputPath);

    /**
     * @brief Computes byte frequencies across an in-memory byte buffer.
     */
    static HuffmanTree::FrequencyTable calculateFrequencies(const std::vector<std::uint8_t>& data);

    /**
     * @brief Returns a human-readable label for printable and non-printable bytes.
     */
    static std::string formatSymbol(std::uint8_t byte);

    /**
     * @brief Prints the frequency and Huffman code table sorted by descending frequency.
     */
    static void printCodeTable(std::ostream& os,
                               const HuffmanTree::FrequencyTable& frequencies,
                               const HuffmanTree::CodeTable& codeTable);

    /**
     * @brief Returns the latest computed compression statistics.
     */
    const CompressionStats& getStatistics() const noexcept;

    /**
     * @brief Returns the latest constructed Huffman tree.
     */
    const HuffmanTree& getTree() const noexcept;

private:
    static void validateInputOutputPaths(const std::string& inputPath,
                                         const std::string& outputPath,
                                         bool overwrite);

    static void writeUint64LE(std::ostream& out, std::uint64_t value);
    static std::uint64_t readUint64LE(std::istream& in);

    static void writeHeader(std::ostream& out,
                            std::uint64_t originalSize,
                            const HuffmanTree::FrequencyTable& frequencies,
                            std::uint64_t validEncodedBits);

    HuffmanTree tree_;
    CompressionStats lastStats_{};
};

}  // namespace huffman

#endif  // HUFFMAN_CODEC_HPP
