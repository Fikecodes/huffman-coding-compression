# Time and Space Complexity Analysis

## 1. Notation

Let:
- $n$ = number of bytes in the input file.
- $k$ = number of unique byte values appearing in the input ($0 \le k \le 256$).
- $L$ = maximum Huffman codeword length in the constructed tree ($1 \le L \le k - 1 \le 255$).
- $B = \sum_{i=0}^{255} f_i \cdot \ell_i$ = total number of encoded bits in the compressed payload.

Because this implementation operates on a **byte-level alphabet**, $k$ is strictly bounded by $256$, and the Huffman tree contains at most $2k - 1 \le 511$ total nodes ($k$ leaves and $k - 1$ internal nodes).

---

## 2. Time Complexity Breakdown

### 2.1 Frequency Analysis: $O(n)$
`HuffmanCodec::calculateFrequencies` streams the input file in 64 KB chunks and increments `frequencies[byte]` in a 256-element `std::array`. Each byte takes $O(1)$ work, yielding $O(n)$ total time.

### 2.2 Priority Queue Initialization: $O(k \log k)$ (or $O(k)$ with heapify)
We scan the 256-entry table in $O(256) = O(1)$ time and push each of the $k$ leaf nodes individually into `std::priority_queue`:
- Each `push()` takes $O(\log k)$ comparisons.
- Inserting $k$ elements individually takes $O(k \log k)$ time.
*(Note: Constructing a heap bottom-up via Floyd's algorithm on an existing vector takes $O(k)$ time, though with $k \le 256$ the difference is negligible.)*

### 2.3 Huffman Tree Construction: $O(k \log k)$
Each iteration of the `while (minHeap.size() > 1)` loop:
- Performs 2 `pop()` operations: $2 \times O(\log k)$.
- Creates 1 internal node: $O(1)$.
- Performs 1 `push()` operation: $O(\log k)$.

Since each merge reduces the heap size by 1, the loop executes exactly $k - 1$ times (for $k \ge 1$). Therefore, tree construction takes:
$$T_{\text{tree}}(k) = (k - 1) \cdot O(\log k) = O(k \log k)$$

### 2.4 Code Generation: $O(k)$
`generateCodesRecursive` visits every node in the Huffman tree once. Because there are at most $2k - 1$ nodes and string prefixes have length at most $L < k$, visiting all nodes takes $O(k)$ tree-traversal steps (and $O(\sum_{\text{leaves}} \ell_i) \le O(k^2)$ character copies across all code strings, bounded by a small constant since $k \le 256$).

### 2.5 Compression (Encoding): $O(n \cdot L)$ general / $O(n)$ fixed alphabet
For each of the $n$ input bytes:
1. Look up `codes[byte]` in $O(1)$ time.
2. Call `BitWriter::writeBits`, which iterates over the $\ell_c \le L$ characters of that byte's codeword and performs $O(1)$ bitwise operations per bit.

Thus, encoding runs in $O(B) = O(n \cdot L)$ time in the general case. Because $L \le 255$ is bounded by the 256-byte alphabet, for fixed byte alphabets this simplifies to **$O(n)$**.

### 2.6 Decompression (Decoding): $O(B + n)$
1. Reconstructing the tree from the 256-entry header takes $O(k \log k)$.
2. Decoding loops over $B$ valid bits. Each bit triggers one $O(1)$ pointer transition (`left` or `right`). Every $\ell_c$ bits reaches a leaf and emits 1 output byte ($n$ total bytes emitted).

Thus, decoding takes **$O(B + n)$** time (and $O(k \log k)$ header setup). Since $B \le n \cdot L$ and $L \le 255$, this is linear in the compressed bitstream size and restored file size.

### 2.7 Overall Time Complexity
- **Compression**: $O(n + k \log k + B)$ — bounded as **$O(n)$** for byte-level alphabets when $n \gg k$, and **$O(n \log n)$** only if the alphabet size $k$ were unbounded and proportional to $n$. (Huffman coding is **never** $O(\log n)$ overall because every input byte must be read and encoded.)
- **Decompression**: $O(k \log k + B + n)$.

---

## 3. Space Complexity Breakdown

It is important to distinguish between **auxiliary RAM space**, **total memory usage**, and **on-disk file storage size**:

| Resource Category | Space Complexity | Explanation |
|---|---|---|
| **Auxiliary Data Structures** | $O(k)$ ($k \le 256$) | Huffman tree ($\le 511$ `HuffmanNode` objects), `ownershipPool`, priority queue ($\le 256$ pointers), frequency array ($256 \times 8 = 2048$ bytes), and 256-entry code table. |
| **Streaming I/O Buffers** | $O(1)$ | Fixed 64 KB (`65536`-byte) read and write buffers used in `HuffmanCodec` and `FileManager::filesAreIdentical`. |
| **Total Runtime Memory** | $O(k)$ | Independent of input file size $n$ (streaming design prevents loading multi-megabyte files into RAM). |
| **Output File Storage Size** | $2069 + \lceil B / 8 \rceil$ bytes | 2069-byte fixed archive header plus the packed bit payload. |
