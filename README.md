# Huffman Coding for Data Compression

## 1. Project Overview

This project is a complete, modular **C++17** implementation of **Huffman Coding** for lossless file compression and decompression. Developed as a university-level Data Structures and Algorithms (DAA) project, it implements every stage of the algorithm from scratch—byte frequency analysis, deterministic min-priority queue construction, Huffman binary tree building, prefix-free variable-length code generation, true bit-level packing/unpacking (`BitWriter` and `BitReader`), a self-contained binary `.huff` archive format, information-theoretic statistics (including Shannon entropy), and an automated C++ test suite.

## 2. Problem Statement

Standard uncompressed text and binary files store every symbol using a fixed 8-bit byte (`ASCII` or `UTF-8` byte stream), regardless of how often each symbol occurs. In structured text—such as English prose or source code—symbol frequencies are highly skewed: spaces and common vowels appear far more often than punctuation or rare uppercase letters. Assigning fixed 8-bit codes wastes storage space. The problem is to design and implement a lossless, deterministic, bit-level compressor in C++ that exploits symbol frequency skewness without losing a single byte during decompression.

## 3. Objectives

- Implement Huffman coding manually from scratch in modern C++ without third-party compression libraries.
- Analyze byte frequencies across arbitrary files (ASCII, whitespace, UTF-8, and binary data) using bounded memory.
- Construct a deterministic Huffman binary tree using a custom-comparator `std::priority_queue`.
- Generate prefix-free variable-length binary codes via recursive tree traversal.
- Perform genuine bit-level I/O (`BitWriter` and `BitReader`) rather than storing `'0'`/`'1'` text strings.
- Design a portable, little-endian `.huff` binary archive format with strict header and payload validation.
- Compute and display compression efficiency metrics alongside Shannon entropy $H(X)$.
- Verify lossless round-trip accuracy and edge cases through automated unit and integration tests.

## 4. Features

- **True Bit-Level Compression & Decompression**: Packs variable-length Huffman codes MSB-first into 8-bit bytes and tracks exact valid bit counts to handle final-byte padding safely.
- **Deterministic Tree Construction**: Breaks equal-frequency ties using a monotonic node creation sequence ID so generated trees and codes are reproducible across platforms.
- **Streaming File I/O**: Reads and writes files in 64 KB chunks so large inputs compress and decompress with minimal RAM usage.
- **Self-Contained Portable Archive Format**: Stores a 2069-byte little-endian header (`HUFF` magic, version, original size, 256-entry frequency table, valid bit count).
- **Strict Archive Validation**: Rejects truncated headers, mismatched magic signatures, unsupported versions, overflowing or inconsistent frequency totals, mismatched bit counts, and trailing garbage.
- **Full CLI Interface**: Supports `compress`, `decompress`, `codes`, `analyze`, `demo`, and `--help`, with safe overwrite protection (`--force` or interactive prompt).
- **Information-Theoretic Analytics**: Computes original size, unique symbols, total encoded bits, theoretical payload, actual archive size, header overhead, compression ratio, space savings, average code length, and Shannon entropy.

## 5. How Huffman Coding Works

Huffman coding assigns **shorter binary codewords to more frequent symbols** and **longer codewords to less frequent symbols**, while guaranteeing the **prefix-free property** (no codeword is a prefix of any other codeword). Because no codeword is a prefix of another, the compressed bitstream can be decoded unambiguously from left to right without delimiter characters.

### Compression Flowchart

```mermaid
flowchart TD
    A["Input File (Bytes)"] --> B["Frequency Analysis (256-entry table)"]
    B --> C["Create Leaf Nodes & Push to Min-Priority Queue"]
    C --> D{"Queue size > 1?"}
    D -- Yes --> E["Pop Two Lowest-Frequency Nodes"]
    E --> F["Create Internal Node (sum of frequencies)"]
    F --> G["Push Internal Node Back to Queue"]
    G --> D
    D -- No --> H["Remaining Node = Huffman Tree Root"]
    H --> I["Recursive Traversal (0 = Left, 1 = Right) -> Code Table"]
    I --> J["Write 2069-byte Binary Archive Header"]
    J --> K["BitWriter: Pack Variable-Length Bits into Bytes"]
    K --> L["Flush Final Padded Byte -> Output .huff Archive"]
```

### Decompression Flowchart

```mermaid
flowchart TD
    A["Input .huff Archive"] --> B["Read & Validate 2069-byte Header (Magic, Version, Sizes)"]
    B --> C{"Header & Payload Valid?"}
    C -- No --> D["Report Clear Error & Abort"]
    C -- Yes --> E["Reconstruct Huffman Tree from Frequency Table"]
    E --> F["Initialize BitReader with Valid Encoded Bit Count"]
    F --> G{"Decoded Bytes < Original Size?"}
    G -- Yes --> H["Read Bits & Traverse Tree (0 = Left, 1 = Right)"]
    H --> I{"Reached Leaf Node?"}
    I -- No --> H
    I -- Yes --> J["Emit Leaf Byte & Reset to Root"]
    J --> G
    G -- No --> K["Flush Output Stream -> Restored File"]
```

## 6. Algorithm Explanation

1. **Frequency Analysis**: Scan the input file as unsigned bytes (`0..255`) and count occurrences in `std::array<std::uint64_t, 256>`.
2. **Leaf Creation**: Create a `HuffmanNode` leaf for each byte with non-zero frequency and insert it into a min-priority queue.
3. **Greedy Tree Merging**: Repeatedly extract the two nodes with the smallest frequencies, merge them under a new internal `HuffmanNode` whose frequency is their sum, and reinsert the internal node until one root node remains.
4. **Code Generation**: Traverse the tree recursively, appending `'0'` on left edges and `'1'` on right edges. When only one unique symbol exists, assign it the 1-bit code `"0"`.
5. **Bit-Level Encoding**: Write the binary header, then re-stream the input file, mapping each byte to its bit string via `BitWriter`, which packs bits into bytes and pads the final byte cleanly.
6. **Decoding**: Read and validate the header, rebuild the exact same Huffman tree from the stored frequency table, and read `validEncodedBits` bits through `BitReader` until `originalSize` bytes are emitted.

For a deeper mathematical discussion, see [algorithm_explanation.md](docs/algorithm_explanation.md).

## 7. Data Structures Used

| Data Structure | Purpose | Why Chosen |
|---|---|---|
| `HuffmanNode` (Binary Tree Node) | Represents leaf symbols and internal merge nodes | Models hierarchical prefix decisions (`0` left, `1` right) with `std::unique_ptr` RAII ownership |
| `std::priority_queue` (Min-Heap) | Always selects the two smallest-frequency subtrees | Gives $O(\log k)$ extract-min and insert instead of $O(k)$ linear scans |
| `std::array<std::uint64_t, 256>` | Byte frequency table | Constant-time $O(1)$ indexing across all 256 possible byte values with fixed memory |
| `std::array<std::string, 256>` | Huffman code lookup table | Constant-time $O(1)$ symbol-to-code lookup during encoding |
| `std::vector<std::uint8_t>` / `char` | 64 KB streaming I/O buffers | Minimizes system calls while bounding RAM regardless of input file size |

## 8. Project Architecture

The codebase separates tree construction, bit-level stream packing, file management, statistics, and codec orchestration into independent modules:

- `HuffmanNode` / `HuffmanTree`: Tree representation, min-heap merging, and recursive code generation.
- `BitWriter` / `BitReader`: Bit-granularity packing and extraction over binary C++ streams.
- `FileManager`: Portable file existence checks, size inspection, same-path guards, and streaming byte comparison.
- `Statistics`: Computation and ASCII-table formatting of compression metrics and Shannon entropy.
- `HuffmanCodec`: End-to-end compression, archive serialization/validation, and decompression pipeline.
- `main.cpp`: Thin CLI dispatcher for user commands and overwrite confirmation.

Detailed class diagrams and module contracts are documented in [architecture.md](docs/architecture.md) and [code_walkthrough.md](docs/code_walkthrough.md).

## 9. Project Folder Structure

```text
DAA/
├── CMakeLists.txt
├── README.md
├── LICENSE
├── .gitignore
├── include/
│   ├── BitReader.hpp
│   ├── BitWriter.hpp
│   ├── FileManager.hpp
│   ├── HuffmanCodec.hpp
│   ├── HuffmanNode.hpp
│   ├── HuffmanTree.hpp
│   └── Statistics.hpp
├── src/
│   ├── BitReader.cpp
│   ├── BitWriter.cpp
│   ├── FileManager.cpp
│   ├── HuffmanCodec.cpp
│   ├── HuffmanTree.cpp
│   ├── Statistics.cpp
│   └── main.cpp
├── tests/
│   ├── test_compression.cpp
│   ├── test_decompression.cpp
│   ├── test_edge_cases.cpp
│   ├── test_huffman_tree.cpp
│   ├── test_main.cpp
│   └── test_statistics.cpp
├── examples/
│   ├── README.md
│   └── sample.txt
├── docs/
│   ├── algorithm_explanation.md
│   ├── architecture.md
│   ├── code_walkthrough.md
│   ├── complexity_analysis.md
│   ├── compression_analysis.md
│   ├── defense_questions.md
│   ├── project_report.md
│   └── screenshots/
├── output/
│   └── .gitkeep
└── scripts/
    ├── build.bat
    ├── run_demo.bat
    └── test.bat
```

## 10. Technologies Used

- **Language**: C++ (C++17 standard in `CMakeLists.txt`; compatible with GCC/MinGW, Clang, and MSVC)
- **Standard Library**: `<iostream>`, `<fstream>`, `<vector>`, `<queue>`, `<array>`, `<string>`, `<cstdint>`, `<memory>`, `<cmath>`, `<iomanip>`, `<sstream>`, `<stdexcept>`, `<algorithm>`, `<limits>`
- **Build System**: CMake (with fallback direct `g++` batch script for Windows MinGW environments without CMake)
- **Testing**: Custom automated C++ test suite integrated with CTest
- **Version Control**: Git / GitHub

## 11. System Requirements

- Operating System: Windows 10/11, Linux, or macOS
- C++ Compiler: GCC (`g++`), MinGW-w64 / TDM-GCC, Clang, or MSVC supporting C++14/C++17
- CMake 3.14+ (optional on Windows if using `scripts\build.bat` fallback with `g++`)
- Git 2.x

## 12. Installation Instructions

Clone the repository and navigate to the project directory:

```bash
git clone <your-repository-url>
cd DAA
```

## 13. Compilation Instructions

### Option A: Using CMake (Recommended for C++17 / CTest environments)

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

### Option B: Using Windows Batch Scripts (Works with CMake or MinGW `g++`)

```bat
scripts\build.bat
scripts\test.bat
```

In our verified Windows environment (`g++.exe (tdm64-1) 4.9.2`), `scripts\build.bat` compiled both `build\huffman.exe` and `build\huffman_tests.exe` cleanly with `-Wall -Wextra -Wpedantic` and zero warnings.

## 14. Usage Instructions

```text
huffman compress <input_file> <output_archive> [--force|-f]
huffman decompress <input_archive> <output_file> [--force|-f]
huffman codes <input_file>
huffman analyze <input_file>
huffman demo
huffman --help
```

- If the output file already exists during `compress` or `decompress`, the CLI prompts for confirmation `[y/N]` unless `--force` (`-f`) is supplied.
- Identical input and output paths are always rejected to prevent overwriting source data.

## 15. Command Examples

```bash
# Display help
./build/huffman --help

# Run built-in live demonstration
./build/huffman demo

# Inspect generated Huffman codes for a file
./build/huffman codes examples/sample.txt

# Analyze compression efficiency and Shannon entropy
./build/huffman analyze examples/sample.txt

# Compress a file into a binary .huff archive
./build/huffman compress examples/sample.txt output/sample.huff --force

# Decompress the archive back to original text
./build/huffman decompress output/sample.huff output/restored.txt --force
```

## 16. Sample Output

Actual output captured from running `.\build\huffman.exe demo`:

```text
=====================================================================
         HUFFMAN CODING FOR DATA COMPRESSION - LIVE DEMO
=====================================================================

[Part 1] Small Bit-Level Walkthrough
Original text (11 bytes): "AAAAABBBCCD"

Frequency & Generated Huffman Code Table:
+-----------------+------------+--------+------------------------------+
| Symbol          |  Frequency | Length | Huffman Code                 |
+-----------------+------------+--------+------------------------------+
| 'A'             |          5 |      1 | 0                            |
| 'B'             |          3 |      2 | 10                           |
| 'C'             |          2 |      3 | 111                          |
| 'D'             |          1 |      3 | 110                          |
+-----------------+------------+--------+------------------------------+

Encoded bit sequence (20 bits vs 88 uncompressed ASCII bits):
00000101010111111110

[Part 2] Realistic File Compression & Decompression Verification
Original text (241 bytes):
"Data structures and algorithms are fundamental to computer science. Huffman coding is a greedy algorithm used for lossless data compression. It assigns shorter binary codes to frequent characters and longer codes to less frequent characters."

Compression Statistics (including 2069-byte self-contained header):
+----------------------------------+---------------------------+
| Metric                           | Value                     |
+----------------------------------+---------------------------+
| Original Size (bytes)            |                       241 |
| Unique Symbols                   |                        25 |
| Total Encoded Bits               |                      1001 |
| Theoretical Payload Size         |              125.12 bytes |
| Actual Encoded Payload (bytes)   |                       126 |
| Archive Header Overhead (bytes)  |                      2069 |
| Actual Archive Size (bytes)      |                      2195 |
| Compression Ratio                |                0.1098 : 1 |
| Space Savings (%)                |                 -810.79 % |
| Average Code Length (bits/sym)   |                    4.1535 |
| Shannon Entropy (bits/sym)       |                    4.1166 |
+----------------------------------+---------------------------+

Decompressed text (241 bytes):
"Data structures and algorithms are fundamental to computer science. Huffman coding is a greedy algorithm used for lossless data compression. It assigns shorter binary codes to frequent characters and longer codes to less frequent characters."

Byte-for-byte verification (Original == Restored): PASSED (EXACT MATCH)
```

## 17. Compression Statistics

Measured results obtained by running `.\build\huffman.exe analyze` across different file sizes and data distributions:

| Test Input | Original Size | Unique Symbols | Encoded Payload | Archive Size (incl. 2069 B header) | Compression Ratio | Space Savings | Avg Code Length | Shannon Entropy |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `examples/sample.txt` (tiny prose) | 242 B | 26 | 127 B | 2,196 B | 0.1102 : 1 | -807.44 % | 4.1736 bits | 4.1383 bits |
| `src/HuffmanCodec.cpp` (C++ code) | 15,259 B | 84 | 9,093 B | 11,162 B | 1.3670 : 1 | 26.85 % | 4.7669 bits | 4.7491 bits |
| Repeated English prose (~10 KB) | 10,890 B | 26 | 5,682 B | 7,751 B | 1.4050 : 1 | 28.82 % | 4.1736 bits | 4.1383 bits |
| Repeated English prose (~100 KB) | 101,640 B | 26 | 53,025 B | 55,094 B | 1.8448 : 1 | 45.79 % | 4.1736 bits | 4.1383 bits |
| Uniform random binary (50 KB) | 50,000 B | 256 | 50,000 B | 52,069 B | 0.9603 : 1 | -4.14 % | 8.0000 bits | 7.9959 bits |

> **Key Insight**: Every `.huff` archive includes a fixed 2,069-byte header storing the 256-entry 64-bit frequency table. For tiny inputs (such as 242 bytes), header overhead exceeds payload savings, producing negative space savings. As file size grows, header overhead amortizes and overall space savings approach the theoretical payload reduction ($\approx 47.8\%$ on the sample prose). See [compression_analysis.md](docs/compression_analysis.md) for details.

## 18. Time Complexity

Let $n$ be the number of input bytes, $k \le 256$ be the number of unique byte symbols, $L$ be the maximum Huffman code length, and $B$ be the total number of encoded bits:

- **Frequency Analysis**: $O(n)$
- **Priority Queue & Tree Construction**: $O(k \log k)$ (with $k \le 256$, this is effectively constant relative to large $n$)
- **Code Generation**: $O(k)$
- **Compression (Encoding)**: $O(n \cdot L)$ in general, or $O(n)$ for a fixed 256-byte alphabet since $L \le 255$
- **Decompression (Decoding)**: $O(B + n)$

Full derivations appear in [complexity_analysis.md](docs/complexity_analysis.md).

## 19. Space Complexity

- **Huffman Tree & Code Table (Auxiliary Space)**: $O(k)$ where $k \le 256$ (at most $2k - 1 \le 511$ nodes).
- **Streaming I/O Buffers**: $O(1)$ fixed 64 KB buffers.
- **Total Memory Usage**: $O(k)$ auxiliary space plus constant I/O buffers, independent of file size $n$.

## 20. Advantages

- **Lossless Accuracy**: Byte-for-byte identical reconstruction for all text and binary files.
- **Optimal Symbol-by-Symbol Prefix Code**: Achieves the minimum expected codeword length among all prefix-free byte-level codes, staying within $[H(X), H(X) + 1)$ bits per symbol.
- **Simple, Fast Decoding**: Tree traversal decodes each bit in $O(1)$ time without backtracking.

## 21. Limitations

- **Header Overhead on Small Files**: Storing a 2,069-byte frequency table makes small archives larger than the original file.
- **Static Two-Pass Model**: Requires reading the input file twice during compression (once for frequencies, once for encoding).
- **Byte-Level Granularity**: Cannot assign fractional bits per symbol (unlike Arithmetic Coding) or exploit multi-byte repeated phrases (unlike LZ77/LZ78/DEFLATE).
- **High-Entropy Data**: Uniformly distributed or already compressed files (ZIP, JPEG, random bytes) cannot be compressed further.

## 22. Testing

All 5 automated test suites in `tests/` were compiled and executed via `build\huffman_tests.exe`, covering:
- Empty files, single-character inputs, repeated characters, skewed frequencies, and equal frequencies.
- Bit-level packing (`BitWriter`) and bit-count-bounded reading (`BitReader`).
- Spaces, tabs, CRLF/LF newlines, UTF-8 multi-byte sequences, all 256 byte values (`0x00..0xFF`), and ~300 KB large files.
- Corrupted magic signatures, unsupported versions, inconsistent original sizes, invalid bit counts, truncated headers, truncated payloads, trailing bytes, missing files, and same-path protection.
- Statistics and Shannon entropy formulas, including safe zero-division handling.

**Observed Result**: `ALL TEST SUITES PASSED (0 failures)` across all 5 suites.

## 23. Future Improvements

- **Compact Sparse Headers**: Store only non-zero `(symbol, frequency)` pairs or canonical Huffman code lengths to shrink header overhead from 2,069 bytes down to tens of bytes.
- **Canonical Huffman Coding**: Reconstruct codes strictly from symbol bit lengths for faster table-based decoding and smaller headers.
- **Hybrid LZ77 + Huffman (DEFLATE-style)**: Combine dictionary phrase matching with Huffman entropy coding for higher compression on repetitive text.
- **Multi-File / Directory Archiving**: Bundle directory trees and metadata inside a single archive.

## 24. Team Contributions

> *Note for academic submission: Fill in your group member details (maximum 5 members) and actual Git commit contributions below.*

| Member Name | Student ID | Role / Module Owned | GitHub Username |
|---|---|---|---|
| *[Student 1]* | *[ID]* | *HuffmanNode & HuffmanTree* | *[@handle]* |
| *[Student 2]* | *[ID]* | *BitWriter, BitReader & Archive Format* | *[@handle]* |
| *[Student 3]* | *[ID]* | *HuffmanCodec & FileManager* | *[@handle]* |
| *[Student 4]* | *[ID]* | *Statistics & CLI Interface* | *[@handle]* |
| *[Student 5]* | *[ID]* | *Automated Tests & Documentation* | *[@handle]* |

## 25. Author Information

- **Course**: Data Structures and Algorithms (DAA)
- **Project**: Huffman Coding for Data Compression (C++17)
- **License**: [MIT License](LICENSE)
- **Additional Documentation**:
  - [Academic Project Report](docs/project_report.md)
  - [Algorithm Explanation](docs/algorithm_explanation.md)
  - [Complexity Analysis](docs/complexity_analysis.md)
  - [Compression Analysis](docs/compression_analysis.md)
  - [System Architecture](docs/architecture.md)
  - [Code Walkthrough](docs/code_walkthrough.md)
  - [Defense Questions & Answers](docs/defense_questions.md)
