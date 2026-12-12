#include "lexer.hpp"
#include "parser.hpp"
#include "typechecker.hpp"
#include "planus.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace logos;

int main(int argc, char** argv) {
    if (argc < 3 || std::string(argv[2]) != "-o" || argc < 4) {
        std::cerr << "Uso: " << argv[0] << " <arquivo.logos> -o <saida.planus>\n";
        return 1;
    }
    std::string input = argv[1], output = argv[3];

    std::ifstream file(input, std::ios::binary);
    if (!file) { std::cerr << "Erro: nao abriu " << input << "\n"; return 1; }
    std::stringstream ss; ss << file.rdbuf();
    std::string source = ss.str();

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    if (lexer.hasError()) { std::cerr << "LEX: " << lexer.errorMessage() << "\n"; return 1; }

    Parser parser(std::move(tokens));
    auto prog = parser.parse_program();
    if (parser.hasError()) { std::cerr << "PARSE: " << parser.errorMessage() << "\n"; return 1; }

    TypeChecker tc(prog.get());
    if (!tc.check()) { std::cerr << "TYPE: " << tc.errorMessage() << "\n"; return 1; }

    Planus p;
    p.program = input;
    p.algorithms = (int)prog->algorithms.size();
    p.invariants.push_back("SI_DUBIUM_REJECTED");
    p.invariants.push_back("DUBIUM_PHYSICUS_REJECTED");
    p.invariants.push_back("TYPE_COMPATIBLE");
    p.hash = compute_hash(p);
    p.signature = compute_signature(p);

    std::ofstream out(output);
    if (!out) { std::cerr << "Erro: nao criou " << output << "\n"; return 1; }
    out << serialize_planus(p);
    out.close();

    std::cout << "PLANUS gerado: " << output << "\n";
    std::cout << "  program: " << p.program << "\n";
    std::cout << "  invariants: " << p.invariants.size() << "\n";
    std::cout << "  hash: " << std::hex << p.hash << std::dec << "\n";
    std::cout << "  signature: " << p.signature << "\n";
    return 0;
}
