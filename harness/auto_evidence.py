#!/usr/bin/env python3
"""Harness de evidencia empirica para LOGOScript v0.2."""

import argparse
import json
import os
import random
import string
import subprocess
import sys
import tempfile
import time
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
BIN_PARSER = REPO / "logos_parser"
SRC = REPO / "src"

# ============================================================
# FUZZING
# ============================================================

FUZZ_KEYWORDS = [
    "ALGORITHMUS", "VARIABILIS", "INITIUM", "FINIS", "SI", "TUNC", "ALITER",
    "FINIS_SI", "PRO", "QUOQUE", "FACERE", "FINIS_PRO", "IN", "REDDERE",
    "SCRIBERE", "LEGERE", "NICHIL", "MINA", "DECIDERE_HUMANO", "LUDERE",
    "APPARATUS", "NUMERUS", "LOGICUS", "DUBIUM", "ARBOR", "PLANUS",
    "VERUM", "FALSUM", "effectus", "requirit", "promittit",
]
FUZZ_OPS = [":=", "->", "\u2227", "\u2228", "\u00ac", "\u2260",
            "\u2264", "\u2265", "=", "<", ">", "!", "..",
            "(", ")", "{", "}", "[", "]", ",", ";", ":", "."]
FUZZ_IDENTS = ["x", "y", "foo", "bar", "leitura", "sensor", "main", "ok"]
FUZZ_STRINGS = ['"oi"', '"bloqueado"', '"pol_v1"', '"teste"']
FUZZ_NUMBERS = ["0", "1", "5", "10", "42", "100"]


def generate_valid_program(rng):
    name = rng.choice(["main", "foo", "bar", "test"])
    ret = rng.choice(["NICHIL", "LOGICUS", "DUBIUM", "NUMERUS"])
    stmts = []
    for _ in range(rng.randint(1, 3)):
        t = rng.randint(0, 3)
        if t == 0:
            stmts.append('SCRIBERE("x%d")' % rng.randint(1, 9))
        elif t == 1:
            ty = rng.choice(["LOGICUS", "NUMERUS"])
            val = rng.choice(["VERUM", "FALSUM", str(rng.randint(0, 99))])
            stmts.append("VARIABILIS v%d : %s := %s" % (rng.randint(1, 9), ty, val))
        elif t == 2:
            stmts.append('MINA("m%d")' % rng.randint(1, 9))
        else:
            stmts.append("REDDERE %s" % rng.choice(["VERUM", "FALSUM", str(rng.randint(0, 99))]))
    body = "\n  ".join(stmts)
    return "ALGORITHMUS %s() -> %s\nINITIUM\n  %s\nFINIS\n" % (name, ret, body)


def generate_random_tokens(rng, n):
    tokens = []
    for _ in range(n):
        r = rng.random()
        if r < 0.35:
            tokens.append(rng.choice(FUZZ_KEYWORDS))
        elif r < 0.55:
            tokens.append(rng.choice(FUZZ_OPS))
        elif r < 0.75:
            tokens.append(rng.choice(FUZZ_IDENTS))
        elif r < 0.90:
            tokens.append(rng.choice(FUZZ_NUMBERS))
        else:
            tokens.append(rng.choice(FUZZ_STRINGS))
    return " ".join(tokens) + "\n"


def generate_truncated(rng, valid):
    cut = rng.randint(1, max(1, len(valid) - 1))
    return valid[:cut]


def generate_malformed_chars(rng):
    n = rng.randint(5, 200)
    return "".join(rng.choice(string.printable) for _ in range(n)) + "\n"


def fuzz_one(seed):
    rng = random.Random(seed)
    r = rng.random()
    if r < 0.4:
        return generate_valid_program(rng)
    elif r < 0.7:
        return generate_random_tokens(rng, rng.randint(5, 200))
    elif r < 0.9:
        return generate_truncated(rng, generate_valid_program(rng))
    else:
        return generate_malformed_chars(rng)


def run_parser(program_text, timeout=5.0):
    with tempfile.NamedTemporaryFile(mode="w", suffix=".logos",
                                     delete=False, encoding="utf-8") as f:
        f.write(program_text)
        path = f.name
    try:
        r = subprocess.run([str(BIN_PARSER), path], capture_output=True,
                           text=True, timeout=timeout)
        return r.returncode, r.stderr
    except subprocess.TimeoutExpired:
        return -999, "TIMEOUT"
    finally:
        try:
            os.unlink(path)
        except OSError:
            pass


def run_fuzz(n):
    accepted = rejected = crashes = timeouts = 0
    for i in range(n):
        prog = fuzz_one(i)
        code, _ = run_parser(prog)
        if code == -999:
            timeouts += 1
        elif code == 0:
            accepted += 1
        elif code == 1:
            rejected += 1
        else:
            crashes += 1
    return {
        "generated": n,
        "accepted": accepted,
        "rejected": rejected,
        "crashes": crashes,
        "timeouts": timeouts,
    }

# ============================================================
# PROPERTY TESTING (invariants)
# ============================================================

def prop_si_dubium(rng):
    var = "v%d" % rng.randint(1, 999)
    return ("ALGORITHMUS main() -> NICHIL\nINITIUM\n"
            "  VARIABILIS %s : DUBIUM := sensor.lege()\n"
            "  SI %s TUNC\n    SCRIBERE(\"x\")\n  FINIS_SI\nFINIS\n" % (var, var))


def prop_dubium_physicus(rng):
    var = "v%d" % rng.randint(1, 999)
    return ("ALGORITHMUS main() -> NICHIL\nINITIUM\n"
            "  VARIABILIS %s : DUBIUM := sensor.lege()\n"
            "  APPARATUS.emitte(%s)\nFINIS\n" % (var, var))


def prop_type_mismatch(rng):
    var = "v%d" % rng.randint(1, 999)
    num = rng.randint(0, 999)
    return ("ALGORITHMUS main() -> NICHIL\nINITIUM\n"
            "  VARIABILIS %s : LOGICUS := %d\nFINIS\n" % (var, num))


def prop_decidere_malformed(rng):
    num = rng.randint(0, 999)
    return ("ALGORITHMUS main() -> NICHIL\nINITIUM\n"
            "  VARIABILIS x : LOGICUS := DECIDERE_HUMANO(%d, \"pol\")\nFINIS\n" % num)


PROPERTY_TESTS = [
    ("SI_DUBIUM_REJECTED", prop_si_dubium, 1001),
    ("DUBIUM_PHYSICUS_REJECTED", prop_dubium_physicus, 2002),
    ("TYPE_MISMATCH_REJECTED", prop_type_mismatch, 3003),
    ("DECIDERE_MALFORMED_REJECTED", prop_decidere_malformed, 4004),
]


def run_property(n_per):
    results = {}
    for name, gen, base_seed in PROPERTY_TESTS:
        rejected = wrongly_accepted = crashes = timeouts = 0
        for i in range(n_per):
            rng = random.Random(base_seed * 10000 + i)
            prog = gen(rng)
            code, _ = run_parser(prog)
            if code == -999:
                timeouts += 1
            elif code == 0:
                wrongly_accepted += 1
            elif code == 1:
                rejected += 1
            else:
                crashes += 1
        results[name] = {
            "generated": n_per,
            "rejected": rejected,
            "wrongly_accepted": wrongly_accepted,
            "crashes": crashes,
            "timeouts": timeouts,
            "score": rejected / n_per if n_per > 0 else 0.0,
        }
    return results

# ============================================================
# MUTATION TESTING
# ============================================================

MUT_OPS = [
    ("==", "!="), ("!=", "=="),
    (" <= ", " < "), (" >= ", " > "),
    (" < ", " <= "), (" > ", " >= "),
    ("&&", "||"), ("||", "&&"),
    ("true", "false"), ("false", "true"),
]


def find_mutations(content):
    muts = []
    for op_from, op_to in MUT_OPS:
        start = 0
        while True:
            idx = content.find(op_from, start)
            if idx == -1:
                break
            muts.append((idx, op_from, op_to))
            start = idx + len(op_from)
    return muts


def in_comment_or_string(content, idx):
    line_start = content.rfind("\n", 0, idx) + 1
    line_end = content.find("\n", idx)
    if line_end == -1:
        line_end = len(content)
    line = content[line_start:line_end].strip()
    if line.startswith("//") or line.startswith("/*") or line.startswith("*"):
        return True
    before = content[:idx]
    q = 0
    i = 0
    while i < len(before):
        if before[i] == "\\" and i + 1 < len(before):
            i += 2
            continue
        if before[i] == '"':
            q += 1
        i += 1
    return q % 2 == 1


def check_baseline():
    r = subprocess.run(["make", "test"], cwd=str(REPO),
                       capture_output=True, text=True, timeout=120)
    return r.returncode == 0


def run_mutation(n_max):
    src_files = sorted(SRC.glob("*.cpp"))
    if not src_files:
        return {"error": "no source files"}

    all_muts = []
    for f in src_files:
        content = f.read_text(encoding="utf-8")
        for idx, op_from, op_to in find_mutations(content):
            if in_comment_or_string(content, idx):
                continue
            all_muts.append((f, idx, op_from, op_to))

    if not all_muts:
        return {"generated": 0, "caught": 0, "survived": 0, "score": 0.0}

    rng = random.Random(42)
    if len(all_muts) > n_max:
        all_muts = rng.sample(all_muts, n_max)

    originals = {f: f.read_text(encoding="utf-8") for f in src_files}

    caught = survived = errors = 0
    for f, idx, op_from, op_to in all_muts:
        original = originals[f]
        mutated = original[:idx] + op_to + original[idx + len(op_from):]
        try:
            f.write_text(mutated, encoding="utf-8")
            r = subprocess.run(["make", "test"], cwd=str(REPO),
                               capture_output=True, text=True, timeout=120)
            if r.returncode == 0:
                survived += 1
            else:
                caught += 1
        except subprocess.TimeoutExpired:
            survived += 1
        except Exception:
            errors += 1
        finally:
            f.write_text(original, encoding="utf-8")

    subprocess.run(["make", "clean"], cwd=str(REPO), capture_output=True)
    subprocess.run(["make", "test"], cwd=str(REPO), capture_output=True)

    total = caught + survived
    return {
        "generated": total,
        "caught": caught,
        "survived": survived,
        "errors": errors,
        "score": caught / total if total > 0 else 0.0,
    }

# ============================================================
# MAIN
# ============================================================

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--fuzz", type=int, default=5000)
    p.add_argument("--prop", type=int, default=200)
    p.add_argument("--mut", type=int, default=20)
    p.add_argument("--quick", action="store_true")
    p.add_argument("--output", default="EVIDENCE.json")
    args = p.parse_args()

    if args.quick:
        args.fuzz, args.prop, args.mut = 500, 50, 5

    if not BIN_PARSER.exists():
        print("ERRO: %s nao existe. Rode 'make all' primeiro." % BIN_PARSER,
              file=sys.stderr)
        return 1

    print("=" * 60)
    print("  EVIDENCE HARNESS - LOGOScript v0.2")
    print("  fuzz=%d  prop=%d/inv  mut=%d" % (args.fuzz, args.prop, args.mut))
    print("=" * 60)

    t0 = time.time()

    print("\n[1/3] Fuzzing (%d programas)..." % args.fuzz)
    fuzz = run_fuzz(args.fuzz)
    print("      accepted=%d rejected=%d crashes=%d timeouts=%d"
          % (fuzz["accepted"], fuzz["rejected"], fuzz["crashes"], fuzz["timeouts"]))

    print("\n[2/3] Property testing (%d por invariante)..." % args.prop)
    prop = run_property(args.prop)
    for name, r in prop.items():
        print("      %s: %d/%d (score %.1f%%)"
              % (name, r["rejected"], r["generated"], r["score"] * 100))

    print("\n[3/3] Mutation testing (%d mutacoes)..." % args.mut)
    print("      (pode demorar alguns minutos...)")
    if not check_baseline():
        print("      BASELINE FAILED - abortando mutation testing")
        mut = {"error": "baseline failed"}
    else:
        mut = run_mutation(args.mut)
        if "error" in mut:
            print("      ERRO: %s" % mut["error"])
        else:
            print("      generated=%d caught=%d survived=%d score=%.1f%%"
                  % (mut["generated"], mut["caught"], mut["survived"], mut["score"] * 100))

    elapsed = time.time() - t0

    evidence = {
        "version": "0.2",
        "generated_at": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "elapsed_seconds": round(elapsed, 1),
        "fuzz": fuzz,
        "property_testing": prop,
        "mutation_testing": mut,
    }

    out = REPO / args.output
    with open(out, "w", encoding="utf-8") as f:
        json.dump(evidence, f, indent=2, ensure_ascii=False)

    print("\n" + "=" * 60)
    print("  RESUMO")
    print("=" * 60)
    print("  Fuzzing:  %d crashes, %d timeouts em %d programas"
          % (fuzz["crashes"], fuzz["timeouts"], fuzz["generated"]))
    avg_prop = sum(r["score"] for r in prop.values()) / len(prop) * 100
    print("  Property: %.1f%% (media das 4 invariantes)" % avg_prop)
    if "score" in mut:
        print("  Mutation: %.1f%% (score)" % (mut["score"] * 100))
    print("  Tempo:    %.1fs" % elapsed)
    print("  Saida:    %s" % out)
    print("=" * 60)
    return 0


if __name__ == "__main__":
    sys.exit(main())
