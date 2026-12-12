#include "planus.hpp"
#include <sstream>
#include <iomanip>

namespace logos {

uint64_t fnv1a(const std::string& data) {
    uint64_t h = 1469598103934665603ULL;
    for (unsigned char c : data) {
        h ^= c;
        h *= 1099511628211ULL;
    }
    return h;
}

std::string canonical_content(const Planus& p) {
    std::ostringstream os;
    os << "program:" << p.program << "\n";
    os << "algorithms:" << p.algorithms << "\n";
    for (auto& inv : p.invariants) os << "invariant:" << inv << "\n";
    return os.str();
}

uint64_t compute_hash(const Planus& p) {
    return fnv1a(canonical_content(p));
}

std::string compute_signature(const Planus& p) {
    uint64_t h = compute_hash(p);
    std::ostringstream os;
    os << "LOGOS-V0.1-" << std::hex << std::setw(16) << std::setfill('0') << h;
    return os.str();
}

std::string serialize_planus(const Planus& p) {
    std::ostringstream os;
    os << "PLANUS v0.1\n";
    os << "program:" << p.program << "\n";
    os << "algorithms:" << p.algorithms << "\n";
    for (auto& inv : p.invariants) os << "invariant:" << inv << "\n";
    os << "hash:" << std::hex << std::setw(16) << std::setfill('0') << p.hash << std::dec << "\n";
    os << "signature:" << p.signature << "\n";
    return os.str();
}

bool deserialize_planus(const std::string& text, Planus& out, std::string& err) {
    std::istringstream is(text);
    std::string line;
    bool got_header = false;
    bool got_hash = false;
    bool got_sig = false;

    while (std::getline(is, line)) {
        if (line.empty()) continue;
        if (!got_header) {
            if (line != "PLANUS v0.1") { err = "header invalido: " + line; return false; }
            got_header = true;
            continue;
        }
        auto pos = line.find(':');
        if (pos == std::string::npos) { err = "linha sem ':': " + line; return false; }
        std::string key = line.substr(0, pos);
        std::string val = line.substr(pos + 1);
        if (key == "program") out.program = val;
        else if (key == "algorithms") out.algorithms = std::stoi(val);
        else if (key == "invariant") out.invariants.push_back(val);
        else if (key == "hash") { out.hash = std::stoull(val, nullptr, 16); got_hash = true; }
        else if (key == "signature") { out.signature = val; got_sig = true; }
        else { err = "chave desconhecida: " + key; return false; }
    }
    if (!got_header) { err = "header ausente"; return false; }
    if (!got_hash) { err = "hash ausente"; return false; }
    if (!got_sig) { err = "signature ausente"; return false; }
    return true;
}

bool validate_planus(const Planus& p, std::string& err) {
    uint64_t expected = compute_hash(p);
    if (expected != p.hash) {
        std::ostringstream os;
        os << "hash invalido: esperado " << std::hex << expected
           << ", encontrado " << p.hash;
        err = os.str();
        return false;
    }
    std::string expected_sig = compute_signature(p);
    if (expected_sig != p.signature) {
        err = "assinatura invalida: esperado '" + expected_sig + "', encontrado '" + p.signature + "'";
        return false;
    }
    return true;
}

}
