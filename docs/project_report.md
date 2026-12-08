# Academic Project Report: Huffman Coding for Data Compression

**Course:** Data Structures and Algorithms (DAA)  
**Project Title:** Huffman Coding for Data Compression  
**Language & Standard:** C++ (C++17)  

---

## Chapter 1: Introduction

### 1.1 Background of Data Compression
Modern computing systems generate, transmit, and store vast volumes of textual and binary data daily. Uncompressed text formats such as ASCII and UTF-8 encode characters using fixed byte widths (8 bits per byte), leaving substantial statistical redundancy whenever certain characters (such as spaces, vowels, or syntax tokens) occur far more often than others. Data compression reduces the number of bits required to represent information, lowering storage costs and speeding up network transmission.

### 1.2 Definition of Lossless Compression
**Lossless compression** refers to any encoding technique that reduces data size while guaranteeing exact, bit-for-bit reconstruction of the original input upon decompression. Unlike lossy compression (used in audio, image, and video codecs), lossless compression is mandatory for source code, plain text documents, configuration files, executables, and binary archives where altering a single bit corrupts the data.

### 1.3 Problem Statement
Fixed-length 8-bit encoding treats rare and frequent bytes identically, wasting bits on high-frequency symbols. The problem addressed by this project is to design, implement, and evaluate a standalone, lossless, bit-level compression system in C++ using **Huffman coding** that handles arbitrary byte streams (ASCII, whitespace, UTF-8, and binary data), persists self-contained archives safely, verifies exact reconstruction, and reports accurate compression and information-theoretic metrics.

### 1.4 Objectives
- **General Objective:** Build a modular, well-documented, and thoroughly tested C++17 implementation of Huffman coding for lossless data compression and decompression.
- **Specific Objectives:**
  1. Count exact byte frequencies across arbitrary files using streaming I/O.
  2. Construct a deterministic Huffman binary tree using a custom min-priority queue.
  3. Generate prefix-free variable-length binary codes via recursive tree traversal.
  4. Implement genuine bit-level packing (`BitWriter`) and bit-bounded unpacking (`BitReader`).
  5. Design a portable, little-endian `.huff` archive format with comprehensive corruption checks.
  6. Measure compression ratio, space savings, average code length, header overhead, and Shannon entropy.
  7. Validate correctness, edge cases, and error handling through automated unit and integration tests.

### 1.5 Scope and Significance
The project operates on arbitrary 8-bit byte streams (`0x00`–`0xFF`), making it compatible with plain text, source code, UTF-8 encoded text, and binary files. Academically, it demonstrates how greedy algorithms, binary trees, priority queues, bitwise manipulation, and Shannon information theory work together in a practical software system.

---

## Chapter 2: Theoretical Background

### 2.1 Data Compression and Prefix Codes
Variable-length coding assigns shorter bitstrings to frequent symbols and longer bitstrings to rare ones. To decode a continuous stream of concatenated codewords without separator bits, the code must satisfy the **prefix-free property**: no codeword is a prefix of any other codeword. Any binary tree where symbols are stored exclusively at **leaf nodes** (and edge labels are `0` for left, `1` for right) naturally defines a prefix-free code because no root-to-leaf path passes through another leaf.

### 2.2 Greedy Algorithms and Huffman Coding
A greedy algorithm builds a global solution step by step by selecting the locally optimal choice at each stage. Introduced by David A. Huffman (1952), Huffman coding constructs a prefix-free binary tree bottom-up:
1. Place every symbol with non-zero frequency as a leaf node in a min-priority queue.
2. Repeatedly extract the two nodes with the smallest frequencies, merge them into a new internal node with frequency $f_1 + f_2$, and reinsert the internal node.
3. Stop when one root node remains.

By always merging the two least-frequent subtrees first, rare symbols are pushed deepest in the tree (longest codes) while frequent symbols stay closest to the root (shortest codes), minimizing the weighted external path length $\sum_{i} f_i \cdot \ell_i$.

### 2.3 Priority Queues
Selecting the minimum-frequency pair at each of the $k - 1$ merge steps using linear search would require $O(k^2)$ time. A binary min-heap (`std::priority_queue` with a custom min-comparator) maintains the minimum element at the root and supports both extraction and insertion in $O(\log k)$ time.

### 2.4 Character Frequency and Shannon Entropy
Given $n$ input bytes and symbol counts $f(x)$, the empirical probability of byte $x$ is $p(x) = f(x) / n$. **Shannon Entropy** $H(X)$ defines the theoretical lower bound (in bits per symbol) for lossless encoding under a memoryless symbol model:

$$H(X) = -\sum_{x:\, p(x) > 0} p(x) \log_2 p(x)$$

Huffman coding is provably optimal among symbol-by-symbol prefix codes, achieving an average code length $\bar{L}$ bounded by:

$$H(X) \le \bar{L} < H(X) + 1$$

---

## Chapter 3: System Analysis and Design

### 3.1 Functional and Non-Functional Requirements
- **Functional Requirements:** Compress any file to `.huff`, decompress `.huff` back to the exact original file, display symbol frequency and Huffman code tables (`codes`), analyze compression/entropy metrics (`analyze`), run an interactive end-to-end demonstration (`demo`), and reject corrupted or conflicting paths.
- **Non-Functional Requirements:** C++17 standard compliance, zero third-party Huffman dependencies, RAII smart-pointer memory safety (`std::unique_ptr`), deterministic cross-platform behavior (little-endian archive headers and tie-breaking), and bounded memory consumption via 64 KB streaming buffers.

### 3.2 System Architecture and UML Class Diagram
The implementation separates responsibilities across seven cohesive headers and modules: `HuffmanNode`, `HuffmanTree`, `BitWriter`, `BitReader`, `FileManager`, `Statistics`, `HuffmanCodec`, and `main.cpp`.

```mermaid
classDiagram
    class HuffmanNode {
        +uint8_t byte
        +uint64_t frequency
        +uint64_t order
        +unique_ptr~HuffmanNode~ left
        +unique_ptr~HuffmanNode~ right
        +isLeaf() bool
        +isInternal() bool
    }

    class HuffmanTree {
        -unique_ptr~HuffmanNode~ root_
        -CodeTable codeTable_
        +build(frequencies) void
        +getCode(byte) string
        +getRoot() HuffmanNode*
    }

    class BitWriter {
        -uint8_t buffer_
        -int bitCount_
        -uint64_t totalBitsWritten_
        +writeBit(bit) void
        +writeBits(bits) void
        +flush() void
    }

    class BitReader {
        -uint64_t totalValidBits_
        -uint64_t bitsRead_
        +hasNextBit() bool
        +readBit() int
    }

    class HuffmanCodec {
        -HuffmanTree tree_
        +compress(in, out, overwrite) CompressionStats
        +decompress(in, out, overwrite) CompressionStats
        +analyzeFile(in) AnalysisResult
    }

    class Statistics {
        +compute(frequencies, codeTable, headerSizeBytes)$ CompressionStats
        +printReport(os, stats)$ void
    }

    class FileManager {
        +fileExists(path)$ bool
        +getFileSize(path)$ uint64_t
        +filesAreIdentical(a, b)$ bool
    }

    HuffmanTree *-- HuffmanNode
    HuffmanCodec *-- HuffmanTree
    HuffmanCodec ..> BitWriter
    HuffmanCodec ..> BitReader
    HuffmanCodec ..> Statistics
    HuffmanCodec ..> FileManager
```

### 3.3 Compression and Decompression Flowcharts

```mermaid
flowchart LR
    A["Input File"] --> B["Pass 1: Frequency Count"]
    B --> C["Build Huffman Tree"]
    C --> D["Generate 256-Entry Code Table"]
    D --> E["Write 2069-Byte Header"]
    E --> F["Pass 2: BitWriter MSB Packing"]
    F --> G[".huff Archive"]
```

```mermaid
flowchart LR
    A[".huff Archive"] --> B["Validate Magic, Version & Sizes"]
    B --> C["Rebuild Tree from Header Frequencies"]
    C --> D["BitReader: Traverse Left (0) / Right (1)"]
    D --> E["Emit Original Bytes (64 KB Buffer)"]
    E --> F["Restored File"]
```

### 3.4 Binary Archive Format Design
The custom `.huff` format uses a **2,069-byte** fixed little-endian header:

| Field | Size (bytes) | Description |
|---|---:|---|
| Magic Signature | 4 | `'H'`, `'U'`, `'F'`, `'F'` |
| Format Version | 1 | `1` |
| Original File Size | 8 | Little-endian `uint64_t` byte count |
| Frequency Table | 2,048 | 256 × little-endian `uint64_t` symbol counts |
| Valid Encoded Bit Count | 8 | Little-endian `uint64_t` meaningful bit length |
| Encoded Payload | $\lceil B / 8 \rceil$ | MSB-first packed Huffman bits |

---

## Chapter 4: Implementation

### 4.1 Deterministic Priority Queue and Tree Construction
To guarantee reproducible trees across compilers when symbol frequencies tie, `HuffmanNode` stores a monotonic creation `order` ID and `NodePointerComparator` breaks equal-frequency ties by `order`. Ownership of all nodes stays inside `std::unique_ptr` instances (`ownershipPool` during building, then `root_`).

Excerpt from `src/HuffmanTree.cpp`:
```cpp
while (minHeap.size() > 1) {
    HuffmanNode* leftRaw = minHeap.top();
    minHeap.pop();
    HuffmanNode* rightRaw = minHeap.top();
    minHeap.pop();

    if (leftRaw->frequency > std::numeric_limits<std::uint64_t>::max() - rightRaw->frequency) {
        throw std::overflow_error("Error: Combined node frequency exceeds 64-bit integer limit.");
    }

    const std::uint64_t combinedFreq = leftRaw->frequency + rightRaw->frequency;
    std::unique_ptr<HuffmanNode> leftChild = std::move(ownershipPool[leftRaw->order]);
    std::unique_ptr<HuffmanNode> rightChild = std::move(ownershipPool[rightRaw->order]);

    std::unique_ptr<HuffmanNode> internalNode(
        new HuffmanNode(std::move(leftChild), std::move(rightChild), combinedFreq, nextOrder));
    minHeap.push(internalNode.get());
    ownershipPool.push_back(std::move(internalNode));
    ++nextOrder;
}
```

### 4.2 Single-Symbol and Empty-Input Handling
- **Empty Input:** `minHeap.empty()` returns immediately with `root_ == nullptr`, producing a 2,069-byte header with `originalSize = 0` and `validEncodedBits = 0`.
- **Single Unique Symbol:** When `root_->isLeaf()` is true, `codeTable_[root_->byte]` is explicitly set to `"0"` so each byte consumes 1 valid bit instead of an ambiguous 0-bit code.

### 4.3 Bit-Level Packing and Extraction
`BitWriter::writeBit` packs bits MSB-first into an 8-bit `buffer_` and flushes complete bytes in binary mode; `flush()` emits any remaining partial byte zero-padded. Correspondingly, `BitReader::readBit` extracts bits MSB-first and throws if `bitsRead_ >= totalValidBits_` or if the stream ends prematurely.

Excerpt from `src/BitWriter.cpp`:
```cpp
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
```

### 4.4 Archive Validation and UTF-8 Support
Operating strictly on raw `std::uint8_t` bytes allows spaces, tabs, newlines, punctuation, binary files, and multi-byte UTF-8 text to be compressed seamlessly without Unicode decoding overhead. During decompression, `HuffmanCodec::decompress` validates the `"HUFF"` magic signature, version `1`, `uint64_t` overflow safety, `frequencySum == originalSize`, `validEncodedBits == expectedBits`, and exact archive byte length before decoding.

---

## Chapter 5: Testing and Results

### 5.1 Automated Test Suite Execution
All five automated test suites in `tests/` were compiled with `g++.exe (tdm64-1) 4.9.2` (`-Wall -Wextra -Wpedantic`, zero warnings) and executed via `build\huffman_tests.exe`:

| Test Suite | Key Cases Verified | Outcome |
|---|---|---|
| `test_huffman_tree.cpp` | Empty tree, single symbol `"0"`, `AAABBC`, `AAAAABBBBBCCCCCC`, equal-frequency determinism, prefix-free invariant | **Passed** |
| `test_compression.cpp` | `BitWriter` (`0xB5`, `0xA0`), `BitReader`, whitespace/UTF-8 round-trip, ~300 KB large file compression | **Passed** |
| `test_decompression.cpp` | Magic/version header verification, `AAAAABBBCCD`, all 256 byte values (`0x00..0xFF`), equal-frequency round-trip | **Passed** |
| `test_edge_cases.cpp` | Empty file, single-char file, bad magic, unsupported version, corrupted size/bit count, truncated header/payload, trailing bytes, missing/same path | **Passed** |
| `test_statistics.cpp` | Exact bit count (`20` bits for `AAAAABBBCCD`), header overhead (`2069` B), ratio, negative savings, entropy bound, empty-file zero-division safety | **Passed** |

**Overall Test Summary:** `ALL TEST SUITES PASSED (0 failures)` across 61 individual assertion checks.

### 5.2 Empirical Compression Measurements
Measured directly using `build\huffman.exe analyze` and verified round-trip decompression (`fc.exe /B` reported `no differences encountered` on `examples/sample.txt`):

| Input | Original (B) | Unique Symbols | Encoded Bits | Payload (B) | Archive Size (B) | Ratio | Savings (%) | Avg Len | Entropy |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `examples/sample.txt` | 242 | 26 | 1,010 | 127 | 2,196 | 0.1102 : 1 | -807.44 % | 4.1736 | 4.1383 |
| `src/HuffmanCodec.cpp` | 15,259 | 84 | 72,738 | 9,093 | 11,162 | 1.3670 : 1 | 26.85 % | 4.7669 | 4.7491 |
| Repeated prose (~10 KB) | 10,890 | 26 | 45,450 | 5,682 | 7,751 | 1.4050 : 1 | 28.82 % | 4.1736 | 4.1383 |
| Repeated prose (~100 KB) | 101,640 | 26 | 424,200 | 53,025 | 55,094 | 1.8448 : 1 | 45.79 % | 4.1736 | 4.1383 |
| Uniform random (50 KB) | 50,000 | 256 | 400,000 | 50,000 | 52,069 | 0.9603 : 1 | -4.14 % | 8.0000 | 7.9959 |

### 5.3 Discussion of Results
1. On structured text (`examples/sample.txt` and `src/HuffmanCodec.cpp`), average code length stays within **0.018–0.035 bits/symbol** of Shannon entropy.
2. For tiny files (242 bytes), the 2,069-byte fixed header outweighs the 115-byte payload reduction, yielding negative savings (-807.44%). Once input sizes exceed ~4.3 KB on prose, header overhead amortizes and overall space savings reach **28.82%** at 10 KB and **45.79%** at 100 KB.
3. On uniform random data (`H = 7.9959` bits/symbol), every byte receives an 8-bit codeword, confirming Shannon's source coding limit.

---

## Chapter 6: Complexity Analysis

Let $n$ be the number of input bytes, $k \le 256$ be the number of unique byte symbols, $L \le 255$ be the maximum code length, and $B$ be the total encoded bit count:

- **Frequency Calculation:** $O(n)$ — single streaming pass incrementing a 256-entry array.
- **Priority Queue Insertion:** $O(k \log k)$ — inserting $k$ leaf pointers individually.
- **Huffman Tree Construction:** $O(k \log k)$ — $k - 1$ merge iterations, each performing 2 heap pops and 1 heap push.
- **Code Generation:** $O(k)$ tree node visits across at most $2k - 1 \le 511$ nodes.
- **Compression:** $O(n \cdot L)$ in general, simplifying to $O(n)$ for a fixed 256-byte alphabet.
- **Decompression:** $O(k \log k + B + n)$ — rebuilding the tree once plus $O(1)$ bit-by-bit pointer traversal across $B$ bits producing $n$ output bytes.
- **Space Complexity:** $O(k)$ auxiliary space for the tree and code table plus $O(1)$ fixed 64 KB streaming I/O buffers.

---

## Chapter 7: Conclusion and Recommendations

### 7.1 Summary of Achievements
This project delivered a complete, modular, bit-level C++ Huffman compression and decompression system (`huffman` CLI and `huffman_tests` suite). Every algorithmic stage—from deterministic min-heap tree construction to MSB-first bit packing, endian-safe `.huff` archive validation, and Shannon entropy reporting—was implemented manually and verified with zero warnings and 100% passing tests.

### 7.2 Limitations and Future Improvements
1. **Compact Header Representation:** Storing only non-zero `(symbol, code_length)` pairs using canonical Huffman coding would reduce header overhead from 2,069 bytes to under ~270 bytes, making small files compress positively.
2. **Dictionary Preprocessing:** Combining LZ77 sliding-window phrase matching with Huffman entropy coding (as in DEFLATE) would compress repeated words and phrases beyond the single-byte entropy limit.
3. **Single-Pass Streaming:** Adaptive Huffman coding could eliminate the initial frequency-counting pass for live network streams.
