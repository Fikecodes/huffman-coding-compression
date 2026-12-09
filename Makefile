CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra

TARGET   := huffman
TEST_BIN := tests/test_huffman

.PHONY: all test clean

all: $(TARGET)

$(TARGET): huffman.cpp huffman.hpp
	$(CXX) $(CXXFLAGS) -o $@ huffman.cpp

$(TEST_BIN): tests/test_huffman.cpp huffman.hpp
	$(CXX) $(CXXFLAGS) -o $@ tests/test_huffman.cpp

test: $(TARGET) $(TEST_BIN)
	./$(TEST_BIN)
	./$(TARGET) --help > /dev/null
	./$(TARGET) demo > /dev/null
	./$(TARGET) tree "hello huffman" > /dev/null
	./$(TARGET) compress input.txt test_out.huf
	./$(TARGET) info test_out.huf > /dev/null
	./$(TARGET) decompress test_out.huf test_back.txt
	cmp -s input.txt test_back.txt
	./$(TARGET) bench input.txt > /dev/null
	rm -f test_out.huf test_back.txt

clean:
	rm -f $(TARGET) $(TARGET).exe $(TEST_BIN) $(TEST_BIN).exe test_out.huf test_back.txt
