#include "FileManager.hpp"
#include "HuffmanCodec.hpp"

#include <cstdint>
#include <cstdio>
#include <iostream>
#include <stdexcept>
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

template <typename Func>
bool expectsThrow(Func fn) {
    try {
        fn();
        return false;
    } catch (const std::runtime_error&) {
        return true;
    } catch (const std::exception&) {
        return true;
    }
}

}  // namespace

int runEdgeCaseTests() {
    std::cout << "[Suite] Edge Cases & Error Handling Tests\n";
    int failures = 0;

    // Test 1: Empty file compression and decompression
    {
        const std::string inPath = "test_tmp_empty_in.txt";
        const std::string compPath = "test_tmp_empty.huff";
        const std::string restPath = "test_tmp_empty_out.txt";

        huffman::FileManager::writeAllBytes(inPath, std::vector<std::uint8_t>());

        huffman::HuffmanCodec codec;
        const huffman::CompressionStats stats = codec.compress(inPath, compPath, true);
        const huffman::CompressionStats decompStats = codec.decompress(compPath, restPath, true);

        check(stats.originalSize == 0 && stats.totalEncodedBits == 0,
              "Empty input produces 0 original bytes and 0 encoded bits", failures);
        check(decompStats.originalSize == 0,
              "Empty archive decompression reports 0 restored bytes", failures);
        check(huffman::FileManager::filesAreIdentical(inPath, restPath),
              "Empty file round-trip restores empty file", failures);

        std::remove(inPath.c_str());
        std::remove(compPath.c_str());
        std::remove(restPath.c_str());
    }

    // Test 2: Single character input ("AAAAAAAAAAAA")
    {
        const std::string text = "AAAAAAAAAAAA";
        const std::string inPath = "test_tmp_single_in.txt";
        const std::string compPath = "test_tmp_single.huff";
        const std::string restPath = "test_tmp_single_out.txt";

        huffman::FileManager::writeAllBytes(
            inPath, std::vector<std::uint8_t>(text.begin(), text.end()));

        huffman::HuffmanCodec codec;
        const huffman::CompressionStats stats = codec.compress(inPath, compPath, true);
        codec.decompress(compPath, restPath, true);

        check(stats.uniqueSymbols == 1 && stats.totalEncodedBits == 12,
              "Single character input encodes 12 chars in 12 bits", failures);
        check(huffman::FileManager::filesAreIdentical(inPath, restPath),
              "Single character round-trip restores exact content", failures);

        std::remove(inPath.c_str());
        std::remove(compPath.c_str());
        std::remove(restPath.c_str());
    }

    // Test 3: Corrupted archive cases & Truncated archive cases
    {
        const std::string text = "Huffman archive corruption test payload!";
        const std::string inPath = "test_tmp_corrupt_in.txt";
        const std::string compPath = "test_tmp_corrupt.huff";
        const std::string badPath = "test_tmp_corrupt_bad.huff";
        const std::string outPath = "test_tmp_corrupt_out.txt";

        huffman::FileManager::writeAllBytes(
            inPath, std::vector<std::uint8_t>(text.begin(), text.end()));

        huffman::HuffmanCodec codec;
        codec.compress(inPath, compPath, true);
        const std::vector<std::uint8_t> validArchive = huffman::FileManager::readAllBytes(compPath);

        // 3a: Bad magic signature
        {
            std::vector<std::uint8_t> bad = validArchive;
            bad[0] = 'X';
            huffman::FileManager::writeAllBytes(badPath, bad);
            check(expectsThrow([&]() { codec.decompress(badPath, outPath, true); }),
                  "Rejects archive with invalid magic signature", failures);
        }

        // 3b: Unsupported version
        {
            std::vector<std::uint8_t> bad = validArchive;
            bad[4] = 99;
            huffman::FileManager::writeAllBytes(badPath, bad);
            check(expectsThrow([&]() { codec.decompress(badPath, outPath, true); }),
                  "Rejects archive with unsupported version", failures);
        }

        // 3c: Corrupted original size (mismatch with frequency sum)
        {
            std::vector<std::uint8_t> bad = validArchive;
            bad[5] ^= 0x01;
            huffman::FileManager::writeAllBytes(badPath, bad);
            check(expectsThrow([&]() { codec.decompress(badPath, outPath, true); }),
                  "Rejects archive with inconsistent original file size", failures);
        }

        // 3d: Corrupted valid bit count
        {
            std::vector<std::uint8_t> bad = validArchive;
            bad[huffman::HuffmanCodec::HEADER_SIZE_BYTES - 1] ^= 0x01;
            huffman::FileManager::writeAllBytes(badPath, bad);
            check(expectsThrow([&]() { codec.decompress(badPath, outPath, true); }),
                  "Rejects archive with invalid encoded bit count", failures);
        }

        // 3e: Truncated header
        {
            std::vector<std::uint8_t> bad(validArchive.begin(), validArchive.begin() + 100);
            huffman::FileManager::writeAllBytes(badPath, bad);
            check(expectsThrow([&]() { codec.decompress(badPath, outPath, true); }),
                  "Rejects archive with truncated header", failures);
        }

        // 3f: Truncated payload
        {
            std::vector<std::uint8_t> bad(validArchive.begin(), validArchive.end() - 1);
            huffman::FileManager::writeAllBytes(badPath, bad);
            check(expectsThrow([&]() { codec.decompress(badPath, outPath, true); }),
                  "Rejects archive with truncated encoded payload", failures);
        }

        // 3g: Trailing extra garbage bytes
        {
            std::vector<std::uint8_t> bad = validArchive;
            bad.push_back(0xAA);
            huffman::FileManager::writeAllBytes(badPath, bad);
            check(expectsThrow([&]() { codec.decompress(badPath, outPath, true); }),
                  "Rejects archive with unexpected trailing bytes", failures);
        }

        // 3h: Missing input file and same input/output path protection
        check(expectsThrow([&]() { codec.compress("nonexistent_file_xyz.txt", outPath, true); }),
              "Rejects missing input file", failures);
        check(expectsThrow([&]() { codec.compress(inPath, inPath, true); }),
              "Rejects identical input and output paths", failures);

        std::remove(inPath.c_str());
        std::remove(compPath.c_str());
        std::remove(badPath.c_str());
        std::remove(outPath.c_str());
    }

    return failures;
}
