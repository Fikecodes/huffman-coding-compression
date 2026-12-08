# University Defense Questions & Answers

This guide prepares you to explain and defend every algorithmic, structural, and implementation aspect of the **Huffman Coding for Data Compression** project.

---

### 1. What is Huffman coding?
- **Direct Answer**: Huffman coding is a lossless, entropy-based data compression algorithm that assigns variable-length prefix-free binary codes to symbols based on their frequencies.
- **Explanation**: Instead of storing every character in 8 bits, frequent symbols receive short bit sequences and rare symbols receive longer ones, reducing total bit count without losing any information.
- **Example**: In `"AAAAABBBCCD"`, `'A'` (freq 5) gets `"0"` (1 bit) while `'D'` (freq 1) gets `"110"` (3 bits), encoding 11 bytes in 20 bits instead of 88 bits.

### 2. What is lossless compression?
- **Direct Answer**: Lossless compression reduces data size while guaranteeing that decompression reconstructs the exact original bit-for-bit data.
- **Explanation**: Unlike lossy compression (e.g., JPEG or MP3), which discards imperceptible details, text, source code, and executables require 100% exact restoration—changing even one bit can break a program.
- **Example**: Running `huffman decompress` restores `examples/sample.txt` (242 bytes) with zero byte differences verified by `fc.exe /B`.

### 3. Why is Huffman coding a greedy algorithm?
- **Direct Answer**: It builds the optimal global tree by repeatedly making the locally optimal choice of merging the two lowest-frequency nodes at every step.
- **Explanation**: By placing the two least frequent nodes deepest in the tree first, their depths increase by 1 at each merge, minimizing the weighted path length $\sum f_i \cdot \ell_i$ without backtracking.
- **Example**: For `{A:5, B:3, C:2, D:1}`, it greedily merges `D(1)` and `C(2)` first into `3`, then merges `3` with `B(3)` into `6`, and finally merges `A(5)` with `6` into `11`.

### 4. What is a prefix code?
- **Direct Answer**: A prefix (or prefix-free) code is a code system where no valid codeword is the starting prefix of any other valid codeword.
- **Explanation**: Because symbols only appear at leaves of the Huffman binary tree, no path from the root to one symbol passes through another symbol. Thus, concatenated bits decode uniquely without delimiter markers.
- **Example**: In `{"0", "10", "111", "110"}`, `"0"` never starts any other code, and `"10"` never starts `"111"` or `"110"`.

### 5. Why is a priority queue used?
- **Direct Answer**: A priority queue provides $O(\log k)$ access to the lowest-frequency elements across repeated insertions and removals.
- **Explanation**: Without a heap, finding the two smallest elements at each of the $k - 1$ merge steps via linear scanning would take $O(k^2)$ time; sorting repeatedly would take $O(k^2 \log k)$.
- **Example**: `std::priority_queue<HuffmanNode*, std::vector<HuffmanNode*>, NodePointerComparator>` in `HuffmanTree.cpp` handles both `pop()` and `push()` in logarithmic time.

### 6. Why use a min-priority queue?
- **Direct Answer**: A min-priority queue always pops the node with the smallest frequency first, which is required to push low-frequency symbols to the deepest tree levels.
- **Explanation**: C++'s `std::priority_queue` defaults to a max-heap (`std::less`), so we supply `NodePointerComparator` returning `lhs->frequency > rhs->frequency` to invert the ordering into a min-heap.

### 7. What is the purpose of the Huffman tree?
- **Direct Answer**: The Huffman binary tree maps symbol frequencies into optimal prefix-free bit paths and acts as the state machine for bit-by-bit decoding.
- **Explanation**: Internal nodes represent frequency sums and branching decisions (`0` = left, `1` = right); leaf nodes store the actual byte values.

### 8. How are frequencies calculated?
- **Direct Answer**: By scanning every byte of the input stream as an unsigned `uint8_t` (`0..255`) and incrementing its counter in a 256-entry `std::array<std::uint64_t, 256>`.
- **Explanation**: Using a fixed 256-entry array gives $O(1)$ lookup per byte without hash collisions and handles ASCII, whitespace, UTF-8 bytes, and binary data uniformly.

### 9. How are Huffman codes generated?
- **Direct Answer**: Through a recursive depth-first traversal of the completed Huffman tree, appending `'0'` for left edges and `'1'` for right edges.
- **Explanation**: When `generateCodesRecursive` reaches a leaf node, the accumulated string is stored in `codeTable_[node->byte]`.

### 10. Why do frequent characters receive shorter codes?
- **Direct Answer**: Because frequent nodes stay in the priority queue longer before being merged, so fewer internal merge nodes sit above them in the final tree.
- **Explanation**: Every merge increases the depth of nodes inside the merged subtrees by 1. Since the two smallest nodes are merged at each step, high-frequency symbols remain near the root (shallow depth = short code).

### 11. What happens when two characters have equal frequencies?
- **Direct Answer**: Both merge orders yield equally optimal total encoded bit lengths, and our `NodePointerComparator` breaks ties deterministically using a monotonic node creation `order`.
- **Explanation**: Without deterministic tie-breaking, different compilers or STL implementations could produce different valid trees. Using `order` guarantees identical reproducible codes everywhere.

### 12. What is the time complexity of Huffman tree construction?
- **Direct Answer**: $O(k \log k)$, where $k$ is the number of unique symbols ($k \le 256$ for bytes).
- **Explanation**: Inserting $k$ leaves and running $k - 1$ merge iterations (each doing 2 pops and 1 push of cost $O(\log k)$) yields $O(k \log k)$.

### 13. Why is the algorithm $O(k \log k)$ (for tree building) and $O(n)$ overall?
- **Direct Answer**: Building the tree depends only on the number of unique symbols $k \le 256$, taking $O(k \log k)$, whereas reading and encoding all $n$ bytes takes $O(n)$ (for bounded alphabet size).
- **Explanation**: Counting frequencies is $O(n)$, building the tree is $O(k \log k)$, and writing $n$ bounded-length codewords is $O(n \cdot L) = O(n)$ since $L \le 255$. Thus, Huffman compression is **not** $O(\log n)$ overall—every byte must be processed.

### 14. What is the space complexity?
- **Direct Answer**: $O(k)$ auxiliary space for the tree and code table (at most 511 nodes since $k \le 256$), plus $O(1)$ fixed 64 KB streaming I/O buffers.
- **Explanation**: Because files are streamed in chunks, RAM usage does not grow with file size $n$.

### 15. What is Shannon entropy?
- **Direct Answer**: Shannon entropy $H(X) = -\sum p(x) \log_2 p(x)$ is the theoretical minimum average number of bits per symbol needed to represent a data source losslessly.
- **Explanation**: Huffman coding always achieves an average code length $\bar{L}$ satisfying $H(X) \le \bar{L} < H(X) + 1$.
- **Example**: On `examples/sample.txt`, $H(X) = 4.1383$ bits/symbol and Huffman achieves $\bar{L} = 4.1736$ bits/symbol.

### 16. What is compression ratio?
- **Direct Answer**: $\text{Compression Ratio} = \text{Original Size} / \text{Actual Compressed Archive Size}$.
- **Explanation**: Values $> 1.0$ mean the archive is smaller than the original file (e.g., `1.8448 : 1` on 100 KB prose); values $< 1.0$ mean header overhead or uniform randomness expanded the output.

### 17. What is space savings?
- **Direct Answer**: $\text{Space Savings (\%)} = \frac{\text{Original Size} - \text{Actual Archive Size}}{\text{Original Size}} \times 100$.
- **Explanation**: It expresses the percentage reduction in disk space (e.g., `45.79%` on 100 KB prose). For empty files, division by zero is avoided and `N/A` is reported.

### 18. Why can compressed files sometimes become larger?
- **Direct Answer**: Either because the input is too small to amortize the 2,069-byte archive header, or because the input has high entropy (like random or already compressed data) where codewords remain ~8 bits.
- **Example**: `examples/sample.txt` (242 B) compresses to 127 payload bytes, but the 2,069-byte header makes the archive 2,196 bytes (`-807.44%`). Similarly, 50 KB random bytes expand to 52,069 bytes (`-4.14%`).

### 19. What is the purpose of the archive header?
- **Direct Answer**: The header makes the `.huff` file self-contained and verifiable so any decoder can reconstruct the exact Huffman tree and detect corruption without the original file.
- **Explanation**: It stores the `"HUFF"` magic signature, version (`1`), `originalSize`, 256-entry little-endian frequency table, and `validEncodedBits`.

### 20. Why is bit-level compression necessary?
- **Direct Answer**: Storing codewords as ASCII `'0'` and `'1'` characters would use 8 bits per bit—making the output 8× larger instead of compressing!
- **Explanation**: True compression packs 8 codeword bits into every 1 byte on disk.

### 21. What is the purpose of `BitWriter`?
- **Direct Answer**: `BitWriter` accumulates individual bits (`0` and `1`) MSB-first into an 8-bit buffer and flushes full bytes—plus a zero-padded final byte—to a binary `std::ostream`.

### 22. What is the purpose of `BitReader`?
- **Direct Answer**: `BitReader` reads packed bytes from a binary `std::istream` and yields individual bits MSB-first while stopping strictly at `totalValidBits` so final-byte padding is never decoded.

### 23. How does decompression reconstruct the tree?
- **Direct Answer**: It reads the 256-entry frequency table from the archive header and runs the exact same deterministic `HuffmanTree::build` algorithm used during compression.

### 24. How does the algorithm handle a single character?
- **Direct Answer**: If only 1 unique symbol appears (e.g., `"AAAAAAAAAAAA"`), `HuffmanTree::build` assigns it the 1-bit code `"0"` instead of an empty string `""`, and decompression reads 1 bit per byte up to `originalSize`.

### 25. How does the algorithm handle an empty file?
- **Direct Answer**: `HuffmanTree::build` leaves `root_ = nullptr`, the header records `originalSize = 0` and `validEncodedBits = 0` with an empty payload, and decompression creates an empty 0-byte file with zero-division checks in `Statistics`.

### 26. What is the difference between theoretical and actual compressed size?
- **Direct Answer**: Theoretical compressed size is `totalEncodedBits / 8.0` (fractional payload bits only), whereas actual compressed archive size is `headerOverhead + ceil(totalEncodedBits / 8)` (the real byte size on disk).

### 27. Why is the frequency table stored in the archive?
- **Direct Answer**: Without the frequency table (or tree structure / code lengths), the decompressor would have no way to know which bit sequences correspond to which byte values.

### 28. What happens if the archive is corrupted?
- **Direct Answer**: `HuffmanCodec::decompress` detects bad magic signatures, unsupported versions, overflowing/mismatched frequency sums, invalid bit counts, truncated headers/payloads, or trailing bytes, and throws a descriptive error without writing corrupt output.

### 29. Why use C++17?
- **Direct Answer**: C++17 offers deterministic memory management (`std::unique_ptr`), zero-overhead bit manipulation, fixed-width integer types (`<cstdint>`), and fast streaming binary I/O—ideal for systems-level compression software.

### 30. What are the limitations of Huffman coding?
- **Direct Answer**: It requires integer bit lengths per symbol ($\ge 1$ bit), cannot exploit multi-byte phrase repetitions (unlike LZ77), uses two passes for static trees, and adds header overhead for small inputs.

### 31. What is the difference between Huffman coding and Run-Length Encoding (RLE)?
- **Direct Answer**: RLE compresses *consecutive runs* of identical bytes (e.g., `AAAAA -> 5A`), whereas Huffman coding compresses based on *global symbol frequencies* even when identical characters are scattered throughout the file.

### 32. How does Huffman coding compare with LZW?
- **Direct Answer**: LZW is a dictionary-based algorithm that replaces repeating *multi-character substrings* with dynamic table indices in one pass, while Huffman coding assigns optimal prefix codes to *individual symbols* based on statistical frequency. Modern formats like `DEFLATE` (ZIP/gzip) combine LZ77 dictionary matching with Huffman coding.

### 33. What is the difference between fixed-length and variable-length encoding?
- **Direct Answer**: Fixed-length encoding (e.g., 8-bit ASCII) uses the same bit width for every symbol; variable-length encoding (Huffman) assigns shorter codes to common symbols and longer codes to rare ones to minimize average bits per symbol.

### 34. What are the advantages of lossless compression?
- **Direct Answer**: It preserves 100% data fidelity—essential for source code, documents, financial records, databases, and executables—while reducing storage footprint and network bandwidth.

### 35. How could the project be improved in the future?
- **Direct Answer**: Replacing the 2,048-byte full frequency table with canonical Huffman bit-lengths (reducing header overhead from 2,069 bytes to ~270 bytes or sparse pairs), adding an LZ77 front-end (DEFLATE-style), and supporting multi-file directory archiving.
