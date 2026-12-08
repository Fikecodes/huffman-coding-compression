#include "Statistics.hpp"

#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace huffman {

CompressionStats Statistics::compute(const HuffmanTree::FrequencyTable& frequencies,
                                     const HuffmanTree::CodeTable& codeTable,
                                     std::uint64_t headerSizeBytes) {
    CompressionStats stats;

    for (std::size_t i = 0; i < frequencies.size(); ++i) {
        const std::uint64_t freq = frequencies[i];
        if (freq == 0) {
            continue;
        }

        if (stats.originalSize > std::numeric_limits<std::uint64_t>::max() - freq) {
            throw std::overflow_error("Error: Original file size overflows 64-bit counter.");
        }
        stats.originalSize += freq;
        ++stats.uniqueSymbols;

        const std::uint64_t codeLen = static_cast<std::uint64_t>(codeTable[i].size());
        if (codeLen > 0 && freq > std::numeric_limits<std::uint64_t>::max() / codeLen) {
            throw std::overflow_error("Error: Encoded bit count multiplication overflow.");
        }
        const std::uint64_t symbolBits = freq * codeLen;
        if (stats.totalEncodedBits > std::numeric_limits<std::uint64_t>::max() - symbolBits) {
            throw std::overflow_error("Error: Total encoded bit count overflows 64-bit counter.");
        }
        stats.totalEncodedBits += symbolBits;
    }

    stats.theoreticalCompressedSize = static_cast<double>(stats.totalEncodedBits) / 8.0;
    stats.encodedPayloadSize = (stats.totalEncodedBits + 7ULL) / 8ULL;
    stats.headerOverhead = headerSizeBytes;
    stats.actualCompressedSize = stats.headerOverhead + stats.encodedPayloadSize;

    if (stats.originalSize > 0) {
        const double orig = static_cast<double>(stats.originalSize);
        const double actual = static_cast<double>(stats.actualCompressedSize);

        stats.compressionRatio = (stats.actualCompressedSize > 0) ? (orig / actual) : 0.0;
        stats.spaceSavingsPercent = ((orig - actual) / orig) * 100.0;
        stats.averageCodeLength = static_cast<double>(stats.totalEncodedBits) / orig;

        double entropy = 0.0;
        for (std::size_t i = 0; i < frequencies.size(); ++i) {
            if (frequencies[i] == 0) {
                continue;
            }
            const double p = static_cast<double>(frequencies[i]) / orig;
            entropy -= p * std::log2(p);
        }
        stats.shannonEntropy = entropy;
    }

    return stats;
}

std::string Statistics::formatReport(const CompressionStats& stats) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(4);

    oss << "+----------------------------------+---------------------------+\n";
    oss << "| Metric                           | Value                     |\n";
    oss << "+----------------------------------+---------------------------+\n";

    auto rowStr = [&oss](const std::string& label, const std::string& value) {
        oss << "| " << std::left << std::setw(32) << label
            << " | " << std::right << std::setw(25) << value << " |\n";
    };

    rowStr("Original Size (bytes)", std::to_string(stats.originalSize));
    rowStr("Unique Symbols", std::to_string(stats.uniqueSymbols));
    rowStr("Total Encoded Bits", std::to_string(stats.totalEncodedBits));

    {
        std::ostringstream v;
        v << std::fixed << std::setprecision(2) << stats.theoreticalCompressedSize << " bytes";
        rowStr("Theoretical Payload Size", v.str());
    }

    rowStr("Actual Encoded Payload (bytes)", std::to_string(stats.encodedPayloadSize));
    rowStr("Archive Header Overhead (bytes)", std::to_string(stats.headerOverhead));
    rowStr("Actual Archive Size (bytes)", std::to_string(stats.actualCompressedSize));

    if (stats.originalSize == 0) {
        rowStr("Compression Ratio", "N/A (empty input)");
        rowStr("Space Savings (%)", "N/A (empty input)");
        rowStr("Average Code Length (bits/sym)", "0.0000");
        rowStr("Shannon Entropy (bits/sym)", "0.0000");
    } else {
        {
            std::ostringstream v;
            v << std::fixed << std::setprecision(4) << stats.compressionRatio << " : 1";
            rowStr("Compression Ratio", v.str());
        }
        {
            std::ostringstream v;
            v << std::fixed << std::setprecision(2) << stats.spaceSavingsPercent << " %";
            rowStr("Space Savings (%)", v.str());
        }
        {
            std::ostringstream v;
            v << std::fixed << std::setprecision(4) << stats.averageCodeLength;
            rowStr("Average Code Length (bits/sym)", v.str());
        }
        {
            std::ostringstream v;
            v << std::fixed << std::setprecision(4) << stats.shannonEntropy;
            rowStr("Shannon Entropy (bits/sym)", v.str());
        }
    }

    oss << "+----------------------------------+---------------------------+\n";
    return oss.str();
}

void Statistics::printReport(std::ostream& os, const CompressionStats& stats) {
    os << formatReport(stats);
}

}  // namespace huffman
