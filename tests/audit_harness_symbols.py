"""audit_harness_symbols.py -- does a harness drive something the reference actually still has?

The 243 harness-only areas split three ways and the difference decides everything:
  measurable  every port symbol it calls is annotated (PoP) as coming from a function that still
              exists in the live checkout -> an oracle is mechanically writable.
  renamed     the annotation names a function that is gone, but the area's own name resolves to
              something in the reference -> the harness needs re-pointing.
  fictional   the annotation names a function absent from the reference AND nothing resolves ->
              the harness describes an API that does not exist; an oracle would only formalise it.

Reads the `/* PoP: <c_symbol> @ <module>:<python_fn> */` annotations in src/ (the port's own claim
about what it ports), not guesses, and verifies the claim against C:/Users/eman5/hermes-agent.
"""
import json
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
QUARRY = os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent")
POP = re.compile(r"PoP:\s*\(?([A-Za-z_][A-Za-z0-9_]*)\)?\s*@\s*([A-Za-z0-9_./]+\.py):\(?([A-Za-z_][A-Za-z0-9_]*)\)?")

annot = {}
for root, _dirs, files in os.walk(os.path.join(REPO, "src")):
    for f in files:
        if not f.endswith(".c"):
            continue
        try:
            txt = open(os.path.join(root, f), encoding="utf-8", errors="replace").read()
        except OSError:
            continue
        for m in POP.finditer(txt):
            annot.setdefault(m.group(1), (m.group(2), m.group(3)))

areas = [l.strip() for l in open(os.path.join(REPO, ".testbin", "noarea.txt"), encoding="utf-8") if l.strip()]


_FUNCS = {}


def _module_fns(pyfile):
    """Every def in a reference module, read ONCE (without the cache this reopened auth.py for every
    symbol of every harness and the audit never finished)."""
    if pyfile in _FUNCS:
        return _FUNCS[pyfile]
    p = os.path.join(QUARRY, pyfile.replace("\\", "/"))
    fns = set()
    if os.path.isfile(p):
        try:
            txt = open(p, encoding="utf-8", errors="replace").read()
            fns = set(re.findall(r"^\s*def\s+([A-Za-z_][A-Za-z0-9_]*)\s*\(", txt, re.M))
        except OSError:
            fns = set()
    _FUNCS[pyfile] = fns
    return fns


def ref_has(pyfile, fn):
    return fn in _module_fns(pyfile)


out = {}
for area in areas:
    h = os.path.join(REPO, "tests", "t_port_%s.c" % area)
    try:
        src = open(h, encoding="utf-8", errors="replace").read()
    except OSError:
        out[area] = ("no-harness", [])
        continue
    idents = set(re.findall(r"\b[A-Za-z_][A-Za-z0-9_]*\b", src))
    # Only symbols whose annotation points at the module this harness claims to test. Testing every
    # annotation against every harness is 36k regex searches, and intersecting *all* identifiers
    # matched C keywords and libc names ("if", "free", "dir") that happen to exist as port symbol
    # names in unrelated modules -- which made all 243 areas read "partial" on nonsense evidence.
    head = "\n".join(src.splitlines()[:20])
    claimed = re.findall(r"([A-Za-z0-9_./]+\.py)", head)
    used = []
    for sym in sorted(idents.intersection(annot.keys())):
        mod = annot[sym][0].replace("\\", "/")
        if claimed and not any(c.endswith(mod) or mod.endswith(c) for c in claimed):
            continue
        used.append(sym)
    if not used:
        out[area] = ("no-annotation", [])
        continue
    ok = [s for s in used if ref_has(*annot[s])]
    bad = [s for s in used if s not in ok]
    # A symbol the harness calls that carries NO annotation is invisible to the check above -- which is
    # exactly how `auth` looked measurable while driving nonempty/placeholder/usable, none of which
    # exists in hermes_cli/auth.py. Count the port header's own declarations that the map does not know.
    declared = set()
    for hdr in ("include/port_%s.h" % area, "src/%s.h" % area):
        hp = os.path.join(REPO, hdr)
        if not os.path.isfile(hp):
            continue
        htxt = open(hp, encoding="utf-8", errors="replace").read()
        declared |= set(re.findall(r"\b([a-z_][a-z0-9_]{3,})\s*\(", htxt))
    unannot = sorted(declared - annot.keys() - {""})
    kind = "measurable" if not bad else ("partial" if ok else "fictional")
    if kind == "measurable" and unannot:
        kind = "partial"
    out[area] = (kind, [f"{s}->{annot[s][0]}:{annot[s][1]}" for s in bad][:3]
                 + [f"UNANNOTATED {len(unannot)}: " + ", ".join(unannot[:4])] * bool(unannot))

counts = {}
for a, (k, _d) in out.items():
    counts[k] = counts.get(k, 0) + 1
print(" ".join(f"{k}={v}" for k, v in sorted(counts.items(), key=lambda kv: -kv[1])), flush=True)
for k in ("measurable", "partial", "fictional", "no-annotation", "no-harness"):
    names = [a for a, (kk, _d) in out.items() if kk == k]
    print(f"\n{k} ({len(names)}): {names[:14]}", flush=True)
    for a in names[:3]:
        print(f"   {a}: {out[a][1]}", flush=True)
json.dump(out, open(os.path.join(REPO, ".testbin", "symbol_audit.json"), "w", encoding="utf-8"), indent=1)
