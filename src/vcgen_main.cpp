#include "lexer.hpp"
#include "parser.hpp"
#include "typechecker.hpp"
#include "planus.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace logos;

static std::string read_file(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::stringstream ss; ss << f.rdbuf();
    return ss.str();
}

int main(int argc, char** argv) {
    if (argc < 4) { std::cerr << "Uso: " << argv[0] << " <arq.logos> -o <saida.planus> --key <priv.key>\n"; return 1; }
    std::string input = argv[1], output, key_path;
    for (int i = 2; i < argc; i++) {
        if (std::string(argv[i]) == "-o" && i + 1 < argc) output = argv[++i];
        else if (std::string(argv[i]) == "--key" && i + 1 < argc) key_path = argv[++i];
    }
    if (output.empty() || key_path.empty()) { std::cerr << "Faltando -o ou --key\n"; return 1; }

    std::string source = read_file(input);
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    if (lexer.hasError()) { std::cerr << "LEX: " << lexer.errorMessage() << "\n"; return 1; }

    Parser parser(std::move(tokens));
    auto prog = parser.parse_program();
    if (parser.hasError()) { std::cerr << "PARSE: " << parser.errorMessage() << "\n"; return 1; }

    TypeChecker tc(prog.get());
    if (!tc.check()) { std::cerr << "TYPE: " << tc.errorMessage() << "\n"; return 1; }

    std::string private_key_hex;
    { std::ifstream kf(key_path); if (!kf) { std::cerr << "Erro: " << key_path << "\n"; return 1; } std::getline(kf, private_key_hex); }

    Planus p;
    p.program = input;
    p.algorithms = (int)prog->algorithms.size();
    p.invariants = {"SI_DUBIUM_REJECTED", "DUBIUM_PHYSICUS_REJECTED", "TYPE_COMPATIBLE"};
    p.hash = compute_hash(p);
    p.signature = compute_signature(p, private_key_hex);
    if (p.signature.empty()) { std::cerr << "Erro ao assinar\n"; return 1; }

    std::ofstream out(output); out << serialize_planus(p); out.close();
    std::cout << "PLANUS v0.2 gerado: " << output << "\n  hash: " << p.hash << "\n  signature: " << p.signature.substr(0, 32) << "...\n";
    return 0;
}
