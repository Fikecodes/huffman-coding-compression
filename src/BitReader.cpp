#include "BitReader.hpp"

#include <stdexcept>

namespace huffman {

BitReader::BitReader(std::istream& in, std::uint64_t totalValidBits)
    : in_(in), totalValidBits_(totalValidBits) {}

bool BitReader::hasNextBit() const noexcept {
    return bitsRead_ < totalValidBits_;
}

int BitReader::readBit() {
    if (bitsRead_ >= totalValidBits_) {
        throw std::runtime_error("Error: Attempted to read past the valid encoded bit count.");
    }

    if (bitIndex_ == 8) {
        char byteChar = 0;
        if (!in_.get(byteChar)) {
            throw std::runtime_error("Error: Archive is truncated or incomplete. Unexpected end of encoded data.");
        }
        currentByte_ = static_cast<std::uint8_t>(byteChar);
        bitIndex_ = 0;
    }

    const int bit = (currentByte_ >> (7 - bitIndex_)) & 1;
    ++bitIndex_;
    ++bitsRead_;
    return bit;
}

std::uint64_t BitReader::getBitsRead() const noexcept {
    return bitsRead_;
}

std::uint64_t BitReader::getTotalValidBits() const noexcept {
    return totalValidBits_;
}

}  // namespace huffman
