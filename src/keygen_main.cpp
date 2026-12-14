#include "planus.hpp"
#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
    if (argc < 3) { std::cerr << "Uso: " << argv[0] << " <priv.key> <pub.key>\n"; return 1; }
    std::string priv_hex, pub_hex, err;
    if (!logos::generate_keypair(priv_hex, pub_hex, err)) { std::cerr << "Erro: " << err << "\n"; return 1; }
    std::ofstream pf(argv[1]); pf << priv_hex << "\n"; pf.close();
    std::ofstream pubf(argv[2]); pubf << pub_hex << "\n"; pubf.close();
    std::cout << "Chaves geradas:\n  private: " << argv[1] << "\n  public:  " << argv[2] << "\n";
    return 0;
}
