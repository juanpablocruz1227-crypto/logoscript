#include "planus.hpp"
#include <iostream>

using namespace logos;

static int failures = 0;
static void check(const char* name, bool cond) {
    if (!cond) { std::cerr << "FAIL [" << name << "]\n"; failures++; }
    else std::cout << "PASS [" << name << "]\n";
}

int main() {
    std::string priv, pub, err;
    check("T01-keygen-ok", generate_keypair(priv, pub, err));
    check("T02-privkey-128hex", priv.size() == 128);
    check("T03-pubkey-64hex", pub.size() == 64);

    std::string priv2, pub2;
    generate_keypair(priv2, pub2, err);
    check("T04-keygen-distinto", priv != priv2 && pub != pub2);

    Planus p;
    p.program = "sample.logos";
    p.algorithms = 1;
    p.invariants = {"SI_DUBIUM_REJECTED", "DUBIUM_PHYSICUS_REJECTED", "TYPE_COMPATIBLE"};
    p.hash = compute_hash(p);
    p.signature = compute_signature(p, priv);

    check("T05-hash-64hex", p.hash.size() == 64);
    check("T06-sig-128hex", p.signature.size() == 128);
    check("T07-hash-deterministico", compute_hash(p) == p.hash);
    check("T08-sig-deterministico", compute_signature(p, priv) == p.signature);

    Planus p_tamp = p; p_tamp.program = "evil.logos";
    check("T09-hash-sensivel", compute_hash(p_tamp) != p.hash);
    check("T10-verify-ok", verify_signature(p, pub, err));

    Planus p_tamp2 = p; p_tamp2.program = "evil.logos";
    check("T11-verify-falha-conteudo", !verify_signature(p_tamp2, pub, err));

    Planus p_tamp3 = p;
    if (p_tamp3.signature.size() > 10) p_tamp3.signature[10] = (p_tamp3.signature[10] == 'a' ? 'b' : 'a');
    check("T12-verify-falha-assinatura", !verify_signature(p_tamp3, pub, err));
    check("T13-verify-falha-chave", !verify_signature(p, pub2, err));

    std::string text = serialize_planus(p);
    Planus p2; std::string derr;
    check("T14-roundtrip-ok", deserialize_planus(text, p2, derr));
    check("T15-roundtrip-program", p2.program == p.program);
    check("T16-roundtrip-hash", p2.hash == p.hash);
    check("T17-roundtrip-sig", p2.signature == p.signature);
    check("T18-validate-ok", validate_planus(p2, pub, err));

    Planus p_bad = p2;
    if (p_bad.hash.size() > 5) p_bad.hash[5] = (p_bad.hash[5] == '0' ? '1' : '0');
    check("T19-validate-falha-hash", !validate_planus(p_bad, pub, err));
    check("T20-validate-falha-chave", !validate_planus(p2, pub2, err));

    Planus p_old; std::string old_err;
    check("T21-rejeita-v0.1", !deserialize_planus("PLANUS v0.1\nprogram:x\n", p_old, old_err));

    std::cout << "\n===============================\n";
    if (failures == 0) { std::cout << "TODOS OS TESTES DE PLANUS v0.2 PASSARAM.\n"; return 0; }
    std::cout << failures << " FALHA(S).\n"; return 1;
}
