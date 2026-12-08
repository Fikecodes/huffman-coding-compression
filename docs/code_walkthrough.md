# Code Walkthrough

This walkthrough explains every header, source file, class, and key function in the project and traces how data flows through the system during compression and decompression.

---

## 1. Header & Source File Map

| Header | Implementation | Responsibility |
|---|---|---|
| `include/HuffmanNode.hpp` | Header-only struct | Binary tree node with RAII child ownership (`std::unique_ptr`) |
| `include/HuffmanTree.hpp` | `src/HuffmanTree.cpp` | Min-heap tree construction and recursive code generation |
| `include/BitWriter.hpp` | `src/BitWriter.cpp` | MSB-first bit-to-byte packing onto binary `std::ostream` |
| `include/BitReader.hpp` | `src/BitReader.cpp` | MSB-first bit extraction bounded by `totalValidBits_` |
| `include/Statistics.hpp` | `src/Statistics.cpp` | Compression efficiency metrics, Shannon entropy, and ASCII table formatting |
| `include/FileManager.hpp` | `src/FileManager.cpp` | File existence, size inspection, same-path detection, and byte comparison |
| `include/HuffmanCodec.hpp` | `src/HuffmanCodec.cpp` | End-to-end compression, `.huff` serialization/validation, and decompression |
| *(CLI Entry Point)* | `src/main.cpp` | Argument parsing, overwrite confirmation, and command dispatch |

---

## 2. Module-by-Module Explanation

### 2.1 `HuffmanNode` (`include/HuffmanNode.hpp`)
- **Fields**:
  - `std::uint8_t byte`: Symbol byte value (`0..255`), meaningful only when `isLeaf()` is true.
  - `std::uint64_t frequency`: Occurrence count (leaf) or combined subtree frequency (internal).
  - `std::uint64_t order`: Monotonic creation ID used to break frequency ties deterministically.
  - `std::unique_ptr<HuffmanNode> left, right`: Owning smart pointers to children.
- **Methods**:
  - `isLeaf()` returns `left == nullptr && right == nullptr`.
  - `isInternal()` returns `!isLeaf()`.

### 2.2 `HuffmanTree` (`include/HuffmanTree.hpp`, `src/HuffmanTree.cpp`)
- **`NodePointerComparator`**: Orders raw `HuffmanNode*` inside `std::priority_queue` so the smallest `frequency` sits at `top()`. Ties break by smaller `order`.
- **`build(const FrequencyTable& frequencies)`**:
  1. Clears previous tree/codes (`clear()`).
  2. Creates leaf nodes for every byte `0..255` with `frequencies[i] > 0`, placing `std::unique_ptr<HuffmanNode>` into `ownershipPool` (indexed by `order`) and pushing raw non-owning pointers into `minHeap`.
  3. If `minHeap` is empty (0-byte file), returns cleanly with `root_ == nullptr`.
  4. Loops `while (minHeap.size() > 1)`: pops the two minimum nodes, checks `uint64_t` addition for overflow, moves child `unique_ptr`s out of `ownershipPool` into a new internal node, and pushes the internal node back into `minHeap`.
  5. Moves the final node into `root_`.
  6. If `root_->isLeaf()` (single unique byte), sets `codeTable_[root_->byte] = "0"`. Otherwise calls `generateCodesRecursive(root_.get(), "")`.
- **`generateCodesRecursive(node, prefix)`**: Appends `"0"` going left and `"1"` going right; assigns `codeTable_[node->byte] = prefix` at leaves.

### 2.3 `BitWriter` (`include/BitWriter.hpp`, `src/BitWriter.cpp`)
- **`writeBit(int bit)`**: Validates `bit` is `0` or `1`. Sets bit `(7 - bitCount_)` in `buffer_` when `bit == 1`. Increments `bitCount_` and `totalBitsWritten_`. When `bitCount_ == 8`, calls `flushBufferByte()`.
- **`writeBits(const std::string& bits)`**: Iterates over `'0'`/`'1'` characters and calls `writeBit`.
- **`flush()`**: If `bitCount_ > 0`, calls `flushBufferByte()` (the unused lower bits of `buffer_` remain `0`, providing consistent zero-padding) and flushes `out_`.

### 2.4 `BitReader` (`include/BitReader.hpp`, `src/BitReader.cpp`)
- **`hasNextBit()`**: Returns `bitsRead_ < totalValidBits_`.
- **`readBit()`**:
  1. Throws if `bitsRead_ >= totalValidBits_`.
  2. When `bitIndex_ == 8`, reads one byte from `in_` into `currentByte_` and resets `bitIndex_ = 0`.
  3. Extracts `(currentByte_ >> (7 - bitIndex_)) & 1`, increments `bitIndex_` and `bitsRead_`, and returns the bit.

### 2.5 `Statistics` (`include/Statistics.hpp`, `src/Statistics.cpp`)
- **`compute(frequencies, codeTable, headerSizeBytes)`**: Accumulates `originalSize`, `uniqueSymbols`, and `totalEncodedBits` with overflow checks; computes `theoreticalCompressedSize` (`totalEncodedBits / 8.0`), `encodedPayloadSize` (`(totalEncodedBits + 7) / 8`), `actualCompressedSize`, `compressionRatio`, `spaceSavingsPercent`, `averageCodeLength`, and `shannonEntropy` via `-sum(p * std::log2(p))`. Handles `originalSize == 0` without dividing by zero.
- **`formatReport` / `printReport`**: Renders an aligned ASCII table.

### 2.6 `FileManager` (`include/FileManager.hpp`, `src/FileManager.cpp`)
- **`fileExists` / `getFileSize`**: Uses `_stat64` on Windows and `stat` on POSIX to inspect regular files accurately even beyond 4 GB.
- **`pathsReferToSameFile`**: Resolves canonical paths (`_fullpath` case-insensitively on Windows; `realpath` on POSIX) so users cannot accidentally overwrite an input file with its own output.
- **`filesAreIdentical`**: Compares file sizes, then streams 64 KB chunks with `std::equal` to verify byte-for-byte equality.

### 2.7 `HuffmanCodec` (`include/HuffmanCodec.hpp`, `src/HuffmanCodec.cpp`)
- **`compress(inputPath, outputPath, overwrite)`**:
  1. Validates paths (`validateInputOutputPaths`).
  2. Pass 1: `calculateFrequencies(inputPath)` streams 64 KB blocks.
  3. Builds `tree_` and computes `CompressionStats`.
  4. Opens `outputPath` in `std::ios::binary | std::ios::trunc` and calls `writeHeader` (magic `"HUFF"`, version `1`, `originalSize`, 256 frequencies, `totalEncodedBits`, all multi-byte integers written little-endian via `writeUint64LE`).
  5. Pass 2: Re-streams `inputPath` in 64 KB blocks and writes each byte's code via `BitWriter`, then calls `bitWriter.flush()`.
- **`decompress(inputPath, outputPath, overwrite)`**:
  1. Validates paths and records `archiveSize`.
  2. Reads and verifies `"HUFF"`, header length (`>= 2069`), version (`1`), `originalSize`, frequency sum (`== originalSize`), and `validEncodedBits` (`== expectedBits` from rebuilt tree).
  3. Verifies `archiveSize == 2069 + (validEncodedBits + 7) / 8`.
  4. Handles `originalSize == 0`, single-symbol trees (`root->isLeaf()`), and multi-symbol trees (`while (current->isInternal())` driven by `BitReader`), buffering decoded bytes in 64 KB chunks.

### 2.8 CLI (`src/main.cpp`)
- Dispatches `compress`, `decompress`, `codes`, `analyze`, `demo`, and `--help`.
- Handles overwrite safety via `resolveOverwritePermission`: rejects identical paths and prompts `[y/N]` if output already exists unless `--force` (`-f`) is specified.
- `runDemoCommand()` demonstrates `"AAAAABBBCCD"` bit-level encoding and runs a real file-based compression, decompression, and `filesAreIdentical` verification on the realistic paragraph.

---

## 3. Automated Test Modules (`tests/`)

- `test_main.cpp`: Calls all 5 suite entry points and summarizes failures.
- `test_huffman_tree.cpp`: Verifies empty input, single symbol `"0"`, skewed frequencies, repeated characters, equal-frequency determinism, and prefix-free property.
- `test_compression.cpp`: Unit tests `BitWriter`/`BitReader` exact bit patterns (`0xB5`, `0xA0`) plus round-trips for repeated chars, whitespace/UTF-8, and ~300 KB large inputs.
- `test_decompression.cpp`: Verifies `.huff` header bytes, all 256 byte values (`0x00..0xFF`), and equal-frequency round-trips.
- `test_edge_cases.cpp`: Verifies empty file, single char, missing file, same-path guard, bad magic, bad version, corrupted size, corrupted bit count, truncated header, truncated payload, and trailing garbage bytes.
- `test_statistics.cpp`: Verifies exact bit counts, theoretical vs actual archive sizes, compression ratio, negative space savings, average code length, Shannon entropy, and empty-file zero-division safety.
