# LOGOScript

> Linguagem experimental para a era do código gerado por IA.

**Problema:** LLMs escrevem código que parece correto mas tem bugs sutis.
Em sistemas críticos, esses bugs são perigosos.

**Hipótese:** se código precisa passar por verificação formal **antes de
compilar** — com tipos de incerteza nativos (`VERUM`/`FALSUM`/`DUBIUM`) e
artefatos assinados (proof-carrying code) — então código gerado por IA se
torna confiável por construção.

**Hoje:** walking skeleton funcional. Proof-carrying code demonstrado end-to-end.

---

## Testar em 30 segundos

    git clone https://github.com/juanpablocruz1227-crypto/logoscript
    cd logoscript
    make test

71 testes, 5 componentes, pipeline completo.

## O que funciona

Pipeline: `.logos` → Lexer → Parser → TypeChecker → VCGen → `.planus` assinado → Runtime

- **Lexer** — tokenização, unicode (`∧ ∨ ¬ ≠ ≤ ≥`), comentários `(* *)`, erros com linha/coluna
- **Parser** — AST via descida recursiva, 15+ construções
- **Type checker** — 4 invariantes em compile time:
  1. `SI DUBIUM` → erro
  2. `DUBIUM` em `PHYSICUS` sem `DECIDERE` → erro
  3. Tipo incompatível → erro
  4. `DECIDERE_HUMANO` malformado → erro
- **VCGen** — emite `.planus` com hash + assinatura
- **Runtime** — valida `.planus`, **recusa** executar se adulterado

**71 testes** (19 lexer + 17 parser + 14 type checker + 18 planus).

## Exemplo

    ALGORITHMUS main() -> NICHIL
    INITIUM
      VARIABILIS leitura : DUBIUM := sensor.lege()
      VARIABILIS decisao : LOGICUS := DECIDERE_HUMANO(leitura, "pol_v1")
      SI decisao TUNC
        APPARATUS.emitte(pulso)
      FINIS_SI
    FINIS

`SI leitura` (sem `DECIDERE`) **não compila**:
`SI exige LOGICUS, recebeu DUBIUM (use DECIDERE_HUMANO)`.

## O que NÃO funciona (limitações honestas)

- Hash **FNV-1a** em vez de SHA-256 (não-criptográfico)
- **Assinatura fake** derivada do próprio hash
- **VCGen** só carimba invariantes; não gera condições de verificação (sem Z3)
- **Runtime não executa** programas; só valida metadata
- **Sem LLVM**, sem LUDERE, sem MEMORARE, sem sistema de efeitos
- **Não controla hardware**

## Por que isso importa para LLMs

1. **Verificação > testes.** LLMs passam em testes que os programadores escreveram para o caso original. Verificação formal prova para **todos** os caminhos.
2. **`DUBIUM` como tipo nativo** modela incerteza — natureza de LLMs e sensores.
3. **Artefatos assinados** permitem runtime validar que código não foi adulterado.

**Isso é hipótese, não resultado.** O walking skeleton prova o mecanismo. Provar que resolve o problema de LLMs exige experimento com LLMs reais — próximo passo.

## Relacionado

- [Proof-carrying code (Necula, 1997)](https://en.wikipedia.org/wiki/Proof-carrying_code)
- [Dafny](https://dafny.org/), [F*](https://www.fstar-lang.org/), [Koka](https://koka-lang.github.io/)
- [seL4](https://sel4.systems/) — microkernel verificado

## Licença

MIT.

## Evidência empírica (v0.2)

Ver [EVIDENCE.json](EVIDENCE.json) para resultados de:
- **Fuzzing:** 5000 programas aleatórios, 0 crashes
- **Property testing:** 4 invariantes × 200 variações, 100% de rejeição
- **Mutation testing:** 73.7% mutation score (19 mutações, 14 pegas)

Rodar localmente: `make evidence` (full, ~9 min) ou `make evidence-quick` (~3 min).
