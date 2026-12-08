#include "FileManager.hpp"
#include "HuffmanCodec.hpp"
#include "Statistics.hpp"

#include <cstdio>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void printUsage(std::ostream& os) {
    os << "Huffman Coding for Lossless Data Compression (C++17)\n\n"
       << "Usage:\n"
       << "  huffman compress <input_file> <output_archive> [--force|-f]\n"
       << "  huffman decompress <input_archive> <output_file> [--force|-f]\n"
       << "  huffman codes <input_file>\n"
       << "  huffman analyze <input_file>\n"
       << "  huffman demo\n"
       << "  huffman --help | -h\n\n"
       << "Commands:\n"
       << "  compress    Compress an input file into a binary .huff archive.\n"
       << "  decompress  Restore the original file from a .huff archive.\n"
       << "  codes       Display the frequency and Huffman code table for a file.\n"
       << "  analyze     Compute and display full compression & entropy statistics.\n"
       << "  demo        Run a live end-to-end compression & decompression demonstration.\n"
       << "  --help      Show this help message.\n\n"
       << "Options:\n"
       << "  -f, --force Overwrite the output file without prompting if it already exists.\n\n"
       << "Examples:\n"
       << "  huffman compress examples/sample.txt output/sample.huff\n"
       << "  huffman decompress output/sample.huff output/restored.txt\n"
       << "  huffman codes examples/sample.txt\n"
       << "  huffman analyze examples/sample.txt\n"
       << "  huffman demo\n";
}

bool resolveOverwritePermission(const std::string& inputPath,
                                const std::string& outputPath,
                                bool forceFlag) {
    if (huffman::FileManager::pathsReferToSameFile(inputPath, outputPath)) {
        std::cerr << "Error: Input and output paths cannot refer to the same file.\n";
        return false;
    }

    if (forceFlag || !huffman::FileManager::fileExists(outputPath)) {
        return true;
    }

    std::cout << "Output file '" << outputPath << "' already exists. Overwrite? [y/N]: ";
    std::string response;
    if (!std::getline(std::cin, response)) {
        std::cerr << "Error: Operation cancelled (no overwrite confirmation).\n";
        return false;
    }

    if (!response.empty() && (response[0] == 'y' || response[0] == 'Y')) {
        return true;
    }

    std::cout << "Operation cancelled. Existing file was not modified.\n";
    return false;
}

int runCompressCommand(const std::vector<std::string>& args) {
    bool force = false;
    std::vector<std::string> positional;
    for (std::size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--force" || args[i] == "-f") {
            force = true;
        } else {
            positional.push_back(args[i]);
        }
    }

    if (positional.size() != 2) {
        std::cerr << "Error: 'compress' requires <input_file> and <output_archive>.\n";
        return 1;
    }

    const std::string& inputPath = positional[0];
    const std::string& outputPath = positional[1];

    if (!huffman::FileManager::fileExists(inputPath)) {
        std::cerr << "Error: Unable to open input file '" << inputPath << "'.\n";
        return 1;
    }

    if (!resolveOverwritePermission(inputPath, outputPath, force)) {
        return 1;
    }

    huffman::HuffmanCodec codec;
    const huffman::CompressionStats stats = codec.compress(inputPath, outputPath, true);

    std::cout << "Compression succeeded: '" << inputPath << "' -> '" << outputPath << "'\n\n";
    huffman::Statistics::printReport(std::cout, stats);
    return 0;
}

int runDecompressCommand(const std::vector<std::string>& args) {
    bool force = false;
    std::vector<std::string> positional;
    for (std::size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--force" || args[i] == "-f") {
            force = true;
        } else {
            positional.push_back(args[i]);
        }
    }

    if (positional.size() != 2) {
        std::cerr << "Error: 'decompress' requires <input_archive> and <output_file>.\n";
        return 1;
    }

    const std::string& inputPath = positional[0];
    const std::string& outputPath = positional[1];

    if (!huffman::FileManager::fileExists(inputPath)) {
        std::cerr << "Error: Unable to open input file '" << inputPath << "'.\n";
        return 1;
    }

    if (!resolveOverwritePermission(inputPath, outputPath, force)) {
        return 1;
    }

    huffman::HuffmanCodec codec;
    const huffman::CompressionStats stats = codec.decompress(inputPath, outputPath, true);

    std::cout << "Decompression succeeded: '" << inputPath << "' -> '" << outputPath << "'\n"
              << "Restored " << stats.originalSize << " bytes.\n";
    return 0;
}

int runCodesCommand(const std::vector<std::string>& args) {
    if (args.size() != 1) {
        std::cerr << "Error: 'codes' requires exactly one <input_file> argument.\n";
        return 1;
    }

    huffman::HuffmanCodec codec;
    const huffman::AnalysisResult result = codec.analyzeFile(args[0]);

    std::cout << "Huffman Code Table for '" << args[0] << "':\n\n";
    huffman::HuffmanCodec::printCodeTable(std::cout, result.frequencies, result.codeTable);
    return 0;
}

int runAnalyzeCommand(const std::vector<std::string>& args) {
    if (args.size() != 1) {
        std::cerr << "Error: 'analyze' requires exactly one <input_file> argument.\n";
        return 1;
    }

    huffman::HuffmanCodec codec;
    const huffman::AnalysisResult result = codec.analyzeFile(args[0]);

    std::cout << "Compression Analysis for '" << args[0] << "':\n\n";
    huffman::HuffmanCodec::printCodeTable(std::cout, result.frequencies, result.codeTable);
    std::cout << "\n";
    huffman::Statistics::printReport(std::cout, result.stats);
    return 0;
}

int runDemoCommand() {
    std::cout << "=====================================================================\n";
    std::cout << "         HUFFMAN CODING FOR DATA COMPRESSION - LIVE DEMO\n";
    std::cout << "=====================================================================\n\n";

    // Part A: Small walkthrough example to show bit-level encoding clearly
    const std::string smallText = "AAAAABBBCCD";
    std::vector<std::uint8_t> smallBytes(smallText.begin(), smallText.end());

    huffman::HuffmanCodec smallCodec;
    const huffman::AnalysisResult smallAnalysis = smallCodec.analyzeBuffer(smallBytes);

    std::cout << "[Part 1] Small Bit-Level Walkthrough\n";
    std::cout << "Original text (" << smallText.size() << " bytes): \"" << smallText << "\"\n\n";
    std::cout << "Frequency & Generated Huffman Code Table:\n";
    huffman::HuffmanCodec::printCodeTable(std::cout, smallAnalysis.frequencies, smallAnalysis.codeTable);

    std::string encodedBits;
    for (std::size_t i = 0; i < smallBytes.size(); ++i) {
        encodedBits += smallAnalysis.codeTable[smallBytes[i]];
    }
    std::cout << "\nEncoded bit sequence (" << encodedBits.size() << " bits vs "
              << (smallBytes.size() * 8) << " uncompressed ASCII bits):\n"
              << encodedBits << "\n\n";

    // Part B: Realistic paragraph file-based round-trip demonstration
    const std::string realisticText =
        "Data structures and algorithms are fundamental to computer science. "
        "Huffman coding is a greedy algorithm used for lossless data compression. "
        "It assigns shorter binary codes to frequent characters and longer codes "
        "to less frequent characters.";

    const std::string demoInputPath = "demo_sample_input.tmp.txt";
    const std::string demoArchivePath = "demo_sample_archive.tmp.huff";
    const std::string demoRestoredPath = "demo_sample_restored.tmp.txt";

    try {
        std::vector<std::uint8_t> realisticBytes(realisticText.begin(), realisticText.end());
        huffman::FileManager::writeAllBytes(demoInputPath, realisticBytes);

        huffman::HuffmanCodec codec;
        const huffman::CompressionStats compStats =
            codec.compress(demoInputPath, demoArchivePath, true);
        const huffman::CompressionStats decompStats =
            codec.decompress(demoArchivePath, demoRestoredPath, true);

        const std::vector<std::uint8_t> restoredBytes =
            huffman::FileManager::readAllBytes(demoRestoredPath);
        const std::string restoredText(restoredBytes.begin(), restoredBytes.end());

        const bool filesMatch =
            huffman::FileManager::filesAreIdentical(demoInputPath, demoRestoredPath);

        std::cout << "[Part 2] Realistic File Compression & Decompression Verification\n";
        std::cout << "Original text (" << realisticText.size() << " bytes):\n\""
                  << realisticText << "\"\n\n";
        std::cout << "Compression Statistics (including 2069-byte self-contained header):\n";
        huffman::Statistics::printReport(std::cout, compStats);
        std::cout << "\nDecompressed text (" << decompStats.originalSize << " bytes):\n\""
                  << restoredText << "\"\n\n";
        std::cout << "Byte-for-byte verification (Original == Restored): "
                  << (filesMatch ? "PASSED (EXACT MATCH)" : "FAILED") << "\n";

        std::remove(demoInputPath.c_str());
        std::remove(demoArchivePath.c_str());
        std::remove(demoRestoredPath.c_str());
        return filesMatch ? 0 : 1;
    } catch (...) {
        std::remove(demoInputPath.c_str());
        std::remove(demoArchivePath.c_str());
        std::remove(demoRestoredPath.c_str());
        throw;
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc < 2) {
            printUsage(std::cout);
            return 1;
        }

        const std::string command = argv[1];
        std::vector<std::string> args;
        for (int i = 2; i < argc; ++i) {
            args.emplace_back(argv[i]);
        }

        if (command == "--help" || command == "-h" || command == "help") {
            printUsage(std::cout);
            return 0;
        }
        if (command == "compress") {
            return runCompressCommand(args);
        }
        if (command == "decompress") {
            return runDecompressCommand(args);
        }
        if (command == "codes") {
            return runCodesCommand(args);
        }
        if (command == "analyze") {
            return runAnalyzeCommand(args);
        }
        if (command == "demo") {
            if (!args.empty()) {
                std::cerr << "Error: 'demo' does not take additional arguments.\n";
                return 1;
            }
            return runDemoCommand();
        }

        std::cerr << "Error: Unknown command '" << command << "'. Use --help for usage.\n";
        return 1;
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << "\n";
        return 1;
    }
}
