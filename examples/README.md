# Example Inputs

This directory contains sample text files used to demonstrate and benchmark the Huffman compression utility.

## Files

- `sample.txt`: A concise academic paragraph about Data Structures, Algorithms, and Huffman coding (234 bytes). Used in `huffman compress`, `huffman codes`, `huffman analyze`, and `huffman demo` demonstrations.

## Running with the Example

```bash
huffman analyze examples/sample.txt
huffman codes examples/sample.txt
huffman compress examples/sample.txt output/sample.huff
huffman decompress output/sample.huff output/restored.txt
```
