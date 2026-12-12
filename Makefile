.RECIPEPREFIX = >
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2 -Isrc

SRC_COMMON = src/lexer.cpp src/ast.cpp src/parser.cpp src/typechecker.cpp src/planus.cpp
BINS  = logos_parser logos_vcgen logos_runtime
TESTS = test_lexer test_parser test_typechecker test_planus

all: $(BINS) $(TESTS)

logos_parser: $(SRC_COMMON) src/main.cpp
> $(CXX) $(CXXFLAGS) -o $@ $^

logos_vcgen: $(SRC_COMMON) src/vcgen_main.cpp
> $(CXX) $(CXXFLAGS) -o $@ $^

logos_runtime: src/planus.cpp src/runtime_main.cpp
> $(CXX) $(CXXFLAGS) -o $@ $^

test_lexer: tests/test_lexer.cpp src/lexer.cpp
> $(CXX) $(CXXFLAGS) -o $@ $^

test_parser: tests/test_parser.cpp src/lexer.cpp src/ast.cpp src/parser.cpp
> $(CXX) $(CXXFLAGS) -o $@ $^

test_typechecker: tests/test_typechecker.cpp src/lexer.cpp src/ast.cpp src/parser.cpp src/typechecker.cpp
> $(CXX) $(CXXFLAGS) -o $@ $^

test_planus: tests/test_planus.cpp src/planus.cpp
> $(CXX) $(CXXFLAGS) -o $@ $^

test: all
> @echo "=== lexer ==="       && ./test_lexer
> @echo "=== parser ==="      && ./test_parser
> @echo "=== typechecker ===" && ./test_typechecker
> @echo "=== planus ==="      && ./test_planus
> @echo "=== ALL PASS ==="

clean:
> rm -f $(BINS) $(TESTS)

.PHONY: all test clean
