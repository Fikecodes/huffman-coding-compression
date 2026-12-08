# System Architecture

## 1. Architectural Design

The system uses a layered, modular C++17 architecture with strict separation of concerns:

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
        -size_t uniqueSymbols_
        -uint64_t totalFrequency_
        +build(frequencies) void
        +clear() void
        +isEmpty() bool
        +getCode(byte) string
        +getCodeTable() CodeTable
        +getRoot() HuffmanNode*
    }

    class BitWriter {
        -ostream& out_
        -uint8_t buffer_
        -int bitCount_
        -uint64_t totalBitsWritten_
        +writeBit(bit) void
        +writeBits(bits) void
        +flush() void
    }

    class BitReader {
        -istream& in_
        -uint64_t totalValidBits_
        -uint64_t bitsRead_
        -uint8_t currentByte_
        -int bitIndex_
        +hasNextBit() bool
        +readBit() int
    }

    class Statistics {
        +compute(frequencies, codeTable, headerSizeBytes)$ CompressionStats
        +printReport(os, stats)$ void
        +formatReport(stats)$ string
    }

    class FileManager {
        +fileExists(path)$ bool
        +getFileSize(path)$ uint64_t
        +pathsReferToSameFile(a, b)$ bool
        +readAllBytes(path)$ vector~uint8_t~
        +writeAllBytes(path, data)$ void
        +filesAreIdentical(a, b)$ bool
    }

    class HuffmanCodec {
        -HuffmanTree tree_
        -CompressionStats lastStats_
        +compress(in, out, overwrite) CompressionStats
        +decompress(in, out, overwrite) CompressionStats
        +analyzeFile(in) AnalysisResult
        +analyzeBuffer(data) AnalysisResult
        +calculateFrequencies(in)$ FrequencyTable
    }

    HuffmanTree *-- HuffmanNode : owns via unique_ptr
    HuffmanCodec *-- HuffmanTree : owns
    HuffmanCodec ..> BitWriter : encodes bits
    HuffmanCodec ..> BitReader : decodes bits
    HuffmanCodec ..> Statistics : computes metrics
    HuffmanCodec ..> FileManager : validates & compares files
```

---

## 2. Custom Binary `.huff` Archive Format

Every compressed archive uses a fixed **2,069-byte little-endian header** followed immediately by the packed variable-length bit payload:

| Offset | Field | Size (bytes) | Endianness / Encoding | Description |
|---|---|---:|---|---|
| `0x0000` | Magic Signature | 4 | ASCII (`'H','U','F','F'`) | Identifies valid Huffman archives |
| `0x0004` | Format Version | 1 | Unsigned 8-bit (`1`) | Enables forward version checking |
| `0x0005` | Original File Size | 8 | Little-endian `uint64_t` | Exact expected byte count on decode |
| `0x000D` | Frequency Table | 2,048 (`256 × 8`) | Little-endian `uint64_t[256]` | Byte frequencies (`0..255`) for deterministic tree rebuild |
| `0x080D` | Valid Encoded Bit Count | 8 | Little-endian `uint64_t` | Exact number of meaningful bits in payload |
| `0x0815` | Encoded Bit Payload | $\lceil B / 8 \rceil$ | MSB-first bit stream | Packed Huffman codes; final byte zero-padded |

---

## 3. Validation & Error-Handling Guarantees

Before decoding begins, `HuffmanCodec::decompress` verifies:
1. Input and output paths exist and do not alias the same file.
2. First 4 bytes equal `"HUFF"`.
3. Archive file size is at least `2069` bytes.
4. Format version equals `1`.
5. Sum of the 256 frequencies does not overflow `uint64_t` and equals `originalSize`.
6. Reconstructed tree's expected encoded bits equal `validEncodedBits`.
7. Actual archive byte size equals `2069 + (validEncodedBits + 7) / 8` (rejecting both truncated payloads and unexpected trailing bytes).

All multi-byte integers are serialized and deserialized byte-by-byte in explicit little-endian order (`writeUint64LE` / `readUint64LE`), ensuring archives created on one CPU architecture decode identically on another.
