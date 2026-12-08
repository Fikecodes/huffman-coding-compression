# Algorithm Explanation: Huffman Coding

## 1. Overview

Huffman coding, introduced by David A. Huffman in 1952, is a classic **greedy algorithm** that constructs an optimal **prefix-free variable-length binary code** for a given set of symbol frequencies. Unlike fixed-length encodings (such as 8-bit ASCII), where every byte occupies 8 bits regardless of frequency, Huffman coding assigns shorter bit sequences to frequent bytes and longer sequences to rare bytes.

## 2. Why Prefix-Free Codes Matter

A **prefix code** (more accurately, a *prefix-free code*) ensures that no valid codeword is a prefix of any other valid codeword.

For example, suppose:
- `'A'` = `0`
- `'B'` = `10`
- `'C'` = `111`
- `'D'` = `110`

Given the compressed bitstream `00000101010111111110`, a decoder reads one bit at a time from left to right:
- `0` -> `'A'` (leaf reached immediately; no ambiguity with `10`, `111`, or `110`)
- `10` -> `'B'`
- `111` -> `'C'`
- `110` -> `'D'`

Because symbols reside **exclusively at leaf nodes** of the Huffman binary tree, no path to one leaf can ever pass through another leaf. Hence, no separator bits are needed between codewords.

## 3. Step-by-Step Algorithm

### Step 1: Frequency Analysis
Every input file is read as raw unsigned bytes (`std::uint8_t`, range `0..255`). Treating UTF-8 and text as raw bytes makes the algorithm encoding-agnostic—Spaces, tabs, newlines, ASCII punctuation, multi-byte UTF-8 characters, and arbitrary binary payloads are all handled uniformly without needing a separate Unicode parser.

### Step 2: Min-Priority Queue Initialization
For every byte value with frequency $f > 0$, a leaf `HuffmanNode` is created and inserted into a min-priority queue (`std::priority_queue` with `NodePointerComparator`).

- **Why a min-priority queue?** Each merge step requires the two *least frequent* available subtrees so they are pushed deeper into the tree (receiving longer codes), leaving frequent symbols near the root (receiving shorter codes).
- **Deterministic tie-breaking**: When two nodes have identical frequencies, `NodePointerComparator` compares each node's monotonically increasing creation `order` ID. This guarantees that compressing the same input always builds the exact same tree regardless of platform or STL heap implementation details.

### Step 3: Greedy Tree Merging
While more than one node remains in the priority queue:
1. Extract the minimum-frequency node `left`.
2. Extract the next minimum-frequency node `right`.
3. Create an internal `HuffmanNode` with frequency $f_{\text{left}} + f_{\text{right}}$ and children `(left, right)`.
4. Insert the new internal node back into the priority queue.

When one node remains, it is the root of the Huffman tree. Notice that **internal nodes never represent characters**—their `byte` field is ignored, and `isInternal()` identifies them strictly as routing nodes.

### Step 4: Recursive Code Generation
Starting at the root with an empty prefix `""`:
- Moving to `left` appends `'0'`.
- Moving to `right` appends `'1'`.
- Reaching a leaf stores the accumulated bit string in `std::array<std::string, 256>`.

### Step 5: Edge Cases
- **Empty File (`0` bytes)**: No leaves are created; `root_` stays `nullptr`, `validEncodedBits = 0`, and decompression produces an empty 0-byte file.
- **Single Unique Symbol (e.g., `"AAAAAAAAAAAA"`)**: The priority queue starts with 1 leaf node, so the merge loop runs 0 times and `root_` is a leaf. If we traversed normally, the root's prefix would be `""` (0 bits), making it impossible to distinguish symbols or count bits. Our implementation explicitly assigns the 1-bit code `"0"` and records `originalSize` in the archive header so decompression outputs the exact count of repeated bytes.

### Step 6: Bit-Level Packing & Unpacking
- `BitWriter` packs bits MSB-first into an 8-bit `uint8_t` buffer (`buffer_ |= 1 << (7 - bitCount_)`). Whenever 8 bits accumulate, the byte is written in binary mode (`std::ios::binary`). At the end of encoding, `flush()` writes any partially filled byte with lower bits zero-padded.
- `BitReader` tracks `totalValidBits` (read from the archive header) and stops strictly after reading that many bits, preventing trailing zero-padding bits in the last byte from ever being decoded into spurious characters.
