#include "planus.hpp"
#include <iostream>
#include <sstream>

using namespace logos;

static int failures = 0;

static void check(const char* name, bool cond) {
    if (!cond) { std::cerr << "FAIL [" << name << "]\n"; failures++; }
    else std::cout << "PASS [" << name << "]\n";
}

static Planus make_sample() {
    Planus p;
    p.program = "sample.logos";
    p.algorithms = 1;
    p.invariants = {"SI_DUBIUM_REJECTED", "DUBIUM_PHYSICUS_REJECTED", "TYPE_COMPATIBLE"};
    p.hash = compute_hash(p);
    p.signature = compute_signature(p);
    return p;
}

int main() {
    // T1: FNV-1a determinístico
    check("T1-fnv-deterministico", fnv1a("abc") == fnv1a("abc"));

    // T2: FNV-1a sensível a mudança
    check("T2-fnv-sensivel", fnv1a("abc") != fnv1a("abd"));

    // T3: hash do Planus determinístico
    Planus p = make_sample();
    check("T3-hash-deterministico", compute_hash(p) == compute_hash(p));

    // T4: assinatura derivada do hash
    check("T4-sig-contem-hash-prefix", p.signature.find("LOGOS-V0.1-") == 0);

    // T5: serialize/desserialize roundtrip
    std::string text = serialize_planus(p);
    Planus p2;
    std::string err;
    bool ok = deserialize_planus(text, p2, err);
    check("T5-roundtrip-ok", ok);
    check("T5-program", p2.program == p.program);
    check("T5-algorithms", p2.algorithms == p.algorithms);
    check("T5-invariants", p2.invariants == p.invariants);
    check("T5-hash", p2.hash == p.hash);
    check("T5-signature", p2.signature == p.signature);

    // T6: validate OK para Planus intacto
    std::string verr;
    check("T6-validate-ok", validate_planus(p2, verr));

    // T7: adulteração do program → hash quebra
    Planus tampered = p2;
    tampered.program = "evil.logos";
    std::string verr2;
    check("T7-detecta-program-adulterado", !validate_planus(tampered, verr2));

    // T8: adulteração do invariants → hash quebra
    Planus tampered2 = p2;
    tampered2.invariants[0] = "FAKE_INVARIANT";
    std::string verr3;
    check("T8-detecta-invariante-adulterada", !validate_planus(tampered2, verr3));

    // T9: assinatura adulterada → detectada
    Planus tampered3 = p2;
    tampered3.signature = "LOGOS-V0.1-DEADBEEFDEADBEEF";
    std::string verr4;
    check("T9-detecta-signature-adulterada", !validate_planus(tampered3, verr4));

    // T10: desserialização de header errado
    Planus dummy;
    std::string err5;
    check("T10-rejeita-header-errado",
          !deserialize_planus("PLANUS v9.9\nprogram:x\n", dummy, err5));

    // T11: serialização inclui todas as linhas obrigatórias
    check("T11-serialize-tem-header", text.find("PLANUS v0.1") != std::string::npos);
    check("T11-serialize-tem-hash", text.find("hash:") != std::string::npos);
    check("T11-serialize-tem-sig", text.find("signature:") != std::string::npos);

    std::cout << "\n===============================\n";
    if (failures == 0) { std::cout << "TODOS OS TESTES DE PLANUS PASSARAM.\n"; return 0; }
    std::cout << failures << " FALHA(S).\n"; return 1;
}
