#include "HuffmanCodec.hpp"
#include "Statistics.hpp"

#include <cmath>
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

bool approxEqual(double a, double b, double eps = 1e-6) {
    return std::fabs(a - b) <= eps;
}

}  // namespace

int runStatisticsTests() {
    std::cout << "[Suite] Compression Statistics Tests\n";
    int failures = 0;

    // Test: Known distribution "AAAAABBBCCD" (11 bytes)
    // Frequencies: A=5, B=3, C=2, D=1 -> optimal lengths: A=1, B=2, C=3, D=3
    // Total encoded bits = 5*1 + 3*2 + 2*3 + 1*3 = 20 bits
    {
        const std::string text = "AAAAABBBCCD";
        std::vector<std::uint8_t> data(text.begin(), text.end());

        huffman::HuffmanCodec codec;
        const huffman::AnalysisResult res = codec.analyzeBuffer(data);
        const huffman::CompressionStats& s = res.stats;

        check(s.originalSize == 11, "Original size is 11 bytes", failures);
        check(s.uniqueSymbols == 4, "Unique symbols is 4", failures);
        check(s.totalEncodedBits == 20, "Total encoded bits for AAAAABBBCCD is 20", failures);
        check(approxEqual(s.theoreticalCompressedSize, 2.5),
              "Theoretical payload size is 2.5 bytes", failures);
        check(s.encodedPayloadSize == 3, "Packed payload size is 3 bytes", failures);
        check(s.headerOverhead == huffman::HuffmanCodec::HEADER_SIZE_BYTES,
              "Header overhead equals 2069 bytes", failures);
        check(s.actualCompressedSize == huffman::HuffmanCodec::HEADER_SIZE_BYTES + 3,
              "Actual archive size equals header + payload (2072 bytes)", failures);

        const double expectedRatio = 11.0 / static_cast<double>(s.actualCompressedSize);
        const double expectedSavings =
            ((11.0 - static_cast<double>(s.actualCompressedSize)) / 11.0) * 100.0;
        const double expectedAvgLen = 20.0 / 11.0;

        check(approxEqual(s.compressionRatio, expectedRatio),
              "Compression ratio formula matches Original / Actual", failures);
        check(approxEqual(s.spaceSavingsPercent, expectedSavings),
              "Negative space savings handled accurately for tiny inputs", failures);
        check(approxEqual(s.averageCodeLength, expectedAvgLen),
              "Average code length matches TotalBits / OriginalSize", failures);
        check(s.shannonEntropy > 0.0 && s.shannonEntropy <= s.averageCodeLength + 1e-9,
              "Shannon entropy <= average Huffman code length", failures);
    }

    // Test: Uniform 2-symbol distribution ("ABABABAB") has entropy == 1.0 == avg length
    {
        const std::string text = "ABABABAB";
        std::vector<std::uint8_t> data(text.begin(), text.end());

        huffman::HuffmanCodec codec;
        const huffman::AnalysisResult res = codec.analyzeBuffer(data);
        check(approxEqual(res.stats.shannonEntropy, 1.0),
              "Uniform 2-symbol distribution has Shannon entropy = 1.0", failures);
        check(approxEqual(res.stats.averageCodeLength, 1.0),
              "Uniform 2-symbol distribution has average code length = 1.0", failures);
    }

    // Test: Empty input statistics have no NaN/Inf/division-by-zero
    {
        huffman::HuffmanCodec codec;
        const huffman::AnalysisResult res = codec.analyzeBuffer(std::vector<std::uint8_t>());
        const huffman::CompressionStats& s = res.stats;
        check(s.originalSize == 0 && s.compressionRatio == 0.0 && s.spaceSavingsPercent == 0.0 &&
                  s.averageCodeLength == 0.0 && s.shannonEntropy == 0.0,
              "Empty input statistics safely avoid division by zero", failures);
        const std::string report = huffman::Statistics::formatReport(s);
        check(report.find("N/A (empty input)") != std::string::npos,
              "Empty input report displays N/A safely", failures);
    }

    return failures;
}
