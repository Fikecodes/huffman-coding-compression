#include "FileManager.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#endif

namespace huffman {

namespace {

std::string normalizePathForComparison(const std::string& path) {
    if (path.empty()) {
        return "";
    }

#ifdef _WIN32
    char fullBuf[MAX_PATH];
    if (_fullpath(fullBuf, path.c_str(), MAX_PATH) != nullptr) {
        std::string resolved(fullBuf);
        for (std::size_t i = 0; i < resolved.size(); ++i) {
            if (resolved[i] == '/') {
                resolved[i] = '\\';
            } else {
                resolved[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(resolved[i])));
            }
        }
        return resolved;
    }
    std::string fallback = path;
    for (std::size_t i = 0; i < fallback.size(); ++i) {
        if (fallback[i] == '/') {
            fallback[i] = '\\';
        } else {
            fallback[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(fallback[i])));
        }
    }
    return fallback;
#else
    char* resolvedPtr = realpath(path.c_str(), nullptr);
    if (resolvedPtr != nullptr) {
        std::string resolved(resolvedPtr);
        std::free(resolvedPtr);
        return resolved;
    }
    return path;
#endif
}

}  // namespace

bool FileManager::fileExists(const std::string& path) {
    if (path.empty()) {
        return false;
    }
#ifdef _WIN32
    struct _stat64 info;
    return _stat64(path.c_str(), &info) == 0 && (info.st_mode & _S_IFREG) != 0;
#else
    struct stat info;
    return stat(path.c_str(), &info) == 0 && S_ISREG(info.st_mode);
#endif
}

std::uint64_t FileManager::getFileSize(const std::string& path) {
    if (!fileExists(path)) {
        throw std::runtime_error("Error: Unable to open input file '" + path + "'.");
    }

#ifdef _WIN32
    struct _stat64 info;
    if (_stat64(path.c_str(), &info) != 0) {
        throw std::runtime_error("Error: Unable to inspect file size for '" + path + "'.");
    }
    if (info.st_size < 0) {
        throw std::runtime_error("Error: Invalid negative file size reported for '" + path + "'.");
    }
    return static_cast<std::uint64_t>(info.st_size);
#else
    struct stat info;
    if (stat(path.c_str(), &info) != 0) {
        throw std::runtime_error("Error: Unable to inspect file size for '" + path + "'.");
    }
    if (info.st_size < 0) {
        throw std::runtime_error("Error: Invalid negative file size reported for '" + path + "'.");
    }
    return static_cast<std::uint64_t>(info.st_size);
#endif
}

bool FileManager::pathsReferToSameFile(const std::string& pathA, const std::string& pathB) {
    return normalizePathForComparison(pathA) == normalizePathForComparison(pathB);
}

std::vector<std::uint8_t> FileManager::readAllBytes(const std::string& path) {
    if (!fileExists(path)) {
        throw std::runtime_error("Error: Unable to open input file '" + path + "'.");
    }

    std::ifstream in(path.c_str(), std::ios::binary | std::ios::ate);
    if (!in) {
        throw std::runtime_error("Error: Unable to open input file '" + path + "'.");
    }

    const std::streampos endPos = in.tellg();
    if (endPos < 0) {
        throw std::runtime_error("Error: Failed to determine size of file '" + path + "'.");
    }

    const std::size_t size = static_cast<std::size_t>(endPos);
    std::vector<std::uint8_t> buffer(size);
    in.seekg(0, std::ios::beg);

    if (size > 0) {
        in.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(size));
        if (!in) {
            throw std::runtime_error("Error: Failed while reading input file '" + path + "'.");
        }
    }

    return buffer;
}

void FileManager::writeAllBytes(const std::string& path, const std::vector<std::uint8_t>& data) {
    std::ofstream out(path.c_str(), std::ios::binary | std::ios::trunc);
    if (!out) {
        throw std::runtime_error("Error: Unable to open output file '" + path + "'.");
    }

    if (!data.empty()) {
        out.write(reinterpret_cast<const char*>(data.data()),
                  static_cast<std::streamsize>(data.size()));
    }

    out.flush();
    if (!out) {
        throw std::runtime_error("Error: Failed while writing output file '" + path + "'.");
    }
}

bool FileManager::filesAreIdentical(const std::string& pathA, const std::string& pathB) {
    if (!fileExists(pathA) || !fileExists(pathB)) {
        return false;
    }

    if (getFileSize(pathA) != getFileSize(pathB)) {
        return false;
    }

    std::ifstream fileA(pathA.c_str(), std::ios::binary);
    std::ifstream fileB(pathB.c_str(), std::ios::binary);
    if (!fileA || !fileB) {
        return false;
    }

    constexpr std::size_t kBufferSize = 65536;
    std::vector<char> bufA(kBufferSize);
    std::vector<char> bufB(kBufferSize);

    while (fileA && fileB) {
        fileA.read(bufA.data(), static_cast<std::streamsize>(kBufferSize));
        fileB.read(bufB.data(), static_cast<std::streamsize>(kBufferSize));

        const std::streamsize readA = fileA.gcount();
        const std::streamsize readB = fileB.gcount();
        if (readA != readB) {
            return false;
        }
        if (readA == 0) {
            break;
        }
        if (!std::equal(bufA.begin(), bufA.begin() + readA, bufB.begin())) {
            return false;
        }
    }

    return fileA.eof() && fileB.eof();
}

}  // namespace huffman
