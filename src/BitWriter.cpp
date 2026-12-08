#include "BitWriter.hpp"

#include <stdexcept>

namespace huffman {

BitWriter::BitWriter(std::ostream& out) : out_(out) {}

void BitWriter::writeBit(int bit) {
    if (bit != 0 && bit != 1) {
        throw std::invalid_argument("Error: BitWriter::writeBit expects 0 or 1.");
    }

    if (bit == 1) {
        buffer_ = static_cast<std::uint8_t>(buffer_ | static_cast<std::uint8_t>(1U << (7 - bitCount_)));
    }

    ++bitCount_;
    ++totalBitsWritten_;

    if (bitCount_ == 8) {
        flushBufferByte();
    }
}

void BitWriter::writeBits(const std::string& bits) {
    for (std::size_t i = 0; i < bits.size(); ++i) {
        const char ch = bits[i];
        if (ch == '0') {
            writeBit(0);
        } else if (ch == '1') {
            writeBit(1);
        } else {
            throw std::invalid_argument("Error: BitWriter::writeBits received non-binary character.");
        }
    }
}

void BitWriter::flush() {
    if (bitCount_ > 0) {
        flushBufferByte();
    }
    out_.flush();
    if (!out_) {
        throw std::runtime_error("Error: Failed while flushing encoded bits to output stream.");
    }
}

std::uint64_t BitWriter::getTotalBitsWritten() const noexcept {
    return totalBitsWritten_;
}

std::uint64_t BitWriter::getTotalBytesWritten() const noexcept {
    return totalBytesWritten_;
}

void BitWriter::flushBufferByte() {
    const char byteToWrite = static_cast<char>(buffer_);
    out_.put(byteToWrite);
    if (!out_) {
        throw std::runtime_error("Error: Failed while writing encoded byte to output stream.");
    }
    buffer_ = 0;
    bitCount_ = 0;
    ++totalBytesWritten_;
}

}  // namespace huffman
