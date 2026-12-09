#include "../huffman.hpp"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void check(bool cond, const char* msg) {
    if (!cond) throw std::runtime_error(std::string("test failed: ") + msg);
}

template <typename Fn>
void checkThrows(Fn&& fn, const char* msg) {
    bool threw = false;
    try {
        fn();
    } catch (const std::exception&) {
        threw = true;
    }
    check(threw, msg);
}

Bytes toBytes(const std::string& s) {
    return Bytes(s.begin(), s.end());
}

void writeU(Bytes& out, std::size_t offset, std::uint64_t value, int nbytes) {
    for (int i = 0; i < nbytes; ++i) {
        out[offset + static_cast<std::size_t>(i)] = static_cast<Byte>((value >> (8 * i)) & 0xFF);
    }
}

void testEmpty() {
    Bytes empty;
    Bytes packed = compress(empty);
    check(packed.size() == 14, "empty compressed output should be 14-byte header");
    check(decompress(packed).empty(), "empty round-trip should be empty");
}

void testSingleSymbol() {
    for (const std::string& s : {std::string("a"), std::string(17, 'z')}) {
        Bytes data = toBytes(s);
        Bytes packed = compress(data);
        check(decompress(packed) == data, "single symbol round-trip");
    }
}

void testTwoSymbolsAndSentence() {
    for (const std::string& s : {
             std::string("ababaab"),
             std::string("this is an example of a huffman tree"),
             std::string("hello huffman")}) {
        Bytes data = toBytes(s);
        Bytes packed = compress(data);
        check(decompress(packed) == data, "text round-trip");
    }
}

void testAllByteValues() {
    Bytes data;
    for (int b = 0; b < 256; ++b) {
        int copies = (b % 7) + 1;
        for (int c = 0; c < copies; ++c) {
            data.push_back(static_cast<Byte>(b));
        }
    }
    Bytes packed = compress(data);
    check(decompress(packed) == data, "all 256 byte values round-trip");
}

void testPrefixFreeAndDeterministic() {
    Bytes data = toBytes("deterministic prefix-free huffman coding check");
    FreqTable freq = countFrequencies(data);
    HuffmanTree t1(freq);
    HuffmanTree t2(freq);
    check(t1.codes() == t2.codes(), "tree codes must be deterministic");

    std::vector<std::string> active;
    for (int s = 0; s < 256; ++s) {
        if (freq[s] > 0) {
            check(!t1.codes()[s].empty(), "active symbol must have non-empty code");
            active.push_back(t1.codes()[s]);
        }
    }
    for (std::size_t i = 0; i < active.size(); ++i) {
        for (std::size_t j = 0; j < active.size(); ++j) {
            if (i == j) continue;
            check(active[j].rfind(active[i], 0) != 0, "codes must be prefix-free");
        }
    }
}

void testPseudoRandomRoundTrip() {
    Bytes data(4096);
    std::uint32_t state = 0x12345678u;
    for (std::size_t i = 0; i < data.size(); ++i) {
        state = state * 1664525u + 1013904223u;
        data[i] = static_cast<Byte>((state >> 24) & 0xFFu);
    }
    Bytes packed = compress(data);
    check(decompress(packed) == data, "pseudo-random round-trip");
}

void testRejectCorruptInputs() {
    checkThrows([] { decompress(toBytes("NOT_HUF1_HEADER")); }, "reject bad magic");
    checkThrows([] { decompress(toBytes("HUF1")); }, "reject short header");

    Bytes valid = compress(toBytes("hello world"));
    Bytes truncatedPayload = valid;
    truncatedPayload.pop_back();
    checkThrows([&] { decompress(truncatedPayload); }, "reject truncated payload");

    // originalSize > 0 with 0 distinct symbols (previously null pointer dereference).
    Bytes emptyTreeHeader = {'H', 'U', 'F', '1', 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    checkThrows([&] { decompress(emptyTreeHeader); }, "reject empty tree for non-zero size");

    // distinct > 256.
    Bytes tooManySymbols(14, 0);
    tooManySymbols[0] = 'H'; tooManySymbols[1] = 'U'; tooManySymbols[2] = 'F'; tooManySymbols[3] = '1';
    writeU(tooManySymbols, 4, 1, 8);
    writeU(tooManySymbols, 12, 257, 2);
    checkThrows([&] { decompress(tooManySymbols); }, "reject distinct > 256");

    // Duplicate symbol in header.
    Bytes dupSymbol(24, 0);
    dupSymbol[0] = 'H'; dupSymbol[1] = 'U'; dupSymbol[2] = 'F'; dupSymbol[3] = '1';
    writeU(dupSymbol, 4, 2, 8);
    writeU(dupSymbol, 12, 2, 2);
    dupSymbol[14] = 'a'; writeU(dupSymbol, 15, 1, 4);
    dupSymbol[19] = 'a'; writeU(dupSymbol, 20, 1, 4);
    dupSymbol.push_back(0);
    checkThrows([&] { decompress(dupSymbol); }, "reject duplicate symbol");

    // Zero frequency in header.
    Bytes zeroFreq(19, 0);
    zeroFreq[0] = 'H'; zeroFreq[1] = 'U'; zeroFreq[2] = 'F'; zeroFreq[3] = '1';
    writeU(zeroFreq, 4, 0, 8);
    writeU(zeroFreq, 12, 1, 2);
    zeroFreq[14] = 'a'; writeU(zeroFreq, 15, 0, 4);
    checkThrows([&] { decompress(zeroFreq); }, "reject zero frequency");

    // Invalid bit path on single-symbol input (right branch is null).
    Bytes single = compress(toBytes("aaaa"));
    single.back() = 0xFF;  // bit '1' is invalid when only '0' exists
    checkThrows([&] { decompress(single); }, "reject invalid tree branch");
}

void testPrintableFormatting() {
    check(printable(' ') == "' '", "printable space");
    check(printable('\n') == "\\n", "printable newline");
    check(printable('\r') == "\\r", "printable carriage return");
    check(printable('\t') == "\\t", "printable tab");
    check(printable('A') == "'A'", "printable ASCII");
    check(printable(0) == "0x00", "printable 0x00");
    check(printable(127) == "0x7f", "printable 0x7f");
    check(printable(255) == "0xff", "printable 0xff");
}

}  // namespace

int main() {
    try {
        testEmpty();
        testSingleSymbol();
        testTwoSymbolsAndSentence();
        testAllByteValues();
        testPrefixFreeAndDeterministic();
        testPseudoRandomRoundTrip();
        testRejectCorruptInputs();
        testPrintableFormatting();
        std::cout << "All Huffman tests passed.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
