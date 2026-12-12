#include "lexer.hpp"
#include "parser.hpp"
#include "typechecker.hpp"
#include <iostream>
#include <string>

using namespace logos;

static int failures = 0;

static void test_pass(const char* name, const std::string& src) {
    Lexer lex(src);
    auto tokens = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [" << name << "]: lex: " << lex.errorMessage() << "\n"; failures++; return; }
    Parser parser(std::move(tokens));
    auto prog = parser.parse_program();
    if (parser.hasError()) { std::cerr << "FAIL [" << name << "]: parse: " << parser.errorMessage() << "\n"; failures++; return; }
    TypeChecker tc(prog.get());
    if (!tc.check()) {
        std::cerr << "FAIL [" << name << "]: esperava PASS, mas rejeitou: " << tc.errorMessage() << "\n";
        failures++; return;
    }
    std::cout << "PASS [" << name << "]: aceito\n";
}

static void test_fail_type(const char* name, const std::string& src, const char* expected_substr) {
    Lexer lex(src);
    auto tokens = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [" << name << "]: lex inesperado: " << lex.errorMessage() << "\n"; failures++; return; }
    Parser parser(std::move(tokens));
    auto prog = parser.parse_program();
    if (parser.hasError()) { std::cerr << "FAIL [" << name << "]: parse inesperado: " << parser.errorMessage() << "\n"; failures++; return; }
    TypeChecker tc(prog.get());
    if (tc.check()) {
        std::cerr << "FAIL [" << name << "]: esperava REJEITAR, mas aceitou\n";
        failures++; return;
    }
    if (std::string(tc.errorMessage()).find(expected_substr) == std::string::npos) {
        std::cerr << "FAIL [" << name << "]: mensagem nao contem '" << expected_substr << "': " << tc.errorMessage() << "\n";
        failures++; return;
    }
    std::cout << "PASS [" << name << "]: rejeitado -> " << tc.errorMessage() << "\n";
}

int main() {
    test_pass("P1-hello", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  SCRIBERE("Salve, mundus")
FINIS)");

    test_fail_type("P2-SI-DUBIUM", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  VARIABILIS leitura : DUBIUM := sensor.lege()
  SI leitura TUNC
    SCRIBERE("ok")
  FINIS_SI
FINIS)", "DUBIUM");

    test_pass("P3-DECIDERE", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  VARIABILIS leitura : DUBIUM := sensor.lege()
  VARIABILIS decisao : LOGICUS := DECIDERE_HUMANO(leitura, "politica_sensor_v1")
  SI decisao TUNC
    APPARATUS.emitte(pulso)
  ALITER
    SCRIBERE("bloqueado")
  FINIS_SI
FINIS)");

    test_pass("P4-AND-unknown", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  SI da ∧ db TUNC
    APPARATUS.emitte(pulso)
  FINIS_SI
FINIS)");

    test_pass("P5-NEQ-unknown", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  SI a ≠ b TUNC
    MINA("sensores discordam")
  FINIS_SI
FINIS)");

    test_fail_type("P6-DUBIUM-PHYSICUS-loop", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  PRO QUOQUE i IN 1..10 FACERE
    VARIABILIS leitura : DUBIUM := sensor.lege()
    APPARATUS.emitte(pulso_baseado_em(leitura))
  FINIS_PRO
FINIS)", "DUBIUM");

    test_pass("P7-reddere-dubium", R"(ALGORITHMUS le_sensor() -> DUBIUM
  promittit result = DUBIUM ∨ result = VERUM ∨ result = FALSUM
INITIUM
  REDDERE sensor.lege()
FINIS)");

    test_pass("P8-LUDERE", R"(ALGORITHMUS main() -> DUBIUM
INITIUM
  REDDERE LUDERE(profunditas=5, tempus_max=100ms, semen=42)
FINIS)");

    test_pass("P10-PURUS-DECIDERE", R"(ALGORITHMUS calcula() -> LOGICUS
  effectus PURUS
INITIUM
  REDDERE DECIDERE_HUMANO(DUBIUM, "pol_x")
FINIS)");

    test_pass("P11-MINA", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  MINA("teste de bloqueio")
  SCRIBERE("nunca executa")
FINIS)");

    test_pass("P13-LOGICUS-puro", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  VARIABILIS x : LOGICUS := sensor_booleano.lege()
  SI x TUNC
    APPARATUS.emitte(pulso)
  FINIS_SI
FINIS)");

    test_pass("P14-aninhado", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  SI da TUNC
    VARIABILIS b : DUBIUM := sensor_b.lege()
    SI db TUNC
      APPARATUS.emitte(pulso)
    FINIS_SI
  FINIS_SI
FINIS)");

    test_pass("P15-integracao", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  VARIABILIS leitura : DUBIUM := sensor.lege()
  VARIABILIS plano : DUBIUM := LUDERE(profunditas=5, tempus_max=100ms, semen=42)
  VARIABILIS ok_leitura : LOGICUS := DECIDERE_HUMANO(leitura, "pol_leitura_v1")
  VARIABILIS ok_plano : LOGICUS := DECIDERE_HUMANO(plano, "pol_plano_v1")
  SI ok_leitura ∧ ok_plano TUNC
    APPARATUS.executa(plano)
  ALITER
    MINA("decisao_negada")
  FINIS_SI
FINIS)");

    test_fail_type("tipo-incompativel", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  VARIABILIS x : LOGICUS := 5
FINIS)", "incompativel");

    std::cout << "\n===============================\n";
    if (failures == 0) {
        std::cout << "TODOS OS TESTES DE TYPE CHECKER PASSARAM.\n";
        return 0;
    }
    std::cout << failures << " FALHA(S).\n";
    return 1;
}
