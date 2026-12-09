// huffman.cpp  --  Huffman coding from scratch (C++17)
//
// Build:  g++ -std=c++17 -O2 -Wall -Wextra -o huffman huffman.cpp
// Use:    ./huffman                       -> demo on a built-in sentence
//         ./huffman demo "any text"       -> demo on your own text
//         ./huffman tree "any text"       -> print ASCII Huffman tree
//         ./huffman info out.huf          -> inspect HUF1 file header
//         ./huffman bench [in.txt]        -> benchmark encode/decode speed
//         ./huffman compress   in.txt out.huf
//         ./huffman decompress out.huf back.txt

#include "huffman.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// STEP 5: Measure efficiency.
// Shannon entropy H = -sum p*log2(p) is the theoretical minimum average
// bits/symbol for coding each byte independently. Huffman guarantees
//        H  <=  average code length  <  H + 1.
// ---------------------------------------------------------------------------
void report(const Bytes& data) {
    FreqTable freq = countFrequencies(data);
    HuffmanTree tree(freq);
    const double n = static_cast<double>(data.size());

    std::vector<int> syms;
    for (int s = 0; s < 256; ++s) if (freq[s]) syms.push_back(s);
    std::stable_sort(syms.begin(), syms.end(), [&](int a, int b) { return freq[a] > freq[b]; });

    std::cout << "\nSymbol   Freq   Code\n---------------------\n";
    double entropy = 0.0;
    std::uint64_t totalBits = 0;
    for (int s : syms) {
        std::cout << std::left << std::setw(8) << printable(s) << std::setw(7) << freq[s]
                  << tree.codes()[s] << '\n';
        double p = static_cast<double>(freq[s]) / n;
        entropy -= p * std::log2(p);
        totalBits += freq[s] * static_cast<std::uint64_t>(tree.codes()[s].size());
    }
    // A single-symbol input still costs 1 bit per symbol (see build()).
    double avg = n ? static_cast<double>(totalBits) / n : 0.0;
    std::uint64_t payloadBytes = (totalBits + 7) / 8;
    Bytes packed = compress(data);
    double payloadRatio = n ? static_cast<double>(totalBits) / (n * 8.0) * 100.0 : 0.0;
    double totalRatio = n ? static_cast<double>(packed.size()) / n * 100.0 : 0.0;
    double payloadSaved = n ? 100.0 - payloadRatio : 0.0;
    double totalSaved = n ? 100.0 - totalRatio : 0.0;

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "\nOriginal size        : " << data.size() << " bytes (" << data.size() * 8 << " bits)\n"
              << "Payload (bits only)  : " << totalBits << " bits = " << payloadBytes << " bytes\n"
              << "Header               : " << 14 + 5 * syms.size() << " bytes\n"
              << "Total compressed     : " << packed.size() << " bytes\n"
              << "Entropy H            : " << entropy << " bits/symbol\n"
              << "Avg Huffman length   : " << avg << " bits/symbol\n"
              << "Payload ratio        : " << payloadRatio << " % of original\n"
              << "Payload space saved  : " << payloadSaved << " %\n"
              << "Total ratio          : " << totalRatio << " % of original\n"
              << "Total space saved    : " << totalSaved << " %\n";

    std::cout << "Round-trip check     : " << (decompress(packed) == data ? "OK" : "FAILED") << '\n';
}

void printTreeNode(const Node* node, const std::string& prefix, bool isLast, const std::string& edge) {
    if (!node) return;
    std::cout << prefix << (isLast ? "`-- " : "|-- ") << edge;
    if (node->isLeaf()) {
        std::cout << printable(node->symbol) << " (freq=" << node->freq << ")\n";
        return;
    }
    std::cout << "* (freq=" << node->freq << ")\n";
    std::string nextPrefix = prefix + (isLast ? "    " : "|   ");
    if (node->left && node->right) {
        printTreeNode(node->left, nextPrefix, false, "[0] ");
        printTreeNode(node->right, nextPrefix, true, "[1] ");
    } else if (node->left) {
        printTreeNode(node->left, nextPrefix, true, "[0] ");
    } else if (node->right) {
        printTreeNode(node->right, nextPrefix, true, "[1] ");
    }
}

void printTree(const Bytes& data) {
    FreqTable freq = countFrequencies(data);
    HuffmanTree tree(freq);
    const Node* root = tree.root();
    if (!root) {
        std::cout << "(empty tree)\n";
        return;
    }
    std::cout << "root (freq=" << root->freq << ")\n";
    if (root->left && root->right) {
        printTreeNode(root->left, "", false, "[0] ");
        printTreeNode(root->right, "", true, "[1] ");
    } else if (root->left) {
        printTreeNode(root->left, "", true, "[0] ");
    } else if (root->right) {
        printTreeNode(root->right, "", true, "[1] ");
    }
}

void printInfo(const Bytes& in) {
    std::size_t payloadPos = 0;
    HeaderInfo info = parseHeader(in, payloadPos);
    std::size_t payloadBytes = in.size() - payloadPos;
    double ratio = info.originalSize
        ? (static_cast<double>(in.size()) / static_cast<double>(info.originalSize)) * 100.0
        : 0.0;

    std::cout << "Format           : HUF1\n"
              << "Original size    : " << info.originalSize << " bytes\n"
              << "Distinct symbols : " << info.distinct << '\n'
              << "Header size      : " << info.headerBytes << " bytes\n"
              << "Payload size     : " << payloadBytes << " bytes\n"
              << "Total file size  : " << in.size() << " bytes\n"
              << "Total ratio      : " << std::fixed << std::setprecision(2) << ratio << " %\n";

    std::vector<int> syms;
    for (int s = 0; s < 256; ++s) {
        if (info.freq[s]) syms.push_back(s);
    }
    std::stable_sort(syms.begin(), syms.end(), [&](int a, int b) {
        return info.freq[a] > info.freq[b];
    });
    if (!syms.empty()) {
        std::cout << "\nSymbol   Freq\n--------------\n";
        for (int s : syms) {
            std::cout << std::left << std::setw(8) << printable(s) << info.freq[s] << '\n';
        }
    }
}

void runBenchmark(const Bytes& data) {
    using clock = std::chrono::steady_clock;

    auto t0 = clock::now();
    Bytes packed = compress(data);
    auto t1 = clock::now();
    Bytes restored = decompress(packed);
    auto t2 = clock::now();

    if (restored != data) throw std::runtime_error("benchmark round-trip failed");

    double compMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
    double decompMs = std::chrono::duration<double, std::milli>(t2 - t1).count();
    double mb = static_cast<double>(data.size()) / (1024.0 * 1024.0);
    double compSpeed = compMs > 0.0 ? mb / (compMs / 1000.0) : 0.0;
    double decompSpeed = decompMs > 0.0 ? mb / (decompMs / 1000.0) : 0.0;
    double ratio = data.empty() ? 0.0
        : (static_cast<double>(packed.size()) / static_cast<double>(data.size())) * 100.0;

    std::cout << std::fixed << std::setprecision(2)
              << "Input size       : " << data.size() << " bytes\n"
              << "Compressed size  : " << packed.size() << " bytes (" << ratio << " %)\n"
              << "Compress time    : " << compMs << " ms (" << compSpeed << " MB/s)\n"
              << "Decompress time  : " << decompMs << " ms (" << decompSpeed << " MB/s)\n"
              << "Round-trip check : OK\n";
}

// ---------------------------------------------------------------------------
Bytes readFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot open " + path);
    Bytes data;
    std::array<char, 65536> buf{};
    while (f) {
        f.read(buf.data(), static_cast<std::streamsize>(buf.size()));
        std::streamsize got = f.gcount();
        if (got > 0) {
            data.insert(data.end(),
                        reinterpret_cast<const Byte*>(buf.data()),
                        reinterpret_cast<const Byte*>(buf.data()) + got);
        }
    }
    if (f.bad() || (f.fail() && !f.eof())) throw std::runtime_error("error reading " + path);
    return data;
}
void writeFile(const std::string& path, const Bytes& d) {
    std::ofstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot write " + path);
    if (!d.empty()) {
        f.write(reinterpret_cast<const char*>(d.data()), static_cast<std::streamsize>(d.size()));
    }
    f.flush();
    if (!f) throw std::runtime_error("error writing " + path);
}

void printUsage(std::ostream& os) {
    os << "usage:\n"
       << "  huffman [demo [text]]         run demo and entropy/ratio report\n"
       << "  huffman tree [text]           print ASCII Huffman tree\n"
       << "  huffman info file.huf         inspect a HUF1 file header\n"
       << "  huffman bench [file]          benchmark compression & decompression\n"
       << "  huffman compress   in out     compress a file to HUF1 format\n"
       << "  huffman decompress in out     decompress a HUF1 file\n"
       << "  huffman -h | --help           show this help message\n";
}

int main(int argc, char** argv) {
    try {
        std::string mode = argc > 1 ? argv[1] : "demo";
        if (mode == "-h" || mode == "--help" || mode == "help") {
            printUsage(std::cout);
            return 0;
        }
        if (mode == "demo" && argc <= 3) {
            std::string text = argc > 2 ? argv[2] : "this is an example of a huffman tree";
            report(Bytes(text.begin(), text.end()));
        } else if (mode == "tree" && argc <= 3) {
            std::string text = argc > 2 ? argv[2] : "this is an example of a huffman tree";
            printTree(Bytes(text.begin(), text.end()));
        } else if (mode == "info" && argc == 3) {
            printInfo(readFile(argv[2]));
        } else if (mode == "bench" && argc <= 3) {
            Bytes sample;
            if (argc == 3) {
                sample = readFile(argv[2]);
            } else {
                const std::string phrase = "huffman coding compresses frequent symbols into shorter bit sequences.\n";
                sample.reserve(256 * 1024);
                while (sample.size() < 256 * 1024) {
                    sample.insert(sample.end(), phrase.begin(), phrase.end());
                }
                sample.resize(256 * 1024);
            }
            runBenchmark(sample);
        } else if (mode == "compress" && argc == 4) {
            Bytes in = readFile(argv[2]), out = compress(in);
            writeFile(argv[3], out);
            double ratio = in.empty() ? 0.0
                : (static_cast<double>(out.size()) / static_cast<double>(in.size())) * 100.0;
            std::cout << in.size() << " -> " << out.size() << " bytes ("
                      << std::fixed << std::setprecision(1) << ratio << "%)\n";
        } else if (mode == "decompress" && argc == 4) {
            Bytes out = decompress(readFile(argv[2]));
            writeFile(argv[3], out);
            std::cout << "done (" << out.size() << " bytes)\n";
        } else {
            printUsage(std::cerr);
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
}
