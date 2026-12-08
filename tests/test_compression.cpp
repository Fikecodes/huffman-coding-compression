#include "BitReader.hpp"
#include "BitWriter.hpp"
#include "FileManager.hpp"
#include "HuffmanCodec.hpp"

#include <cstdint>
#include <cstdio>
#include <iostream>
#include <sstream>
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

bool roundTripBytes(const std::vector<std::uint8_t>& inputBytes,
                    const std::string& tag,
                    huffman::CompressionStats* outStats = nullptr) {
    const std::string inPath = "test_tmp_" + tag + "_in.bin";
    const std::string compPath = "test_tmp_" + tag + ".huff";
    const std::string restPath = "test_tmp_" + tag + "_out.bin";

    huffman::FileManager::writeAllBytes(inPath, inputBytes);

    huffman::HuffmanCodec codec;
    const huffman::CompressionStats stats = codec.compress(inPath, compPath, true);
    if (outStats != nullptr) {
        *outStats = stats;
    }
    codec.decompress(compPath, restPath, true);

    const bool identical = huffman::FileManager::filesAreIdentical(inPath, restPath);

    std::remove(inPath.c_str());
    std::remove(compPath.c_str());
    std::remove(restPath.c_str());
    return identical;
}

}  // namespace

int runCompressionTests() {
    std::cout << "[Suite] Compression & Bit-Level Packing Tests\n";
    int failures = 0;

    // Test: BitWriter packs "10110101" into single byte 0xB5 and "101" into 0xA0
    {
        std::ostringstream oss(std::ios::binary);
        huffman::BitWriter writer(oss);
        writer.writeBits("10110101");
        writer.writeBits("101");
        writer.flush();

        const std::string raw = oss.str();
        check(raw.size() == 2, "BitWriter packs 11 bits into exactly 2 bytes", failures);
        check(static_cast<std::uint8_t>(raw[0]) == 0xB5,
              "BitWriter packs '10110101' as 0xB5", failures);
        check(static_cast<std::uint8_t>(raw[1]) == 0xA0,
              "BitWriter pads '101' as 0xA0", failures);
        check(writer.getTotalBitsWritten() == 11,
              "BitWriter tracks exact valid bit count (11)", failures);

        std::istringstream iss(raw, std::ios::binary);
        huffman::BitReader reader(iss, 11);
        std::string readBack;
        while (reader.hasNextBit()) {
            readBack += (reader.readBit() == 1 ? '1' : '0');
        }
        check(readBack == "10110101101",
              "BitReader extracts exact bit sequence without padding corruption", failures);
    }

    // Test: Repeated characters round-trip
    {
        const std::string text = "AAAAABBBBBCCCCCC";
        const std::vector<std::uint8_t> data(text.begin(), text.end());
        check(roundTripBytes(data, "repeated"), "Round-trip repeated characters (AAAAABBBBBCCCCCC)",
              failures);
    }

    // Test: Different frequencies round-trip ("AAABBC")
    {
        const std::string text = "AAABBC";
        const std::vector<std::uint8_t> data(text.begin(), text.end());
        check(roundTripBytes(data, "diff_freq"), "Round-trip different frequencies (AAABBC)",
              failures);
    }

    // Test: Spaces, tabs, newlines, punctuation, digits, and UTF-8 bytes
    {
        const std::string text =
            "Line 1:\tTabbed value = 42!\n"
            "Line 2: Spaces   and   punctuation; (a + b) * c.\r\n"
            "UTF-8 test: cafe\xC3\xA9, \xCE\xA9, \xE2\x82\xAC.\n";
        const std::vector<std::uint8_t> data(text.begin(), text.end());
        check(roundTripBytes(data, "whitespace_utf8"),
              "Round-trip spaces, tabs, CRLF/LF newlines, and UTF-8 bytes", failures);
    }

    // Test: Large input (~300 KB repetitive text achieves real compression)
    {
        const std::string chunk =
            "Data structures and algorithms enable efficient lossless compression via Huffman trees. ";
        std::vector<std::uint8_t> largeData;
        largeData.reserve(chunk.size() * 3500);
        for (int i = 0; i < 3500; ++i) {
            largeData.insert(largeData.end(), chunk.begin(), chunk.end());
        }

        huffman::CompressionStats stats;
        const bool ok = roundTripBytes(largeData, "large_input", &stats);
        check(ok, "Round-trip large input (~300 KB)", failures);
        check(stats.actualCompressedSize < stats.originalSize,
              "Large repetitive text achieves positive actual compression", failures);
    }

    return failures;
}
