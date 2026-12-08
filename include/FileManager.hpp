#ifndef FILE_MANAGER_HPP
#define FILE_MANAGER_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace huffman {

/**
 * @brief Utility class for safe binary file inspection, I/O validation, and comparison.
 */
class FileManager {
public:
    /**
     * @brief Returns true if a regular file (or path) exists and can be stat'd.
     */
    static bool fileExists(const std::string& path);

    /**
     * @brief Returns the size of a file in bytes. Throws std::runtime_error on failure.
     */
    static std::uint64_t getFileSize(const std::string& path);

    /**
     * @brief Checks whether two paths refer to the same underlying filesystem target.
     */
    static bool pathsReferToSameFile(const std::string& pathA, const std::string& pathB);

    /**
     * @brief Reads an entire binary file into memory. Throws std::runtime_error on failure.
     */
    static std::vector<std::uint8_t> readAllBytes(const std::string& path);

    /**
     * @brief Writes a byte buffer to a binary file. Throws std::runtime_error on failure.
     */
    static void writeAllBytes(const std::string& path, const std::vector<std::uint8_t>& data);

    /**
     * @brief Performs a streaming byte-by-byte comparison of two files.
     */
    static bool filesAreIdentical(const std::string& pathA, const std::string& pathB);
};

}  // namespace huffman

#endif  // FILE_MANAGER_HPP
