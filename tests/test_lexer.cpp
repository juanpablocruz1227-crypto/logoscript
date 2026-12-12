#include "lexer.hpp"
#include <iostream>
#include <string>

static int failures = 0;

static void checkToken(const Token& t, TokenType expected,
                       const std::string& expectedLexeme, const char* testName) {
    if (t.type != expected) {
        std::cerr << "FAIL [" << testName << "]: tipo esperado "
                  << static_cast<int>(expected) << " recebido "
                  << static_cast<int>(t.type) << " (lexema: '"
                  << t.lexeme << "')" << std::endl;
        failures++;
    }
    if (t.lexeme != expectedLexeme) {
        std::cerr << "FAIL [" << testName << "]: lexema esperado '"
                  << expectedLexeme << "' recebido '" << t.lexeme << "'" << std::endl;
        failures++;
    }
}

static void test_programa_01() {
    const char* src =
        "ALGORITHMUS main() -> NICHIL\n"
        "INITIUM\n"
        "  SCRIBERE(\"Salve, mundus\")\n"
        "FINIS\n";
    Lexer lex(src);
    auto toks = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [P1]: " << lex.errorMessage() << "\n"; failures++; return; }
    checkToken(toks[0], TokenType::ALGORITHMUS, "ALGORITHMUS", "P1");
    checkToken(toks[1], TokenType::IDENT, "main", "P1");
    checkToken(toks[2], TokenType::LPAREN, "(", "P1");
    checkToken(toks[3], TokenType::RPAREN, ")", "P1");
    checkToken(toks[4], TokenType::ARROW, "->", "P1");
    checkToken(toks[5], TokenType::NICHIL, "NICHIL", "P1");
    std::cout << "PASS: Programa 1 (hello world)" << std::endl;
}

static void test_programa_02_dubium() {
    const char* src =
        "VARIABILIS leitura : DUBIUM := sensor.lege()\n"
        "SI leitura TUNC\n"
        "  SCRIBERE(\"ok\")\n"
        "FINIS_SI\n";
    Lexer lex(src);
    auto toks = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [P2]: " << lex.errorMessage() << "\n"; failures++; return; }
    checkToken(toks[0], TokenType::VARIABILIS, "VARIABILIS", "P2");
    checkToken(toks[1], TokenType::IDENT, "leitura", "P2");
    checkToken(toks[2], TokenType::COLON, ":", "P2");
    checkToken(toks[3], TokenType::DUBIUM, "DUBIUM", "P2");
    checkToken(toks[4], TokenType::ASSIGN, ":=", "P2");
    checkToken(toks[5], TokenType::IDENT, "sensor", "P2");
    checkToken(toks[6], TokenType::DOT, ".", "P2");
    checkToken(toks[7], TokenType::IDENT, "lege", "P2");
    checkToken(toks[8], TokenType::LPAREN, "(", "P2");
    checkToken(toks[9], TokenType::RPAREN, ")", "P2");
    std::cout << "PASS: Programa 2 (DUBIUM nao tratado)" << std::endl;
}

static void test_programa_03_decidere() {
    const char* src =
        "VARIABILIS leitura : DUBIUM := sensor.lege()\n"
        "VARIABILIS decisao : LOGICUS := DECIDERE_HUMANO(leitura, \"politica_sensor_v1\")\n"
        "SI decisao TUNC\n"
        "  APPARATUS.emitte(pulso)\n"
        "ALITER\n"
        "  SCRIBERE(\"bloqueado\")\n"
        "FINIS_SI\n";
    Lexer lex(src);
    auto toks = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [P3]: " << lex.errorMessage() << "\n"; failures++; return; }
    checkToken(toks[15], TokenType::DECIDERE_HUMANO, "DECIDERE_HUMANO", "P3");
    std::cout << "PASS: Programa 3 (DECIDERE_HUMANO)" << std::endl;
}

static void test_programa_04_and() {
    const char* src = "SI da \xE2\x88\xA7 db TUNC\n  APPARATUS.emitte(pulso)\nFINIS_SI\n";
    Lexer lex(src);
    auto toks = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [P4]: " << lex.errorMessage() << "\n"; failures++; return; }
    checkToken(toks[0], TokenType::SI, "SI", "P4");
    checkToken(toks[1], TokenType::IDENT, "da", "P4");
    checkToken(toks[2], TokenType::AND, "\xE2\x88\xA7", "P4");
    checkToken(toks[3], TokenType::IDENT, "db", "P4");
    checkToken(toks[4], TokenType::TUNC, "TUNC", "P4");
    std::cout << "PASS: Programa 4 (operador AND)" << std::endl;
}

static void test_programa_05_neq() {
    const char* src = "SI a \xE2\x89\xA0 b TUNC\n  MINA(\"sensores discordam\")\nFINIS_SI\n";
    Lexer lex(src);
    auto toks = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [P5]: " << lex.errorMessage() << "\n"; failures++; return; }
    checkToken(toks[2], TokenType::NEQ, "\xE2\x89\xA0", "P5");
    checkToken(toks[5], TokenType::MINA, "MINA", "P5");
    std::cout << "PASS: Programa 5 (operador NEQ, MINA)" << std::endl;
}

static void test_programa_06_loop() {
    const char* src =
        "PRO QUOQUE i IN 1..10 FACERE\n"
        "  VARIABILIS leitura : DUBIUM := sensor.lege()\n"
        "FINIS_PRO\n";
    Lexer lex(src);
    auto toks = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [P6]: " << lex.errorMessage() << "\n"; failures++; return; }
    checkToken(toks[0], TokenType::PRO, "PRO", "P6");
    checkToken(toks[1], TokenType::QUOQUE, "QUOQUE", "P6");
    checkToken(toks[2], TokenType::IDENT, "i", "P6");
    checkToken(toks[3], TokenType::IN, "IN", "P6");
    checkToken(toks[4], TokenType::NUMBER, "1", "P6");
    checkToken(toks[5], TokenType::DOTDOT, "..", "P6");
    checkToken(toks[6], TokenType::NUMBER, "10", "P6");
    checkToken(toks[7], TokenType::FACERE, "FACERE", "P6");
    std::cout << "PASS: Programa 6 (loop PRO QUOQUE, range ..)" << std::endl;
}

static void test_programa_07_or() {
    const char* src = "promittit result = DUBIUM \xE2\x88\xA8 result = VERUM \xE2\x88\xA8 result = FALSUM\n";
    Lexer lex(src);
    auto toks = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [P7]: " << lex.errorMessage() << "\n"; failures++; return; }
    checkToken(toks[0], TokenType::PROMITTIT, "promittit", "P7");
    checkToken(toks[3], TokenType::DUBIUM, "DUBIUM", "P7");
    checkToken(toks[4], TokenType::OR, "\xE2\x88\xA8", "P7");
    std::cout << "PASS: Programa 7 (operador OR, promittit)" << std::endl;
}

static void test_programa_08_ludere() {
    const char* src = "REDDERE LUDERE(profunditas=5, tempus_max=100ms, semen=42)\n";
    Lexer lex(src);
    auto toks = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [P8]: " << lex.errorMessage() << "\n"; failures++; return; }
    checkToken(toks[0], TokenType::REDDERE, "REDDERE", "P8");
    checkToken(toks[1], TokenType::LUDERE, "LUDERE", "P8");
    std::cout << "PASS: Programa 8 (LUDERE, 100ms como NUMBER+IDENT)" << std::endl;
}

static void test_programa_09_effectus() {
    const char* src =
        "ALGORITHMUS planeia() -> PLANUS\n"
        "  effectus SPECULATIVUS\n"
        "INITIUM\n"
        "  APPARATUS.emitte(pulso)\n"
        "  REDDERE plano_vazio()\n"
        "FINIS\n";
    Lexer lex(src);
    auto toks = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [P9]: " << lex.errorMessage() << "\n"; failures++; return; }
    checkToken(toks[6], TokenType::EFFECTUS, "effectus", "P9");
    checkToken(toks[7], TokenType::SPECULATIVUS, "SPECULATIVUS", "P9");
    std::cout << "PASS: Programa 9 (effectus, SPECULATIVUS)" << std::endl;
}

static void test_programa_10_purus() {
    const char* src =
        "ALGORITHMUS calcula() -> LOGICUS\n"
        "  effectus PURUS\n"
        "INITIUM\n"
        "  REDDERE DECIDERE_HUMANO(DUBIUM, \"pol_x\")\n"
        "FINIS\n";
    Lexer lex(src);
    auto toks = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [P10]: " << lex.errorMessage() << "\n"; failures++; return; }
    checkToken(toks[6], TokenType::EFFECTUS, "effectus", "P10");
    checkToken(toks[7], TokenType::PURUS, "PURUS", "P10");
    std::cout << "PASS: Programa 10 (PURUS)" << std::endl;
}

static void test_programa_11_mina() {
    const char* src = "MINA(\"teste de bloqueio\")\nSCRIBERE(\"nunca executa\")\n";
    Lexer lex(src);
    auto toks = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [P11]: " << lex.errorMessage() << "\n"; failures++; return; }
    checkToken(toks[0], TokenType::MINA, "MINA", "P11");
    checkToken(toks[1], TokenType::LPAREN, "(", "P11");
    checkToken(toks[2], TokenType::STRING, "\"teste de bloqueio\"", "P11");
    std::cout << "PASS: Programa 11 (MINA)" << std::endl;
}

static void test_programa_12_ident() {
    const char* src =
        "VARIABILIS d : LOGICUS := DECIDERE_HUMANO(sensor.lege(), \"politica_inexistente\")\n"
        "APLICA(d)\n";
    Lexer lex(src);
    auto toks = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [P12]: " << lex.errorMessage() << "\n"; failures++; return; }
    checkToken(toks[0], TokenType::VARIABILIS, "VARIABILIS", "P12");
    std::cout << "PASS: Programa 12 (politica como string livre)" << std::endl;
}

static void test_programa_13_puro() {
    const char* src =
        "VARIABILIS x : LOGICUS := sensor_booleano.lege()\n"
        "SI x TUNC\n"
        "  APPARATUS.emitte(pulso)\n"
        "FINIS_SI\n";
    Lexer lex(src);
    auto toks = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [P13]: " << lex.errorMessage() << "\n"; failures++; return; }
    checkToken(toks[0], TokenType::VARIABILIS, "VARIABILIS", "P13");
    checkToken(toks[3], TokenType::LOGICUS, "LOGICUS", "P13");
    std::cout << "PASS: Programa 13 (LOGICUS puro)" << std::endl;
}

static void test_programa_14_aninhado() {
    const char* src =
        "SI da TUNC\n"
        "  VARIABILIS b : DUBIUM := sensor_b.lege()\n"
        "  SI db TUNC\n"
        "    APPARATUS.emitte(pulso)\n"
        "  FINIS_SI\n"
        "FINIS_SI\n";
    Lexer lex(src);
    auto toks = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [P14]: " << lex.errorMessage() << "\n"; failures++; return; }
    std::cout << "PASS: Programa 14 (SI aninhado)" << std::endl;
}

static void test_programa_15_integracao() {
    const char* src =
        "ALGORITHMUS main() -> NICHIL\n"
        "INITIUM\n"
        "  VARIABILIS leitura : DUBIUM := sensor.lege()\n"
        "  VARIABILIS plano : DUBIUM := LUDERE(profunditas=5, tempus_max=100ms, semen=42)\n"
        "  VARIABILIS ok_leitura : LOGICUS := DECIDERE_HUMANO(leitura, \"pol_leitura_v1\")\n"
        "  VARIABILIS ok_plano : LOGICUS := DECIDERE_HUMANO(plano, \"pol_plano_v1\")\n"
        "  SI ok_leitura \xE2\x88\xA7 ok_plano TUNC\n"
        "    APPARATUS.executa(plano)\n"
        "  ALITER\n"
        "    MINA(\"decisao_negada\")\n"
        "  FINIS_SI\n"
        "FINIS\n";
    Lexer lex(src);
    auto toks = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [P15]: " << lex.errorMessage() << "\n"; failures++; return; }
    std::cout << "PASS: Programa 15 (integracao completa, " << toks.size() << " tokens)" << std::endl;
}

static void test_unicode_all() {
    const char* src = "a \xE2\x88\xA7 b \xE2\x88\xA8 c \xE2\x89\xA0 d \xE2\x86\x92 e \xE2\x89\xA4 f \xE2\x89\xA5 g \xC2\xACh";
    Lexer lex(src);
    auto toks = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [unicode]: " << lex.errorMessage() << "\n"; failures++; return; }
    checkToken(toks[1],  TokenType::AND,   "\xE2\x88\xA7", "unicode");
    checkToken(toks[3],  TokenType::OR,    "\xE2\x88\xA8", "unicode");
    checkToken(toks[5],  TokenType::NEQ,   "\xE2\x89\xA0", "unicode");
    checkToken(toks[7],  TokenType::ARROW, "\xE2\x86\x92", "unicode");
    checkToken(toks[9],  TokenType::LE,    "\xE2\x89\xA4", "unicode");
    checkToken(toks[11], TokenType::GE,    "\xE2\x89\xA5", "unicode");
    checkToken(toks[13], TokenType::NOT,   "\xC2\xAC",     "unicode");
    std::cout << "PASS: operadores unicode (AND OR NEQ ARROW LE GE NOT)" << std::endl;
}

static void test_comentario() {
    const char* src = "(* isto e um comentario *)\nSCRIBERE(\"ok\")\n";
    Lexer lex(src);
    auto toks = lex.tokenize();
    if (lex.hasError()) { std::cerr << "FAIL [comentario]: " << lex.errorMessage() << "\n"; failures++; return; }
    checkToken(toks[0], TokenType::SCRIBERE, "SCRIBERE", "comentario");
    std::cout << "PASS: comentario (* ... *)" << std::endl;
}

static void test_erro_string_nao_terminada() {
    const char* src = "SCRIBERE(\"sem fim\n";
    Lexer lex(src);
    lex.tokenize();
    if (!lex.hasError()) {
        std::cerr << "FAIL [erro-string]: esperava erro, nao houve" << std::endl;
        failures++;
        return;
    }
    std::cout << "PASS: string nao terminada detectada (" << lex.errorMessage() << ")" << std::endl;
}

static void test_erro_caractere() {
    const char* src = "SCRIBERE(@)\n";
    Lexer lex(src);
    lex.tokenize();
    if (!lex.hasError()) {
        std::cerr << "FAIL [erro-caractere]: esperava erro, nao houve" << std::endl;
        failures++;
        return;
    }
    std::cout << "PASS: caractere inesperado detectado (" << lex.errorMessage() << ")" << std::endl;
}

int main() {
    test_programa_01();
    test_programa_02_dubium();
    test_programa_03_decidere();
    test_programa_04_and();
    test_programa_05_neq();
    test_programa_06_loop();
    test_programa_07_or();
    test_programa_08_ludere();
    test_programa_09_effectus();
    test_programa_10_purus();
    test_programa_11_mina();
    test_programa_12_ident();
    test_programa_13_puro();
    test_programa_14_aninhado();
    test_programa_15_integracao();
    test_unicode_all();
    test_comentario();
    test_erro_string_nao_terminada();
    test_erro_caractere();

    std::cout << "\n===============================" << std::endl;
    if (failures == 0) {
        std::cout << "TODOS OS TESTES PASSARAM." << std::endl;
        return 0;
    } else {
        std::cout << failures << " FALHA(S) DETECTADA(S)." << std::endl;
        return 1;
    }
}
