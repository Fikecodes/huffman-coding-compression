#include "HuffmanCodec.hpp"

#include "BitReader.hpp"
#include "BitWriter.hpp"
#include "FileManager.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace huffman {

const char HuffmanCodec::MAGIC_SIGNATURE[4] = {'H', 'U', 'F', 'F'};

void HuffmanCodec::validateInputOutputPaths(const std::string& inputPath,
                                            const std::string& outputPath,
                                            bool overwrite) {
    if (!FileManager::fileExists(inputPath)) {
        throw std::runtime_error("Error: Unable to open input file '" + inputPath + "'.");
    }
    if (outputPath.empty()) {
        throw std::runtime_error("Error: Output file path cannot be empty.");
    }
    if (FileManager::pathsReferToSameFile(inputPath, outputPath)) {
        throw std::runtime_error("Error: Input and output paths cannot refer to the same file.");
    }
    if (!overwrite && FileManager::fileExists(outputPath)) {
        throw std::runtime_error("Error: Output file '" + outputPath +
                                 "' already exists. Use --force to overwrite.");
    }
}

void HuffmanCodec::writeUint64LE(std::ostream& out, std::uint64_t value) {
    char bytes[8];
    for (int i = 0; i < 8; ++i) {
        bytes[i] = static_cast<char>((value >> (i * 8)) & 0xFFU);
    }
    out.write(bytes, 8);
    if (!out) {
        throw std::runtime_error("Error: Failed while writing 64-bit header value.");
    }
}

std::uint64_t HuffmanCodec::readUint64LE(std::istream& in) {
    char bytes[8];
    in.read(bytes, 8);
    if (!in || in.gcount() != 8) {
        throw std::runtime_error("Error: Archive header is truncated or incomplete.");
    }
    std::uint64_t value = 0;
    for (int i = 0; i < 8; ++i) {
        value |= (static_cast<std::uint64_t>(static_cast<std::uint8_t>(bytes[i])) << (i * 8));
    }
    return value;
}

void HuffmanCodec::writeHeader(std::ostream& out,
                               std::uint64_t originalSize,
                               const HuffmanTree::FrequencyTable& frequencies,
                               std::uint64_t validEncodedBits) {
    out.write(MAGIC_SIGNATURE, 4);
    const char versionByte = static_cast<char>(FORMAT_VERSION);
    out.put(versionByte);
    if (!out) {
        throw std::runtime_error("Error: Failed while writing archive signature and version.");
    }

    writeUint64LE(out, originalSize);

    for (std::size_t i = 0; i < frequencies.size(); ++i) {
        writeUint64LE(out, frequencies[i]);
    }

    writeUint64LE(out, validEncodedBits);
}

HuffmanTree::FrequencyTable HuffmanCodec::calculateFrequencies(const std::string& inputPath) {
    if (!FileManager::fileExists(inputPath)) {
        throw std::runtime_error("Error: Unable to open input file '" + inputPath + "'.");
    }

    std::ifstream in(inputPath.c_str(), std::ios::binary);
    if (!in) {
        throw std::runtime_error("Error: Unable to open input file '" + inputPath + "'.");
    }

    HuffmanTree::FrequencyTable frequencies;
    frequencies.fill(0);
    constexpr std::size_t kBufferSize = 65536;
    std::vector<char> buffer(kBufferSize);

    while (in) {
        in.read(buffer.data(), static_cast<std::streamsize>(kBufferSize));
        const std::streamsize bytesRead = in.gcount();
        for (std::streamsize i = 0; i < bytesRead; ++i) {
            const std::uint8_t byteVal = static_cast<std::uint8_t>(buffer[static_cast<std::size_t>(i)]);
            ++frequencies[byteVal];
        }
    }

    if (in.bad()) {
        throw std::runtime_error("Error: Read failure while analyzing input file '" + inputPath + "'.");
    }

    return frequencies;
}

HuffmanTree::FrequencyTable HuffmanCodec::calculateFrequencies(const std::vector<std::uint8_t>& data) {
    HuffmanTree::FrequencyTable frequencies;
    frequencies.fill(0);
    for (std::size_t i = 0; i < data.size(); ++i) {
        ++frequencies[data[i]];
    }
    return frequencies;
}

CompressionStats HuffmanCodec::compress(const std::string& inputPath,
                                        const std::string& outputPath,
                                        bool overwrite) {
    validateInputOutputPaths(inputPath, outputPath, overwrite);

    const HuffmanTree::FrequencyTable frequencies = calculateFrequencies(inputPath);
    tree_.build(frequencies);
    const CompressionStats stats =
        Statistics::compute(frequencies, tree_.getCodeTable(), HEADER_SIZE_BYTES);

    std::ofstream out(outputPath.c_str(), std::ios::binary | std::ios::trunc);
    if (!out) {
        throw std::runtime_error("Error: Unable to create output archive '" + outputPath + "'.");
    }

    writeHeader(out, stats.originalSize, frequencies, stats.totalEncodedBits);

    if (stats.originalSize > 0) {
        std::ifstream in(inputPath.c_str(), std::ios::binary);
        if (!in) {
            throw std::runtime_error("Error: Unable to re-open input file '" + inputPath + "'.");
        }

        BitWriter bitWriter(out);
        constexpr std::size_t kBufferSize = 65536;
        std::vector<char> buffer(kBufferSize);
        const HuffmanTree::CodeTable& codes = tree_.getCodeTable();

        while (in) {
            in.read(buffer.data(), static_cast<std::streamsize>(kBufferSize));
            const std::streamsize bytesRead = in.gcount();
            for (std::streamsize i = 0; i < bytesRead; ++i) {
                const std::uint8_t byteVal =
                    static_cast<std::uint8_t>(buffer[static_cast<std::size_t>(i)]);
                bitWriter.writeBits(codes[byteVal]);
            }
        }

        if (in.bad()) {
            throw std::runtime_error("Error: Read failure while encoding input file '" + inputPath + "'.");
        }

        bitWriter.flush();

        if (bitWriter.getTotalBitsWritten() != stats.totalEncodedBits) {
            throw std::runtime_error("Error: Encoded bit count mismatch during compression.");
        }
    } else {
        out.flush();
        if (!out) {
            throw std::runtime_error("Error: Failed while writing empty archive '" + outputPath + "'.");
        }
    }

    lastStats_ = stats;
    return stats;
}

CompressionStats HuffmanCodec::decompress(const std::string& inputPath,
                                          const std::string& outputPath,
                                          bool overwrite) {
    validateInputOutputPaths(inputPath, outputPath, overwrite);

    const std::uint64_t archiveSize = FileManager::getFileSize(inputPath);
    std::ifstream in(inputPath.c_str(), std::ios::binary);
    if (!in) {
        throw std::runtime_error("Error: Unable to open compressed archive '" + inputPath + "'.");
    }

    char magic[4] = {0, 0, 0, 0};
    in.read(magic, 4);
    if (in.gcount() < 4) {
        throw std::runtime_error("Error: Archive is truncated or incomplete. Missing magic signature.");
    }

    for (int i = 0; i < 4; ++i) {
        if (magic[i] != MAGIC_SIGNATURE[i]) {
            throw std::runtime_error("Error: Invalid Huffman archive. Magic signature does not match.");
        }
    }

    if (archiveSize < HEADER_SIZE_BYTES) {
        throw std::runtime_error("Error: Archive header is truncated or incomplete.");
    }

    char versionChar = 0;
    if (!in.get(versionChar)) {
        throw std::runtime_error("Error: Archive header is truncated or incomplete.");
    }
    const std::uint8_t version = static_cast<std::uint8_t>(versionChar);
    if (version != FORMAT_VERSION) {
        throw std::runtime_error("Error: Unsupported archive version (" +
                                 std::to_string(static_cast<unsigned int>(version)) + ").");
    }

    const std::uint64_t originalSize = readUint64LE(in);

    HuffmanTree::FrequencyTable frequencies;
    frequencies.fill(0);
    std::uint64_t frequencySum = 0;
    for (std::size_t i = 0; i < frequencies.size(); ++i) {
        frequencies[i] = readUint64LE(in);
        if (frequencySum > std::numeric_limits<std::uint64_t>::max() - frequencies[i]) {
            throw std::runtime_error("Error: Corrupted archive header. Frequency table sum overflows.");
        }
        frequencySum += frequencies[i];
    }

    if (frequencySum != originalSize) {
        throw std::runtime_error(
            "Error: Invalid archive header. Frequency total does not match original file size.");
    }

    const std::uint64_t validEncodedBits = readUint64LE(in);

    tree_.build(frequencies);
    const CompressionStats stats =
        Statistics::compute(frequencies, tree_.getCodeTable(), HEADER_SIZE_BYTES);

    if (validEncodedBits != stats.totalEncodedBits) {
        throw std::runtime_error(
            "Error: Invalid archive header. Encoded bit count is inconsistent with frequency table.");
    }

    const std::uint64_t expectedPayloadBytes = (validEncodedBits + 7ULL) / 8ULL;
    const std::uint64_t expectedArchiveSize = HEADER_SIZE_BYTES + expectedPayloadBytes;

    if (archiveSize < expectedArchiveSize) {
        throw std::runtime_error("Error: Archive is truncated or incomplete.");
    }
    if (archiveSize > expectedArchiveSize) {
        throw std::runtime_error(
            "Error: Unexpected archive structure. Trailing bytes found after encoded payload.");
    }

    std::ofstream out(outputPath.c_str(), std::ios::binary | std::ios::trunc);
    if (!out) {
        throw std::runtime_error("Error: Unable to create output file '" + outputPath + "'.");
    }

    if (originalSize > 0) {
        const HuffmanNode* root = tree_.getRoot();
        if (root == nullptr) {
            throw std::runtime_error("Error: Failed to reconstruct Huffman tree from archive header.");
        }

        BitReader bitReader(in, validEncodedBits);
        constexpr std::size_t kBufferSize = 65536;
        std::vector<char> outBuffer;
        outBuffer.reserve(kBufferSize);

        auto flushOutBuffer = [&out, &outBuffer]() {
            if (!outBuffer.empty()) {
                out.write(outBuffer.data(), static_cast<std::streamsize>(outBuffer.size()));
                if (!out) {
                    throw std::runtime_error("Error: Failed while writing decompressed output file.");
                }
                outBuffer.clear();
            }
        };

        if (root->isLeaf()) {
            for (std::uint64_t i = 0; i < originalSize; ++i) {
                const int bit = bitReader.readBit();
                if (bit != 0) {
                    throw std::runtime_error(
                        "Error: Corrupted encoded bit stream for single-symbol archive.");
                }
                outBuffer.push_back(static_cast<char>(root->byte));
                if (outBuffer.size() == kBufferSize) {
                    flushOutBuffer();
                }
            }
        } else {
            for (std::uint64_t i = 0; i < originalSize; ++i) {
                const HuffmanNode* current = root;
                while (current->isInternal()) {
                    const int bit = bitReader.readBit();
                    current = (bit == 0) ? current->getLeft() : current->getRight();
                    if (current == nullptr) {
                        throw std::runtime_error(
                            "Error: Corrupted Huffman bit stream encountered invalid tree branch.");
                    }
                }
                outBuffer.push_back(static_cast<char>(current->byte));
                if (outBuffer.size() == kBufferSize) {
                    flushOutBuffer();
                }
            }
        }

        flushOutBuffer();

        if (bitReader.getBitsRead() != validEncodedBits) {
            throw std::runtime_error("Error: Encoded bit stream length mismatch after decoding.");
        }
    }

    out.flush();
    if (!out) {
        throw std::runtime_error("Error: Failed while flushing decompressed output file.");
    }

    lastStats_ = stats;
    return stats;
}

AnalysisResult HuffmanCodec::analyzeFile(const std::string& inputPath) {
    AnalysisResult result;
    result.frequencies = calculateFrequencies(inputPath);
    tree_.build(result.frequencies);
    result.codeTable = tree_.getCodeTable();
    result.stats = Statistics::compute(result.frequencies, result.codeTable, HEADER_SIZE_BYTES);
    lastStats_ = result.stats;
    return result;
}

AnalysisResult HuffmanCodec::analyzeBuffer(const std::vector<std::uint8_t>& data) {
    AnalysisResult result;
    result.frequencies = calculateFrequencies(data);
    tree_.build(result.frequencies);
    result.codeTable = tree_.getCodeTable();
    result.stats = Statistics::compute(result.frequencies, result.codeTable, HEADER_SIZE_BYTES);
    lastStats_ = result.stats;
    return result;
}

std::string HuffmanCodec::formatSymbol(std::uint8_t byte) {
    switch (byte) {
        case ' ':
            return "SPACE";
        case '\t':
            return "TAB";
        case '\n':
            return "NEWLINE";
        case '\r':
            return "CARRIAGE RETURN";
        case '\0':
            return "NULL";
        default:
            break;
    }

    if (byte >= 33 && byte <= 126) {
        return std::string("'") + static_cast<char>(byte) + "'";
    }

    std::ostringstream oss;
    oss << "0x" << std::uppercase << std::hex << std::setw(2) << std::setfill('0')
        << static_cast<unsigned int>(byte);
    return oss.str();
}

void HuffmanCodec::printCodeTable(std::ostream& os,
                                  const HuffmanTree::FrequencyTable& frequencies,
                                  const HuffmanTree::CodeTable& codeTable) {
    struct Entry {
        std::uint8_t byte;
        std::uint64_t frequency;
        std::string code;
    };

    std::vector<Entry> entries;
    for (std::size_t i = 0; i < frequencies.size(); ++i) {
        if (frequencies[i] > 0) {
            entries.push_back(Entry{static_cast<std::uint8_t>(i), frequencies[i], codeTable[i]});
        }
    }

    std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
        if (a.frequency != b.frequency) {
            return a.frequency > b.frequency;
        }
        return a.byte < b.byte;
    });

    if (entries.empty()) {
        os << "No symbols present (empty input).\n";
        return;
    }

    os << "+-----------------+------------+--------+------------------------------+\n";
    os << "| Symbol          |  Frequency | Length | Huffman Code                 |\n";
    os << "+-----------------+------------+--------+------------------------------+\n";

    for (std::size_t i = 0; i < entries.size(); ++i) {
        const Entry& e = entries[i];
        os << "| " << std::left << std::setw(15) << formatSymbol(e.byte)
           << " | " << std::right << std::setw(10) << e.frequency
           << " | " << std::right << std::setw(6) << e.code.size()
           << " | " << std::left << std::setw(28) << e.code << " |\n";
    }

    os << "+-----------------+------------+--------+------------------------------+\n";
}

const CompressionStats& HuffmanCodec::getStatistics() const noexcept {
    return lastStats_;
}

const HuffmanTree& HuffmanCodec::getTree() const noexcept {
    return tree_;
}

}  // namespace huffman
