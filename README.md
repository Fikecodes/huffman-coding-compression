# Huffman Coding for Data Compression (C++17)

A from-scratch implementation of Huffman coding in C++ (`huffman.cpp`). It
compresses and decompresses any file (text or binary) and reports how close the
result is to the theoretical optimum.

> **Ms Yitaysh Lema / DAA / date:** 10/12/2026

---
### GROUP MEMBERS

| No. | Name            | ID            |
|-----|-----------------|---------------|
| 1   | Fikadu Indrias  | NSR/1295/16   |
| 2   | Zakariya Nasibu | NSR/1078/16   |
| 3   | yadesa birhanu  | NSR/1018/16   |
| 4   | Netsanet meseret| NSR/1491/16   |
| 5   | Ali Bashir      | NCSR/1467/16  |
| 6   | Gude berhanu    | NSR/436/16    |
| 7   | Tekeba Tefera   | NSR/942/16    |

All merge and the final result of the project by Fikadu Indrias!

##  Contributions

What this project implements, in the order it was built:

1. **Frequency analysis** with a fixed 256-entry counter array (O(n), no hashing).
2. **Huffman tree construction** using `std::priority_queue` as a min-heap, with a deterministic tie-breaking rule so the compressor and decompressor always build the identical tree.
3. **Memory-safe node ownership** through a `std::deque<Node>` arena (no manual `new`/`delete`, no leaks, stable pointers).
4. **Code generation** by a depth-first walk of the tree (left edge = `0`, right edge = `1`).
5. **Bit-level output**: codes packed MSB-first into bytes, last byte zero-padded; the decoder stops after the stored original length, so padding is never misread.
6. **A binary file format** (section 5) with a magic number, so foreign files are rejected.
7. **Decoder** that rebuilds the tree from the stored frequency table and walks it bit by bit.
8. **Edge-case handling**: empty input, a single distinct symbol (given a 1-bit code instead of a 0-bit code), truncated or corrupt files.
9. **Efficiency report**: Shannon entropy, average code length, payload ratio, total ratio, and an automatic round-trip check on every demo run.
10. **Command-line interface**: `demo`, `tree`, `info`, `bench`, `compress`, `decompress`, and `--help`.
11. **Interactive Web Visualizer** (`visualizer/`): browser-based step-by-step min-heap animator, SVG Huffman tree explorer, bitstream & `HUF1` binary inspector, and compression efficiency charts.

---

##  Build and run

Requires any C++17 compiler (g++, clang++, MinGW).

```bash
g++ -std=c++17 -O2 -Wall -Wextra -o huffman huffman.cpp
# or with Make:
make
make test
```

```bash
./huffman                              # demo on a built-in sentence
./huffman demo "any text"              # demo on your own text
./huffman tree "hello huffman"         # print ASCII Huffman tree
./huffman compress   input.txt out.huf # compress a file
./huffman info       out.huf           # inspect HUF1 header metadata
./huffman decompress out.huf back.txt  # decompress a file
./huffman bench      input.txt         # benchmark encode/decode speed
./huffman --help                       # show usage help
```

On Windows PowerShell use `.\huffman.exe`. Verify a round trip with
`fc.exe /b input.txt back.txt` (Windows) or `cmp input.txt back.txt`.

### Interactive Web Visualizer (`visualizer/`)

Open `visualizer/index.html` directly in any modern browser (no build step or external dependencies required), or serve it locally:

```bash
python -m http.server 8000
# then open http://localhost:8000/visualizer/
```

Features:
- Step-by-step animation of the min-heap (`priority_queue`) merging the two lowest-frequency nodes.
- Interactive SVG Huffman tree (`0` = left, `1` = right) with root-to-leaf path highlighting and zoom controls.
- Live efficiency chart comparing original size, Shannon entropy lower bound, payload size, and `HUF1` archive size.
- Bitstream token breakdown and `HUF1` binary export/import compatible with `huffman.cpp`.

To run the visualizer engine & `HUF1` compatibility checks (requires Node.js):

```bash
node visualizer/verify-engine.js
```

---

##  How the algorithm works

1. Count how often each byte value occurs.
2. Make one leaf node per used byte value and put all leaves in a min-heap keyed by frequency.
3. Repeat until one node remains: remove the two lowest-frequency nodes, create a parent whose frequency is their sum, and insert the parent.
4. Walk the finished tree. Going left appends `0`, going right appends `1`. The path to a leaf is that symbol's code.
5. Replace each input byte with its code and pack the bits into bytes.

Every symbol sits at a leaf, so no code is a prefix of another and the bit
stream can be decoded without separators. Frequent symbols end up near the root
(short codes); rare symbols end up deep (long codes).

**Decoding:** rebuild the same tree from the stored frequencies, start at the
root, follow `0` = left / `1` = right for each bit, and when a leaf is reached
output its symbol and return to the root. Stop after the original number of
bytes has been produced.

---

##  Design decisions

### Data structures

| Choice | Why | Alternatives considered |
| --- | --- | --- |
| `std::array<uint64_t, 256>` for frequencies | Alphabet is fixed and tiny; O(1) increment, no hashing, cache-friendly | `unordered_map` (slower; only useful for huge alphabets such as words) |
| `std::priority_queue` as a **min-heap** | The algorithm only needs "extract smallest" and "insert": O(log k) each, so building the tree is O(k log k) | Sorted array/list (O(k) per insert); two-queue method (O(k) but needs pre-sorted input and is harder to read) |
| Custom comparator `NodeGreater` | The STL heap is a max-heap by default; reversing the comparison gives a min-heap | `std::greater` on a wrapper type |
| Tie-break on creation order (`order` field) | Equal frequencies could otherwise yield different trees; if encoder and decoder disagree, decoding produces garbage | Storing the tree itself in the file (larger) |
| `std::deque<Node>` arena | `push_back` never invalidates references, so the raw `Node*` in the heap stay valid; automatic cleanup | `unique_ptr` per node (cannot move out of `priority_queue::top()`); `vector<Node>` (reallocation invalidates pointers) |
| Code table as `std::array<std::string, 256>` | Simple and readable for learning; direct lookup by byte value | Integer code + length (faster, less readable) |
| Store the frequency table in the header | The decoder can rebuild the identical tree from it | Store the tree shape or only code lengths |

### Complexity

Let n be the number of input bytes, k the number of distinct byte values
(k <= 256), and L the encoded payload length in bits.

| Operation | Time | Extra space |
| --- | --- | --- |
| Read input | O(n) | O(n) to hold the input |
| Count frequencies | O(n) | O(1) (256 counters) |
| Create leaf nodes | O(k) | O(k) |
| Insert nodes into the priority queue | O(k log k) | O(k) |
| Construct Huffman tree | O(k log k) | O(k) |
| Generate codes | O(k + S) | O(k + S) |
| Encode | O(n + L) | O(L) bits for the payload |
| Decode | O(L) | O(n) for the restored output |

Here S is the sum of generated code lengths; storing/copying those string codes
costs O(S), which is at most O(k^2) if k is treated as variable. With byte
symbols, k <= 256, so this code-table cost is bounded. The overall time is
O(n + k log k + L + S). Each byte code has at most 255 bits, so L = O(n);
with the byte alphabet bounded by 256, runtime is dominated by passes over the
input. Frequencies and tree nodes use O(k) space, the code table uses O(S),
and input/output/payload buffers use space proportional to their sizes.

---

##  Compressed file format (`HUF1`)

```
offset  size  field
0       4     magic "HUF1"
4       8     original size in bytes (little-endian)
12      2     number of distinct symbols k
14      5*k   k entries: symbol (1 byte) + frequency (4 bytes, little-endian)
14+5k   ...   packed code bits, MSB first, last byte zero-padded
```

Header size = 14 + 5k bytes. Frequencies are limited to 32 bits (inputs of
4 GB or more per symbol are rejected with an error).

---

##  Compression efficiency

### Theory

Shannon entropy `H = -sum p_i * log2(p_i)` is the minimum average number of
bits per symbol for coding each byte independently. Huffman coding is optimal
among prefix codes and guarantees `H <= L < H + 1`, where L is the average code
length.

### Compression ratio and space saving (Part 6 — Gude Birhanu)

The CLI reports both the payload-only result and the actual file result,
including the HUF1 header:

```text
Compression ratio = compressed size / original size
Space saving (%)  = (original size - compressed size) / original size * 100
```

For payload-only calculations, compare encoded payload bits with the original
8-bit bytes. For actual compression, compare total compressed file bytes with
original bytes; header overhead can make space saving negative for small or
incompressible inputs.

Example: `AAAAABBC` has 8 characters (64 original bits). Its Huffman code
length is `5*1 + 2*2 + 1*2 = 11` bits, so payload ratio is `11/64 = 17.19%`
and payload space saving is `(64-11)/64 * 100 = 82.81%`. This excludes the
header, which must be included when measuring the actual compressed file size.

### Demo results

| Input | Symbols | H (bits) | L (bits) | Payload | Header | Total |
| --- | --- | --- | --- | --- | --- | --- |
| `"this is an example of a huffman tree"` (36 bytes) | 16 | 3.714 | 3.750 | 135 bits = 17 bytes (46.9 %) | 94 bytes | 111 bytes |
| `"hello huffman"` (13 bytes) | 10 | 3.239 | 3.308 | 43 bits = 6 bytes (41.3 %) | 64 bytes | 70 bytes |

In both cases L lies between H and H + 1, as the theory guarantees.

### Measured file results

| Input | Original | Compressed | Result |
| --- | --- | --- | --- |
| Repetitive English text | 19,200 bytes | 10,809 bytes | about 56 % of original |
| Random bytes | 20,000 bytes | 21,294 bytes | grew by 6.5 % |

### Observations

* **Small inputs are dominated by the header.** For the 36-byte sentence the payload is only 17 bytes, but the frequency table costs 94 bytes, so the total (111) is larger than the original. The payload ratio (46.9 %) shows the real Huffman gain; the total ratio only becomes good once the file is a few KB or larger.
* **Random data cannot be compressed.** All byte values are about equally likely (H close to 8 bits), so Huffman gives no gain and the header makes the file larger.
* **Skewed data compresses well.** Text with an uneven letter distribution shrinks substantially.
* **Limit of the method:** Huffman codes each symbol independently with a whole number of bits. It cannot exploit repeated phrases (as LZ77 does) or fractional bit lengths (as arithmetic coding does).

---

##  Testing

Every `demo` run performs an automatic round-trip check (`compress` then
`decompress`, compared with the original). Also verified:

* the two demo sentences above
* empty input (`./huffman demo ""`) and a single repeated character (`./huffman demo "aaaa"`: H = 0, L = 1 bit)
* a 19 KB text file and 20 KB of random bytes, compressed, decompressed and compared byte for byte with `cmp`
* compiled with `-Wall -Wextra`: no warnings

Corrupt or foreign files are rejected with an error message (bad magic number,
truncated data, invalid tree path).

---

##  Known limitations

* The whole file is read into memory (no streaming).
* The header stores a full frequency table (5 bytes per symbol), which is costly for small files.
* The code table uses strings of `'0'`/`'1'`, which is clear but slower than integer codes.
* Decoding is bit by bit.
* One set of codes for the whole file (no adaptation to changing data).
* Symbols are bytes, so Unicode text is treated as raw bytes.
* Incompressible data grows slightly.

---

##  Files

- `huffman.hpp` — core Huffman tree, frequency counter, and `HUF1` codec
- `huffman.cpp` — CLI entry point (`demo`, `tree`, `info`, `bench`, `compress`, `decompress`)
- `tests/test_huffman.cpp` — automated unit tests for round-trips and corrupt-header rejection
- `Makefile` — build and test automation (`make`, `make test`, `make clean`)
- `.github/workflows/ci.yml` — GitHub Actions CI workflow (`g++` and `clang++`)
- `visualizer/index.html` — interactive browser visualizer interface
- `visualizer/styles.css` — visualizer layout and styling
- `visualizer/huffman-engine.js` — Huffman tree, step trace, and `HUF1` codec
- `visualizer/app.js` — interactive UI controller, SVG tree, and min-heap animator
- `visualizer/verify-engine.js` — Node.js verification tests for `HUF1` compatibility and DOM IDs
- `README.md` — project documentation
- `input.txt` — sample text input for compression tests
- `.gitignore` — ignores compiled binaries and `.huf` test outputs

---

##  Conclusion

This project implements Huffman coding from scratch in C++17, with a min-heap tree, a custom `HUF1` file format, edge-case handling, and an automatic round-trip check.

- Average code length always stayed between H and H + 1, as the theory guarantees.
- Skewed data such as English text shrank to about 56 % of its original size.
- Random data and very small files do not benefit, because the frequency-table header outweighs the savings.

Huffman coding is simple, optimal among prefix codes, and runs in O(n + k log k) time. Its main limits are the header overhead and coding each symbol independently, which is why modern compressors combine it with other methods such as LZ77 (as in DEFLATE).

