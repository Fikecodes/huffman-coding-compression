# Compression Efficiency and Entropy Analysis

## 1. Information-Theoretic Foundation

Given a discrete source emitting byte symbols $x \in \{0, \dots, 255\}$ with empirical probability $p(x) = \text{freq}(x) / n$, **Shannon Entropy** $H(X)$ measures the minimum average number of bits per symbol required for lossless representation:

$$H(X) = -\sum_{x:\, p(x) > 0} p(x) \log_2 p(x)$$

By Shannon's Source Coding Theorem and Huffman's optimality theorem, the average codeword length $\bar{L}$ achieved by Huffman coding satisfies:

$$H(X) \le \bar{L} < H(X) + 1$$

Because Huffman coding assigns an integer number of bits ($\ge 1$) to each symbol, $\bar{L}$ equals $H(X)$ only when all symbol probabilities are exact negative powers of two ($2^{-m}$).

---

## 2. Empirical Measurements (Verified Program Runs)

All values below were measured directly by executing `build\huffman.exe analyze` on real inputs:

| Dataset | Original Size (B) | Unique Symbols | Total Encoded Bits | Theoretical Payload (B) | Actual Payload (B) | Archive Size (B) | Compression Ratio | Space Savings (%) | Avg Code Length (bits/sym) | Shannon Entropy (bits/sym) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `examples/sample.txt` | 242 | 26 | 1,010 | 126.25 | 127 | 2,196 | 0.1102 : 1 | -807.44 % | 4.1736 | 4.1383 |
| `src/HuffmanCodec.cpp` | 15,259 | 84 | 72,738 | 9,092.25 | 9,093 | 11,162 | 1.3670 : 1 | 26.85 % | 4.7669 | 4.7491 |
| Repeated prose (~10 KB) | 10,890 | 26 | 45,450 | 5,681.25 | 5,682 | 7,751 | 1.4050 : 1 | 28.82 % | 4.1736 | 4.1383 |
| Repeated prose (~100 KB) | 101,640 | 26 | 424,200 | 53,025.00 | 53,025 | 55,094 | 1.8448 : 1 | 45.79 % | 4.1736 | 4.1383 |
| Uniform random (50 KB) | 50,000 | 256 | 400,000 | 50,000.00 | 50,000 | 52,069 | 0.9603 : 1 | -4.14 % | 8.0000 | 7.9959 |

---

## 3. Discussion of Findings

### 3.1 Payload Efficiency vs. Shannon Entropy
Across every dataset, the measured average code length stays remarkably close to the Shannon entropy lower bound:
- For `examples/sample.txt`, $\bar{L} = 4.1736$ bits/symbol vs. $H(X) = 4.1383$ bits/symbol (redundancy of only **0.0353 bits/symbol**, or **0.85%** above entropy!).
- For `src/HuffmanCodec.cpp`, $\bar{L} = 4.7669$ bits/symbol vs. $H(X) = 4.7491$ bits/symbol (**0.37%** above entropy).

### 3.2 Impact of Fixed Archive Header Overhead
Our archive format stores a fixed **2,069-byte header** (`4` magic + `1` version + `8` original size + `2048` frequency table + `8` bit count).
- For `examples/sample.txt` (242 bytes), the payload shrinks by **47.52%** (242 B $\to$ 127 B), but adding 2,069 header bytes produces a 2,196-byte archive (**-807.44% space savings**).
- The break-even point for the sample prose distribution ($\bar{L} \approx 4.1736$ bits/byte, saving $\approx 0.4783$ bytes per input byte) occurs around:
  $$n_{\text{break-even}} \approx \frac{2069}{1 - 4.1736 / 8} \approx 4,326\text{ bytes}$$
- Once $n$ grows to 10,890 bytes and 101,640 bytes, total space savings climb from **28.82%** to **45.79%**, converging toward the payload-only limit of **47.83%**.

### 3.3 Why Random Data Cannot Be Compressed
On the 50,000-byte uniform random dataset, all 256 byte values appear roughly equally ($161$ to $230$ occurrences each), giving $H(X) = 7.9959$ bits/symbol. Every symbol receives an 8-bit Huffman code ($\bar{L} = 8.0000$), so the payload stays 50,000 bytes and the 2,069-byte header makes the archive 52,069 bytes (-4.14%). This demonstrates the **pigeonhole principle** of lossless compression: no lossless algorithm can shrink all files simultaneously, and high-entropy files expand slightly due to metadata overhead.
