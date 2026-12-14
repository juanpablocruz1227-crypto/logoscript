#pragma once
#include <string>
#include <vector>

namespace logos {

struct Planus {
    std::string program;
    int algorithms = 0;
    std::vector<std::string> invariants;
    std::string hash;
    std::string signature;
};

std::string canonical_content(const Planus& p);
std::string compute_hash(const Planus& p);
std::string compute_signature(const Planus& p, const std::string& private_key_hex);
bool verify_signature(const Planus& p, const std::string& public_key_hex, std::string& err);
bool generate_keypair(std::string& priv_hex, std::string& pub_hex, std::string& err);
std::string serialize_planus(const Planus& p);
bool deserialize_planus(const std::string& text, Planus& out, std::string& err);
bool validate_planus(const Planus& p, const std::string& public_key_hex, std::string& err);

}
