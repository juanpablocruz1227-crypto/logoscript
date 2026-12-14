#include "lexer.hpp"
#include "parser.hpp"
#include "ast.hpp"
#include "typechecker.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace logos;

int main(int argc, char** argv) {
    if (argc < 2) { std::cerr << "Uso: " << argv[0] << " <arq>\n"; return 1; }
    std::ifstream file(argv[1], std::ios::binary);
    if (!file) { std::cerr << "Erro: " << argv[1] << "\n"; return 1; }
    std::stringstream ss; ss << file.rdbuf();

    Lexer lexer(ss.str());
    auto tokens = lexer.tokenize();
    if (lexer.hasError()) { std::cerr << lexer.errorMessage() << "\n"; return 1; }

    Parser parser(std::move(tokens));
    auto prog = parser.parse_program();
    if (parser.hasError()) { std::cerr << "Sintaxe (linha " << parser.errorLine() << "): " << parser.errorMessage() << "\n"; return 1; }

    TypeChecker tc(prog.get());
    if (!tc.check()) { std::cerr << "Tipo (linha " << tc.errorLine() << "): " << tc.errorMessage() << "\n"; return 1; }

    std::cout << "OK: " << prog->algorithms.size() << " algoritmo(s), type check passou\n";
    return 0;
}
