#include "FileManager.hpp"
#include "HuffmanCodec.hpp"

#include <cstdint>
#include <cstdio>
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

}  // namespace

int runDecompressionTests() {
    std::cout << "[Suite] Decompression & Archive Verification Tests\n";
    int failures = 0;

    // Test: Archive header magic, version, and exact file size check
    {
        const std::string text = "AAAAABBBCCD";
        const std::string inPath = "test_tmp_header_in.txt";
        const std::string compPath = "test_tmp_header.huff";
        const std::string restPath = "test_tmp_header_out.txt";

        huffman::FileManager::writeAllBytes(
            inPath, std::vector<std::uint8_t>(text.begin(), text.end()));

        huffman::HuffmanCodec codec;
        const huffman::CompressionStats stats = codec.compress(inPath, compPath, true);
        const std::vector<std::uint8_t> archiveBytes = huffman::FileManager::readAllBytes(compPath);

        check(archiveBytes.size() == stats.actualCompressedSize,
              "Archive file byte size matches reported actualCompressedSize", failures);
        check(archiveBytes.size() >= huffman::HuffmanCodec::HEADER_SIZE_BYTES &&
                  archiveBytes[0] == 'H' && archiveBytes[1] == 'U' && archiveBytes[2] == 'F' &&
                  archiveBytes[3] == 'F' &&
                  archiveBytes[4] == huffman::HuffmanCodec::FORMAT_VERSION,
              "Archive header starts with 'HUFF' magic and version 1", failures);

        codec.decompress(compPath, restPath, true);
        check(huffman::FileManager::filesAreIdentical(inPath, restPath),
              "Decompression restores AAAAABBBCCD identically", failures);

        std::remove(inPath.c_str());
        std::remove(compPath.c_str());
        std::remove(restPath.c_str());
    }

    // Test: All 256 possible byte values (0x00 through 0xFF)
    {
        std::vector<std::uint8_t> allBytes;
        allBytes.reserve(256 * 10);
        for (int repeat = 0; repeat < 10; ++repeat) {
            for (int b = 0; b < 256; ++b) {
                allBytes.push_back(static_cast<std::uint8_t>(b));
            }
        }

        const std::string inPath = "test_tmp_allbytes_in.bin";
        const std::string compPath = "test_tmp_allbytes.huff";
        const std::string restPath = "test_tmp_allbytes_out.bin";

        huffman::FileManager::writeAllBytes(inPath, allBytes);

        huffman::HuffmanCodec codec;
        const huffman::CompressionStats stats = codec.compress(inPath, compPath, true);
        codec.decompress(compPath, restPath, true);

        check(stats.uniqueSymbols == 256, "All 256 unique byte symbols detected", failures);
        check(huffman::FileManager::filesAreIdentical(inPath, restPath),
              "All 256 byte values round-trip identically", failures);

        std::remove(inPath.c_str());
        std::remove(compPath.c_str());
        std::remove(restPath.c_str());
    }

    // Test: Equal frequencies ("ABCDEFGH") round-trip
    {
        const std::string text = "ABCDEFGH";
        const std::string inPath = "test_tmp_eq_in.txt";
        const std::string compPath = "test_tmp_eq.huff";
        const std::string restPath = "test_tmp_eq_out.txt";

        huffman::FileManager::writeAllBytes(
            inPath, std::vector<std::uint8_t>(text.begin(), text.end()));

        huffman::HuffmanCodec codec;
        codec.compress(inPath, compPath, true);
        codec.decompress(compPath, restPath, true);

        check(huffman::FileManager::filesAreIdentical(inPath, restPath),
              "Equal frequencies round-trip identically", failures);

        std::remove(inPath.c_str());
        std::remove(compPath.c_str());
        std::remove(restPath.c_str());
    }

    return failures;
}
