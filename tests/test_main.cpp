#include <iostream>

int runHuffmanTreeTests();
int runCompressionTests();
int runDecompressionTests();
int runEdgeCaseTests();
int runStatisticsTests();

int main() {
    int totalFailures = 0;

    std::cout << "====================================================\n";
    std::cout << "  Huffman Compression Project - Automated Test Suite\n";
    std::cout << "====================================================\n\n";

    totalFailures += runHuffmanTreeTests();
    totalFailures += runCompressionTests();
    totalFailures += runDecompressionTests();
    totalFailures += runEdgeCaseTests();
    totalFailures += runStatisticsTests();

    std::cout << "\n====================================================\n";
    if (totalFailures == 0) {
        std::cout << "ALL TEST SUITES PASSED (0 failures)\n";
    } else {
        std::cout << "TEST SUITE FAILED (" << totalFailures << " failure(s))\n";
    }
    std::cout << "====================================================\n";

    return totalFailures == 0 ? 0 : 1;
}
