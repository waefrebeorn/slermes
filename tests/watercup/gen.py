#!/usr/bin/env python3
"""Correct gate generator (rebuild) — regenerates watercup gates from the recovered
(py_module, py_fn, c_fn) mapping, emitting a CORRECT harness (links the real C symbol,
return-type-aware cup normalization) + a value-level twin + typed fixtures.

v1 targets the dominant shape:  RET in {int,bool}  with  (const char *)  param(s).
Usage: python gen.py [--limit N] [--shape int_str]
"""
import json, os, re, sys, glob, hashlib

# SECURITY: isolate every home-ish env var before probing live quarry functions (they can write
# config/.env into the real Hermes home). Redirect to a throwaway dir first.
_ISOHOME = os.path.join(os.path.dirname(os.path.abspath(__file__)), "build", "_probehome")
os.makedirs(_ISOHOME, exist_ok=True)
for _k in ("HERMES_HOME", "SLERMES_HOME", "HOME", "USERPROFILE", "XDG_CONFIG_HOME", "XDG_DATA_HOME", "APPDATA", "LOCALAPPDATA"):
    os.environ[_k] = _ISOHOME

REPO = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(REPO)
QUARRY = os.path.join(os.path.expanduser("~"), "hermes-agent")
SRC = os.path.join(REPO.replace("\\", "/"), "..", "..", "src")
SRC = os.path.abspath(os.path.join(REPO, "..", "..", "src"))
GATES = os.path.join(REPO, "gates")
MAPPING = os.path.join(REPO, "build", "_regen_map.jsonl")


def load_protos():
    proto = {}
    for fp in glob.glob(os.path.join(SRC, "**", "*.c"), recursive=True):
        t = open(fp, encoding="utf-8", errors="replace").read()
        for m in re.finditer(r'(?m)^([A-Za-z_][A-Za-z0-9_ \t\*]*?)\b([A-Za-z_]\w*)\s*\(([^;{)]*)\)\s*\{', t):
            rt = m.group(1).strip(); name = m.group(2); params = re.sub(r'\s+', ' ', m.group(3)).strip()
            if name in ("if", "for", "while", "switch", "return", "sizeof"):
                continue
            proto[name] = (fp, rt, params)
    return proto


def py_sig(mod, fn):
    """Return (params[list of (name,annot,default)], ret_annot) for module-level fn."""
    fp = os.path.join(QUARRY, mod)
    if not os.path.isfile(fp):
        return None
    lines = open(fp, encoding="utf-8", errors="replace").read().splitlines()
    for i, l in enumerate(lines):
        m = re.match(r'\s*(?:async\s+)?def\s+' + re.escape(fn) + r'\s*\((.*?)\)\s*(->\s*[^:]+)?:', l)
        if m:
            return m.group(1), (m.group(2) or "")
    return None


def parse_params(s):
    out = []
    for part in [p.strip() for p in s.split(",") if p.strip()]:
        if part in ("self", "cls"):
            continue
        name = part.split("=")[0].split(":")[0].strip()
        annot = ""
        if ":" in part:
            annot = part.split(":", 1)[1].split("=")[0].strip()
        default = None
        if "=" in part:
            default = part.split("=", 1)[1].strip()
        out.append((name, annot, default))
    return out


def _import_mod(mod):
    import importlib, importlib.util, sys
    if QUARRY not in sys.path:
        sys.path.insert(0, QUARRY)
    key = mod[:-3] if mod.endswith(".py") else mod
    key = key.replace("/", ".")
    try:
        return importlib.import_module(key)
    except Exception:
        return None


def _py_call(mod, fn, args):
    m = _import_mod(mod)
    if m is None:
        return ("NOIMPORT", None)
    f = getattr(m, fn.split(".")[-1], None)
    if f is None:
        return ("NOFN", None)
    try:
        return ("OK", f(*args))
    except Exception as e:
        return ("ERR", None)


_STR_POOL = ["", "hello", "world", "a", "x/y", "a/b/c", "foo.py", "a,b,c", "1.2.3",
             "openai/gpt-4o", "claude-3-5-sonnet", "gpt-4", "gemini/pro", "deepseek-v3",
             "true", "false", "0", "1", "-1", "null", "None", "claude", "sonnet",
             "text/plain", "image/png", "application/json", "user", "assistant", "system"]


def adaptive_fixtures(mod, fn, pparams):
    """Search the live Python fn for inputs that produce DISTINCT outputs (discriminating),
    so C==Py becomes a real MATCH rather than NON-DISCRIMINATING. Best-effort; falls back."""
    # only single-param string case is adaptive for v1
    if len(pparams) != 1 or "str" not in (pparams[0][1] or "").lower() and pparams[0][1]:
        return None
    seen = {}
    order = []
    pool = list(_STR_POOL)
    # research-grounded (Diffo/DIFUZZI): seed candidate inputs from string constants in the
    # Python source itself, plus boundary values, so branches get hit (not just random text).
    try:
        txt = open(os.path.join(QUARRY, mod), encoding="utf-8", errors="replace").read()
        for lit in re.findall(r'["\']([^"\'\n]{1,48})["\']', txt):
            if lit and lit not in pool:
                pool.append(lit)
    except Exception:
        pass
    for b in ["", " ", "a" * 200, "\u00e9", "0x1f", "yes", "1e3", "None", "null"]:
        if b not in pool:
            pool.append(b)
    pool = pool[:120]
    for v in pool:
        status, out = _py_call(mod, fn, (v,))
        if status == "NOIMPORT" or status == "NOFN":
            return None
        if status == "ERR":
            continue
        key = repr(out)
        if key not in seen:
            seen[key] = v
            order.append(key)
    if len(order) < 2:
        return None  # can't discriminate
    # pick up to 6 inputs, each a distinct output
    return [(seen[k],) for k in order[:6]]


def fixtures_for(params):
    """Typed sample inputs: a few values per string/int/bool param."""
    vals = []
    for name, annot, default in params:
        a = annot.lower()
        if "str" in a:
            vals.append(["hello", "", "a/b c", "x,y,,z"])
        elif "int" in a:
            vals.append(["0", "5", "-3"])
        elif "bool" in a:
            vals.append([True, False])
        elif "float" in a:
            vals.append(["1.5", "0.0"])
        else:
            vals.append(["hello", "0"])
    # cartesian (bounded)
    import itertools
    combos = list(itertools.product(*vals))
    if len(combos) > 6:
        step = max(1, len(combos) // 6)
        combos = combos[::step][:6]
    return combos


def coerce(v, annot):
    a = annot.lower()
    if "str" in a:
        return json.dumps(str(v))
    if "int" in a:
        return str(int(v))
    if "bool" in a:
        return "1" if v else "0"
    if "float" in a:
        return repr(float(v))
    return json.dumps(str(v))


HARNESS = r'''/* generated gate (rebuild): {c_fn}  <- {mod}::{fn}
 * C prototype: {c_ret} {c_fn}({c_params}) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
extern {c_ret} {c_fn}({c_decl});

int main(int argc, char **argv) {{
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {{
        WCUP_BEGIN("{c_fn}");
{call}
        WCUP_END("{c_fn}");
    }}
    return 0;
}}
'''

CUP = {
    ("int", "bool"): '        int r = {call}; WCUP_VALSTR((r) ? "true" : "false");',
}


def c_body(fp, name):
    t = open(fp, encoding="utf-8", errors="replace").read()
    m = re.search(r'(?m)^[A-Za-z_][A-Za-z0-9_ \t\*]*?\b' + re.escape(name) + r'\s*\([^;{)]*\)\s*\{', t)
    if not m:
        return ""
    i = t.find("{", m.start()); depth = 0
    for j in range(i, len(t)):
        if t[j] == "{": depth += 1
        elif t[j] == "}":
            depth -= 1
            if depth == 0: return t[i:j + 1]
    return t[i:]


_CKW = {"const", "char", "int", "void", "long", "double", "bool", "unsigned", "struct", "json_t"}


def ignores_params(fp, name, params):
    """Stub-guard (unparam/vulture heuristic): True if the C fn never reads any of its params."""
    body = c_body(fp, name)
    if not body:
        return False
    names = []
    for p in params.split(","):
        pp = p.strip()
        if not pp:
            continue
        last = re.sub(r'[\[\]]', '', pp.split("*")[-1].split()[-1] if pp.split() else "")
        if re.match(r'^[A-Za-z_]\w*$', last) and last not in _CKW:
            names.append(last)
    if not names:
        return False
    return all(not re.search(r'\b' + re.escape(n) + r'\b', body) for n in names)


def gen_one(pair, proto):
    mod, fn, c_fn = pair["module"], pair["fn"], pair["c_fn"]
    if c_fn not in proto:
        return None
    fp, rt, params = proto[c_fn]
    if ignores_params(fp, c_fn, params):
        return None
    # shape: return int/bool, params are all (const char *) string(s)
    ptypes = [p for p in re.split(r',', params) if p.strip()]
    is_str_params = all(("char" in p and "*" in p and "*" not in p.split("char*", 1)[-1].strip("*")) or "char *" in p or "char*" in p for p in ptypes)
    if rt not in ("int", "bool", "char *", "const char *") or not is_str_params or len(ptypes) > 1:
        return None
    sig = py_sig(mod, fn)
    if not sig:
        return None
    pstr, ret_annot = sig
    # skip methods (self/cls) — only module-level functions are traceable this way
    if re.match(r'\s*(self|cls)\b', pstr or ""):
        return None
    if fn in ("main", "__main__"):
        return None
    pparams = parse_params(pstr)
    if len(pparams) != len(ptypes):
        return None
    if not all("str" in (a or "").lower() for _, a, _ in pparams) and pparams:
        # allow unannotated (treat as str)
        pass
    combos = adaptive_fixtures(mod, fn, pparams) or fixtures_for(pparams)
    # declare
    decl = ", ".join(f"const char *a{k}" for k in range(len(pparams)))
    args = ", ".join(f"a{k}" for k in range(len(pparams)))
    # cup normalization: py->bool  => "true"/"false"; py->int => str(int)
    retb = "bool" in (ret_annot or "").lower()
    call_lines = []
    for k in range(len(pparams)):
        call_lines.append(f'        const char *a{k} = (i - 2 < (int)(sizeof input_n)) ? inputs[i-2][{k}] : "";' if False else "")
    # We'll pass each json fixture as a single string arg (v1: single param shapes handled; multi we skip)
    if len(pparams) != 1:
        return None
    body = (
        '        char inbuf[512]; strncpy(inbuf, argv[i], sizeof inbuf - 1); inbuf[sizeof inbuf - 1] = 0;\n'
        '        char *arg = NULL;\n'
        '        size_t L = strlen(inbuf);\n'
        '        if (L >= 2 && inbuf[0] == \'"\') { memmove(inbuf, inbuf + 1, L); inbuf[L-2] = 0; }  /* strip quotes */\n'
        '        arg = inbuf;\n'
        f'        {rt} r = {c_fn}(arg);\n'
        + ('        WCUP_VALSTR(r ? r : "null");\n' if rt in ("char *", "const char *")
           else ('        WCUP_VALSTR((r) ? "true" : "false");\n' if (rt == "bool" or retb)
                 else '        WCUP_VALINT((long)r);\n'))
        + '        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\\n", cup);\n'
    )
    harness = HARNESS.format(c_fn=c_fn, mod=mod, fn=fn, c_ret=rt, c_params=params,
                             c_decl=decl, call=body)
    # fixtures: JSON string literals
    fixture_strs = []
    for combo in combos:
        # single param
        v = combo[0]
        fixture_strs.append(json.dumps(str(v)))
    gid = "gen__" + c_fn
    d = os.path.join(GATES, gid)
    if os.path.isdir(d):
        return None
    os.makedirs(d, exist_ok=True)
    # extra_src: the file defining c_fn (+ libjson if json_t used)
    repo_root = os.path.abspath(os.path.join(REPO, "..", ".."))
    rel = os.path.relpath(fp, repo_root).replace("\\", "/")
    extra = [rel]
    gate = {
        "name": gid, "subsystem": "gen", "kind": "port", "c_src": "harness.c",
        "py_module": mod, "py_fn": fn, "c_fn": c_fn,
        "extra_src": extra, "cflags": [], "inputs": fixture_strs,
        "classification": "UNMEASURED",
        "relabel_note": "generated by rebuild gen.py v1 (int/bool(const char*)); return-type-aware cup",
    }
    json.dump(gate, open(os.path.join(d, "gate.json"), "w", encoding="utf-8"), indent=2)
    open(os.path.join(d, "harness.c"), "w", encoding="utf-8", newline="\r\n").write(harness)
    twin = f'''"""generated twin (rebuild) for {mod}:{fn}"""
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "{mod}"
    PY_FN = "{fn}"
    C_FN = "{c_fn}"
    def call(self, inp, inputs, idx=0):
        import json as _j
        try:
            v = _j.loads(inp)
        except Exception:
            v = inp
        r = self._fn(v)
        if isinstance(r, bool):
            return "true" if r else "false"
        if r is None:
            return "null"
        return str(r)
    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))
_t = _Twin()
trace = _t.trace
run = _t.run
'''
    open(os.path.join(d, "twin.py"), "w", encoding="utf-8", newline="\r\n").write(twin)
    return gid


def main():
    limit = 20
    args = sys.argv[1:]
    global MAPPING
    if "--limit" in args:
        limit = int(args[args.index("--limit") + 1])
    if "--map" in args:
        MAPPING = args[args.index("--map") + 1]
    proto = load_protos()
    pairs = [json.loads(l) for l in open(MAPPING, encoding="utf-8")]
    made = 0
    for p in pairs:
        if made >= limit:
            break
        g = gen_one(p, proto)
        if g:
            made += 1
            print("made", g)
    print("TOTAL generated:", made)


if __name__ == "__main__":
    main()
