#include "planus.hpp"
#include <sodium.h>
#include <sstream>

namespace logos {

std::string canonical_content(const Planus& p) {
    std::ostringstream os;
    os << "program:" << p.program << "\n";
    os << "algorithms:" << p.algorithms << "\n";
    for (auto& inv : p.invariants) os << "invariant:" << inv << "\n";
    return os.str();
}

std::string compute_hash(const Planus& p) {
    if (sodium_init() < 0) return "";
    std::string content = canonical_content(p);
    unsigned char digest[crypto_hash_sha256_BYTES];
    crypto_hash_sha256(digest, (const unsigned char*)content.data(), content.size());
    char hex[crypto_hash_sha256_BYTES * 2 + 1];
    sodium_bin2hex(hex, sizeof(hex), digest, sizeof(digest));
    return std::string(hex);
}

std::string compute_signature(const Planus& p, const std::string& private_key_hex) {
    if (sodium_init() < 0) return "";
    unsigned char sk[crypto_sign_SECRETKEYBYTES];
    if (sodium_hex2bin(sk, sizeof(sk), private_key_hex.c_str(), private_key_hex.size(), NULL, NULL, NULL) != 0) return "";
    std::string content = canonical_content(p);
    unsigned char sig[crypto_sign_BYTES];
    unsigned long long siglen = 0;
    if (crypto_sign_detached(sig, &siglen, (const unsigned char*)content.data(), content.size(), sk) != 0) return "";
    char hex[crypto_sign_BYTES * 2 + 1];
    sodium_bin2hex(hex, sizeof(hex), sig, siglen);
    return std::string(hex);
}

bool verify_signature(const Planus& p, const std::string& public_key_hex, std::string& err) {
    if (sodium_init() < 0) { err = "sodium_init failed"; return false; }
    unsigned char pk[crypto_sign_PUBLICKEYBYTES];
    if (sodium_hex2bin(pk, sizeof(pk), public_key_hex.c_str(), public_key_hex.size(), NULL, NULL, NULL) != 0) {
        err = "public key hex invalido"; return false;
    }
    unsigned char sig[crypto_sign_BYTES];
    if (sodium_hex2bin(sig, sizeof(sig), p.signature.c_str(), p.signature.size(), NULL, NULL, NULL) != 0) {
        err = "signature hex invalido"; return false;
    }
    std::string content = canonical_content(p);
    if (crypto_sign_verify_detached(sig, (const unsigned char*)content.data(), content.size(), pk) != 0) {
        err = "assinatura invalida (chave errada ou arquivo adulterado)"; return false;
    }
    return true;
}

bool generate_keypair(std::string& priv_hex, std::string& pub_hex, std::string& err) {
    if (sodium_init() < 0) { err = "sodium_init failed"; return false; }
    unsigned char pk[crypto_sign_PUBLICKEYBYTES];
    unsigned char sk[crypto_sign_SECRETKEYBYTES];
    if (crypto_sign_keypair(pk, sk) != 0) { err = "keypair failed"; return false; }
    char pk_hex[crypto_sign_PUBLICKEYBYTES * 2 + 1];
    char sk_hex[crypto_sign_SECRETKEYBYTES * 2 + 1];
    sodium_bin2hex(pk_hex, sizeof(pk_hex), pk, sizeof(pk));
    sodium_bin2hex(sk_hex, sizeof(sk_hex), sk, sizeof(sk));
    priv_hex = sk_hex;
    pub_hex = pk_hex;
    return true;
}

std::string serialize_planus(const Planus& p) {
    std::ostringstream os;
    os << "PLANUS v0.2\n";
    os << "program:" << p.program << "\n";
    os << "algorithms:" << p.algorithms << "\n";
    for (auto& inv : p.invariants) os << "invariant:" << inv << "\n";
    os << "hash:" << p.hash << "\n";
    os << "signature:" << p.signature << "\n";
    return os.str();
}

bool deserialize_planus(const std::string& text, Planus& out, std::string& err) {
    std::istringstream is(text);
    std::string line;
    bool got_header = false, got_hash = false, got_sig = false;
    while (std::getline(is, line)) {
        if (line.empty()) continue;
        if (!got_header) {
            if (line != "PLANUS v0.2") { err = "header invalido: " + line; return false; }
            got_header = true; continue;
        }
        auto pos = line.find(':');
        if (pos == std::string::npos) { err = "linha sem ':': " + line; return false; }
        std::string key = line.substr(0, pos);
        std::string val = line.substr(pos + 1);
        if (key == "program") out.program = val;
        else if (key == "algorithms") out.algorithms = std::stoi(val);
        else if (key == "invariant") out.invariants.push_back(val);
        else if (key == "hash") { out.hash = val; got_hash = true; }
        else if (key == "signature") { out.signature = val; got_sig = true; }
        else { err = "chave desconhecida: " + key; return false; }
    }
    if (!got_header) { err = "header ausente"; return false; }
    if (!got_hash) { err = "hash ausente"; return false; }
    if (!got_sig) { err = "signature ausente"; return false; }
    return true;
}

bool validate_planus(const Planus& p, const std::string& public_key_hex, std::string& err) {
    std::string expected = compute_hash(p);
    if (expected.empty()) { err = "falha ao computar hash"; return false; }
    if (expected != p.hash) { err = "hash invalido: esperado " + expected + ", encontrado " + p.hash; return false; }
    return verify_signature(p, public_key_hex, err);
}

}
