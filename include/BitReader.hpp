#ifndef BIT_READER_HPP
#define BIT_READER_HPP

#include <cstdint>
#include <istream>

namespace huffman {

/**
 * @brief Extracts individual bits (MSB-first) from a binary input stream.
 *
 * Strictly enforces the recorded valid bit count so padding bits in the
 * final byte are never mistakenly interpreted as encoded data.
 */
class BitReader {
public:
    /**
     * @brief Constructs a BitReader over a binary stream with a known bit count.
     */
    BitReader(std::istream& in, std::uint64_t totalValidBits);

    /**
     * @brief Returns true if fewer than totalValidBits have been read.
     */
    bool hasNextBit() const noexcept;

    /**
     * @brief Reads and returns the next valid bit (0 or 1).
     *
     * Throws std::runtime_error if totalValidBits is exceeded or the stream
     * reaches EOF unexpectedly before totalValidBits are read.
     */
    int readBit();

    std::uint64_t getBitsRead() const noexcept;
    std::uint64_t getTotalValidBits() const noexcept;

private:
    std::istream& in_;
    std::uint64_t totalValidBits_ = 0;
    std::uint64_t bitsRead_ = 0;
    std::uint8_t currentByte_ = 0;
    int bitIndex_ = 8;  ///< 8 forces a fresh byte read on the first readBit().
};

}  // namespace huffman

#endif  // BIT_READER_HPP
