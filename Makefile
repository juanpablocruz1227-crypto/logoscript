.RECIPEPREFIX = >
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2 -Isrc
LDFLAGS  ?= -lsodium

SRC_LOGIC   = src/lexer.cpp src/ast.cpp src/parser.cpp src/typechecker.cpp
SRC_PLANUS  = src/planus.cpp

BINS  = logos_parser logos_vcgen logos_runtime logos_keygen
TESTS = test_lexer test_parser test_typechecker test_planus

all: $(BINS) $(TESTS)

logos_parser: $(SRC_LOGIC) src/main.cpp
> $(CXX) $(CXXFLAGS) -o $@ $^

logos_vcgen: $(SRC_LOGIC) $(SRC_PLANUS) src/vcgen_main.cpp
> $(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

logos_runtime: $(SRC_PLANUS) src/runtime_main.cpp
> $(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

logos_keygen: $(SRC_PLANUS) src/keygen_main.cpp
> $(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

test_lexer: tests/test_lexer.cpp src/lexer.cpp
> $(CXX) $(CXXFLAGS) -o $@ $^

test_parser: tests/test_parser.cpp src/lexer.cpp src/ast.cpp src/parser.cpp
> $(CXX) $(CXXFLAGS) -o $@ $^

test_typechecker: tests/test_typechecker.cpp src/lexer.cpp src/ast.cpp src/parser.cpp src/typechecker.cpp
> $(CXX) $(CXXFLAGS) -o $@ $^

test_planus: tests/test_planus.cpp $(SRC_PLANUS)
> $(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

test: all
> @./test_lexer
> @./test_parser
> @./test_typechecker
> @./test_planus
> @echo "=== ALL PASS ==="

clean:
> rm -f $(BINS) $(TESTS)

.PHONY: all test clean

evidence: all
> @python3 harness/auto_evidence.py --fuzz 5000 --prop 200 --mut 20

evidence-quick: all
> @python3 harness/auto_evidence.py --quick

.PHONY: evidence evidence-quick
