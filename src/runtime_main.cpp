#include "planus.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace logos;

int main(int argc, char** argv) {
    if (argc < 3) { std::cerr << "Uso: " << argv[0] << " <arq.planus> --pubkey <pub.key>\n"; return 1; }
    std::string input = argv[1], pubkey_path;
    for (int i = 2; i < argc; i++) {
        if (std::string(argv[i]) == "--pubkey" && i + 1 < argc) pubkey_path = argv[++i];
    }
    if (pubkey_path.empty()) { std::cerr << "Faltando --pubkey\n"; return 1; }

    std::ifstream file(input, std::ios::binary);
    if (!file) { std::cerr << "Erro: " << input << "\n"; return 1; }
    std::stringstream ss; ss << file.rdbuf();

    std::string public_key_hex;
    { std::ifstream kf(pubkey_path); if (!kf) { std::cerr << "Erro: " << pubkey_path << "\n"; return 1; } std::getline(kf, public_key_hex); }

    Planus p; std::string err;
    if (!deserialize_planus(ss.str(), p, err)) { std::cerr << "MINA: planus malformado: " << err << "\n"; return 1; }
    if (!validate_planus(p, public_key_hex, err)) { std::cerr << "MINA: planus invalido: " << err << "\n"; return 1; }

    std::cout << "OK: planus valido\n  program: " << p.program << "\n  algorithms: " << p.algorithms << "\n  hash: " << p.hash << "\nExecucao autorizada.\n";
    return 0;
}
