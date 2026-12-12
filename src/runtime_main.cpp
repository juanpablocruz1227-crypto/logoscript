#include "planus.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace logos;

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Uso: " << argv[0] << " <arquivo.planus>\n";
        return 1;
    }
    std::string input = argv[1];
    std::ifstream file(input, std::ios::binary);
    if (!file) { std::cerr << "Erro: nao abriu " << input << "\n"; return 1; }
    std::stringstream ss; ss << file.rdbuf();
    std::string text = ss.str();

    Planus p;
    std::string err;
    if (!deserialize_planus(text, p, err)) {
        std::cerr << "MINA: planus malformado: " << err << "\n";
        return 1;
    }
    if (!validate_planus(p, err)) {
        std::cerr << "MINA: planus invalido: " << err << "\n";
        return 1;
    }

    std::cout << "OK: planus valido\n";
    std::cout << "  program: " << p.program << "\n";
    std::cout << "  algorithms: " << p.algorithms << "\n";
    std::cout << "  invariants: " << p.invariants.size() << "\n";
    std::cout << "  hash: " << std::hex << p.hash << std::dec << "\n";
    std::cout << "  signature: " << p.signature << "\n";
    std::cout << "Execucao autorizada.\n";
    return 0;
}
