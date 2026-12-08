#ifndef BIT_WRITER_HPP
#define BIT_WRITER_HPP

#include <cstdint>
#include <ostream>
#include <string>

namespace huffman {

/**
 * @brief Packs individual bits (MSB-first) into 8-bit bytes on a binary stream.
 */
class BitWriter {
public:
    /**
     * @brief Constructs a BitWriter targeting an open binary output stream.
     */
    explicit BitWriter(std::ostream& out);

    /**
     * @brief Writes a single bit (0 or 1) into the internal 8-bit buffer.
     *
     * Throws std::invalid_argument if bit is not 0 or 1, or std::runtime_error
     * if writing to the underlying stream fails.
     */
    void writeBit(int bit);

    /**
     * @brief Writes each character ('0' or '1') of a bit string sequentially.
     */
    void writeBits(const std::string& bits);

    /**
     * @brief Flushes any remaining bits in the buffer, zero-padding unused bits.
     */
    void flush();

    /**
     * @brief Returns the total number of individual bits written via writeBit/writeBits.
     */
    std::uint64_t getTotalBitsWritten() const noexcept;

    /**
     * @brief Returns the number of full or padded bytes written to the stream so far.
     */
    std::uint64_t getTotalBytesWritten() const noexcept;

private:
    void flushBufferByte();

    std::ostream& out_;
    std::uint8_t buffer_ = 0;
    int bitCount_ = 0;
    std::uint64_t totalBitsWritten_ = 0;
    std::uint64_t totalBytesWritten_ = 0;
};

}  // namespace huffman

#endif  // BIT_WRITER_HPP
