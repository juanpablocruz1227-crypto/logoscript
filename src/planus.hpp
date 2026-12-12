#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace logos {

struct Planus {
    std::string program;
    int algorithms = 0;
    std::vector<std::string> invariants;
    uint64_t hash = 0;
    std::string signature;
};

// FNV-1a 64-bit (v0.1 — v0.2 troca por SHA-256)
uint64_t fnv1a(const std::string& data);

// Serializa o conteúdo assinável (program + algorithms + invariants)
std::string canonical_content(const Planus& p);

// Gera hash do conteúdo canônico
uint64_t compute_hash(const Planus& p);

// Assinatura fake v0.1
std::string compute_signature(const Planus& p);

// Serializa para texto (arquivo .planus)
std::string serialize_planus(const Planus& p);

// Desserializa de texto. Retorna false se malformado.
bool deserialize_planus(const std::string& text, Planus& out, std::string& err);

// Valida hash + assinatura. Retorna false com motivo em err.
bool validate_planus(const Planus& p, std::string& err);

}
