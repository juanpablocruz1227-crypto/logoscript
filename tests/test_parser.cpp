#include "lexer.hpp"
#include "parser.hpp"
#include "ast.hpp"
#include <iostream>
#include <string>

using namespace logos;

static int failures = 0;

static void test_parse(const char* name, const std::string& src) {
    Lexer lex(src);
    auto tokens = lex.tokenize();
    if (lex.hasError()) {
        std::cerr << "FAIL [" << name << "]: erro lexico: " << lex.errorMessage() << "\n";
        failures++;
        return;
    }
    Parser parser(std::move(tokens));
    auto prog = parser.parse_program();
    if (parser.hasError()) {
        std::cerr << "FAIL [" << name << "]: erro sintatico: " << parser.errorMessage() << "\n";
        failures++;
        return;
    }
    if (!prog || prog->algorithms.empty()) {
        std::cerr << "FAIL [" << name << "]: AST vazia\n";
        failures++;
        return;
    }
    std::cout << "PASS [" << name << "]: " << prog->algorithms.size() << " algoritmo(s)\n";
}

int main() {
    test_parse("P1", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  SCRIBERE("Salve, mundus")
FINIS)");

    test_parse("P2", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  VARIABILIS leitura : DUBIUM := sensor.lege()
  SI leitura TUNC
    SCRIBERE("ok")
  FINIS_SI
FINIS)");

    test_parse("P3", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  VARIABILIS leitura : DUBIUM := sensor.lege()
  VARIABILIS decisao : LOGICUS := DECIDERE_HUMANO(leitura, "politica_sensor_v1")
  SI decisao TUNC
    APPARATUS.emitte(pulso)
  ALITER
    SCRIBERE("bloqueado")
  FINIS_SI
FINIS)");

    test_parse("P4", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  SI da ∧ db TUNC
    APPARATUS.emitte(pulso)
  FINIS_SI
FINIS)");

    test_parse("P5", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  SI a ≠ b TUNC
    MINA("sensores discordam")
  FINIS_SI
FINIS)");

    test_parse("P6", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  PRO QUOQUE i IN 1..10 FACERE
    VARIABILIS leitura : DUBIUM := sensor.lege()
  FINIS_PRO
FINIS)");

    test_parse("P7", R"(ALGORITHMUS le_sensor() -> DUBIUM
  promittit result = DUBIUM ∨ result = VERUM ∨ result = FALSUM
INITIUM
  REDDERE sensor.lege()
FINIS)");

    test_parse("P8", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  REDDERE LUDERE(profunditas=5, tempus_max=100ms, semen=42)
FINIS)");

    test_parse("P9", R"(ALGORITHMUS planeia() -> PLANUS
  effectus SPECULATIVUS
INITIUM
  APPARATUS.emitte(pulso)
  REDDERE plano_vazio()
FINIS)");

    test_parse("P10", R"(ALGORITHMUS calcula() -> LOGICUS
  effectus PURUS
INITIUM
  REDDERE DECIDERE_HUMANO(DUBIUM, "pol_x")
FINIS)");

    test_parse("P11", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  MINA("teste de bloqueio")
  SCRIBERE("nunca executa")
FINIS)");

    test_parse("P12", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  VARIABILIS d : LOGICUS := DECIDERE_HUMANO(sensor.lege(), "politica_inexistente")
  APLICA(d)
FINIS)");

    test_parse("P13", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  VARIABILIS x : LOGICUS := sensor_booleano.lege()
  SI x TUNC
    APPARATUS.emitte(pulso)
  FINIS_SI
FINIS)");

    test_parse("P14", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  SI da TUNC
    VARIABILIS b : DUBIUM := sensor_b.lege()
    SI db TUNC
      APPARATUS.emitte(pulso)
    FINIS_SI
  FINIS_SI
FINIS)");

    test_parse("P15", R"(ALGORITHMUS main() -> NICHIL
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

    test_parse("si-aninhado", R"(ALGORITHMUS main() -> NICHIL
INITIUM
  SI VERUM TUNC
    SI FALSUM TUNC
      SCRIBERE("a")
    ALITER
      SCRIBERE("b")
    FINIS_SI
  FINIS_SI
FINIS)");

    test_parse("params+contratos", R"(ALGORITHMUS soma(a : NUMERUS, b : NUMERUS) -> NUMERUS
  requirit a > 0
  promittit result > 0
INITIUM
  REDDERE a
FINIS)");

    std::cout << "\n===============================\n";
    if (failures == 0) {
        std::cout << "TODOS OS TESTES DE PARSER PASSARAM.\n";
        return 0;
    }
    std::cout << failures << " FALHA(S).\n";
    return 1;
}
