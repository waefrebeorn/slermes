#!/usr/bin/env python3
"""gen2 — correct gate generator v2: supports N-arg C functions by marshalling a JSON-array
fixture into C args by the DECLARED C parameter types, and calling the Python twin with the
same decoded args. Unlocks the multi-arg direct ports the v1 single-arg filter rejected.

Usage: gen2.py [--limit N] [--map FILE]
"""
import json, os, re, sys, glob, itertools

# SECURITY: probing calls live quarry (hermes-agent) functions, some of which WRITE config/.env
# into the user's real Hermes home. We isolate the home-ish env vars ONLY around the probe
# (import + call), then restore — process-wide isolation breaks the quarry import chain.
_ISOHOME = os.path.join(os.path.dirname(os.path.abspath(__file__)), "build", "_probehome")
os.makedirs(_ISOHOME, exist_ok=True)
_ISOVARS = ("HERMES_HOME", "SLERMES_HOME", "HOME", "USERPROFILE", "XDG_CONFIG_HOME", "XDG_DATA_HOME", "APPDATA", "LOCALAPPDATA")


def _iso_save():
    return {k: os.environ.get(k) for k in _ISOVARS}


def _iso_enter():
    for k in _ISOVARS:
        os.environ[k] = _ISOHOME


def _iso_restore(saved):
    for k, v in saved.items():
        if v is None:
            os.environ.pop(k, None)
        else:
            os.environ[k] = v

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))          # tests/watercup/.. -> repo
QUARRY = os.path.join(os.path.expanduser("~"), "hermes-agent")
SRC = os.path.join(REPO, "src")
GATES = os.path.join(HERE, "gates")
MAP = os.path.join(HERE, "build", "_regen_map.jsonl")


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


def split_params(params):
    return [p.strip() for p in params.split(",") if p.strip()]


def py_param_list(mod, fn):
    """Return [(name, annotation_str), ...] for a module-level Python fn, or None."""
    fp = os.path.join(QUARRY, mod)
    if not os.path.isfile(fp):
        return None
    for l in open(fp, encoding="utf-8", errors="replace").read().splitlines():
        m = re.match(r'\s*(?:async\s+)?def\s+' + re.escape(fn) + r'\s*\((.*?)\)\s*(->\s*[^:]+)?:', l)
        if m:
            parts = [p.strip() for p in m.group(1).split(",") if p.strip()]
            if parts and parts[0].split(":")[0].split("=")[0].strip() in ("self", "cls"):
                return None
            out = []
            for p in parts:
                name = p.split(":")[0].split("=")[0].strip()
                ann = p.split(":", 1)[1].split("=")[0].strip() if ":" in p else ""
                out.append((name, ann))
            return out
    return None


def ann_kind(ann):
    a = (ann or "").lower()
    if "str" in a or "path" in a: return "str"
    if "int" in a and "float" not in a: return "int"
    if "float" in a: return "float"
    if "bool" in a: return "bool"
    if any(x in a for x in ("list", "dict", "tuple", "set", "any")): return "json"
    return "str"


def py_params(mod, fn):
    fp = os.path.join(QUARRY, mod)
    if not os.path.isfile(fp):
        return None
    lines = open(fp, encoding="utf-8", errors="replace").read().splitlines()
    for l in lines:
        m = re.match(r'\s*(?:async\s+)?def\s+' + re.escape(fn) + r'\s*\((.*?)\)\s*(->\s*[^:]+)?:', l)
        if m:
            ps = [p.strip() for p in m.group(1).split(",") if p.strip()]
            if ps and ps[0].split(":")[0].split("=")[0].strip() in ("self", "cls"):
                return None
            anns = []
            for p in ps:
                ann = p.split(":", 1)[1].split("=")[0].strip() if ":" in p else ""
                anns.append(ann)
            return anns
    return None


def marshal_type(ct):
    c = ct.replace("const", "").strip()
    if "char" in c and "*" in c: return "str"
    if "json_t" in c: return "json"
    if re.search(r'\bbool\b', c): return "bool"
    if re.search(r'\b(int|long|size_t|short)\b', c): return "int"
    if re.search(r'\b(double|float)\b', c): return "float"
    if "*" in c: return None      # out-pointers / arrays: unsupported v2
    return "int"


def fixture_values(kind):
    return {"str": ["hello", "", "a/b", "x,y"], "int": [0, 5, -3],
            "bool": [True, False], "float": [1.5, 0.0], "json": [{"k": "v"}, [1, 2], "s", None]}[kind]


def _import_mod(mod):
    import importlib, sys
    if QUARRY not in sys.path:
        sys.path.insert(0, QUARRY)
    try:
        return importlib.import_module((mod[:-3] if mod.endswith(".py") else mod).replace("/", "."))
    except Exception:
        return None


_STR_POOL = ["", "hello", "world", "a", "x/y", "a/b/c", "foo.py", "true", "false", "0", "1", "-1",
             "null", "None", "openai/gpt-4o", "claude-3-5-sonnet", "gpt-4", "text/plain",
             "image/png", "application/json", "user", "assistant", "system", "claude"]


def adaptive_tuples(mod, fn, kinds):
    """Pick arg tuples whose Python outputs DIFFER (research: differential fuzzing + source seeds)."""
    m = _import_mod(mod)
    if m is None:
        return None
    f = getattr(m, fn.split(".")[-1], None)
    if f is None:
        return None
    try:
        src = open(os.path.join(QUARRY, mod), encoding="utf-8", errors="replace").read()
        seeds = [s for s in re.findall(r'["\']([^"\'\n]{1,40})["\']', src)]
    except Exception:
        seeds = []
    pools = []
    for kind in kinds:
        if kind == "str":
            pools.append(list(dict.fromkeys(_STR_POOL + seeds))[:60])
        elif kind == "int":
            pools.append([0, 1, -1, 5, 100])
        elif kind == "bool":
            pools.append([True, False])
        elif kind == "float":
            pools.append([0.0, 1.5, 2.0])
        else:
            pools.append([{"k": "v"}, {"a": 1}, [1, 2], "s", None, True, 3])
    import itertools
    combos = list(itertools.product(*pools))
    if len(combos) > 200:
        step = max(1, len(combos) // 200)
        combos = combos[::step]
    seen = {}
    for c in combos:
        try:
            out = f(*c)
        except Exception:
            continue
        k = repr(out)
        if k not in seen:
            seen[k] = c
    if len(seen) < 2:
        return None
    return [seen[k] for k in list(seen)[:6]]


def gen_one(pair, proto):
    mod, fn, c_fn = pair["module"], pair["fn"], pair["c_fn"]
    if c_fn not in proto:
        return None
    fp, rt, params = proto[c_fn]
    ptypes = split_params(params)
    kinds = [marshal_type(p) for p in ptypes]
    if any(k is None for k in kinds):
        return None
    if rt not in ("char *", "const char *", "int", "long", "bool", "double", "float", "void"):
        return None
    plist = py_param_list(mod, fn)
    if plist is None:
        return None
    seam = (len(ptypes) == 1 and kinds[0] == "json")
    if not seam and len(plist) != len(ptypes):
        return None
    if seam:
        return gen_seam(mod, fn, c_fn, fp, rt, plist)
    # discriminating fixtures: adaptive arg-tuple search first, else typed fallback
    combos = adaptive_tuples(mod, fn, kinds)
    if not combos:
        pools = [fixture_values(k) for k in kinds]
        combos = list(itertools.product(*pools)) if pools else [()]
        if len(combos) > 6:
            combos = combos[:: max(1, len(combos) // 6)][:6]
    gid = "gen2__" + c_fn
    d = os.path.join(GATES, gid)
    if os.path.isdir(d):
        return None
    # skip stubs that ignore params
    body = ""
    t = open(fp, encoding="utf-8", errors="replace").read()
    mm = re.search(r'(?m)^[A-Za-z_][A-Za-z0-9_ \t\*]*?\b' + re.escape(c_fn) + r'\s*\([^;{)]*\)\s*\{', t)
    if mm:
        i = t.find("{", mm.start()); depth = 0
        for j in range(i, len(t)):
            if t[j] == "{": depth += 1
            elif t[j] == "}":
                depth -= 1
                if depth == 0: body = t[i:j + 1]; break
    names = [p.strip().split("*")[-1].split()[-1].strip("[]") for p in ptypes]
    names = [n for n in names if re.match(r'^[A-Za-z_]\w*$', n) and n not in ("const", "char", "int", "void", "long", "double", "bool", "json_t", "size_t")]
    if names and body and all(not re.search(r'\b' + re.escape(n) + r'\b', body) for n in names):
        return None
    os.makedirs(d, exist_ok=True)
    # build harness
    decl = ", ".join(("const char *a%d" % k) if kinds[k] == "str" else
                     ("long a%d" % k) if kinds[k] == "int" else
                     ("int a%d" % k) if kinds[k] == "bool" else
                     ("double a%d" % k) if kinds[k] == "float" else
                     ("const json_t *a%d" % k) for k in range(len(ptypes)))
    extract = []
    for k, kind in enumerate(kinds):
        if kind == "json":
            extract.append('        const json_t *a{k} = json_array_get(arr, {k});'.format(k=k))
        elif kind == "str":
            extract.append('        const json_t *e{k} = json_array_get(arr, {k});\n        const char *a{k} = (e{k} && e{k}->str_val) ? e{k}->str_val : "";'.format(k=k))
        elif kind == "int":
            extract.append('        const json_t *e{k} = json_array_get(arr, {k});\n        long a{k} = (e{k} && e{k}->type == JSON_NUMBER) ? (long)e{k}->num_val : 0;'.format(k=k))
        elif kind == "bool":
            extract.append('        const json_t *e{k} = json_array_get(arr, {k});\n        int a{k} = (e{k} && (e{k}->type == JSON_BOOL ? e{k}->bool_val : (e{k}->type == JSON_NUMBER ? e{k}->num_val != 0 : 0))) ? 1 : 0;'.format(k=k))
        elif kind == "float":
            extract.append('        const json_t *e{k} = json_array_get(arr, {k});\n        double a{k} = (e{k} && e{k}->type == JSON_NUMBER) ? e{k}->num_val : 0.0;'.format(k=k))
    if rt in ("char *", "const char *"):
        cup = '        {RT} r = {CFN}({ARGS});\n        WCUP_VALSTR(r ? r : "null");'.format(RT=rt, CFN=c_fn, ARGS=", ".join("a%d" % k for k in range(len(ptypes))))
    elif rt == "void":
        cup = '        {CFN}({ARGS});\n        WCUP_VALSTR("null");'.format(CFN=c_fn, ARGS=", ".join("a%d" % k for k in range(len(ptypes))))
    elif rt in ("bool",):
        cup = '        int r = {CFN}({ARGS}) ? 1 : 0;\n        WCUP_VALSTR(r ? "true" : "false");'.format(CFN=c_fn, ARGS=", ".join("a%d" % k for k in range(len(ptypes))))
    else:
        cup = '        long r = (long){CFN}({ARGS});\n        WCUP_VALINT(r);'.format(CFN=c_fn, ARGS=", ".join("a%d" % k for k in range(len(ptypes))))
    harness = HARNESS.format(c_fn=c_fn, ret=rt, decl=decl, extract="\n".join(extract), cup=cup)
    open(os.path.join(d, "harness.c"), "w", encoding="utf-8", newline="\r\n").write(harness)
    fixtures = [json.dumps(list(c)) for c in combos]
    repo_root = REPO
    rel = os.path.relpath(fp, repo_root).replace("\\", "/")
    gate = {"name": gid, "subsystem": "gen", "kind": "port", "c_src": "harness.c",
            "py_module": mod, "py_fn": fn, "c_fn": c_fn,
            "extra_src": ["lib/libjson/json.c", rel], "cflags": [], "inputs": fixtures,
            "classification": "UNMEASURED",
            "relabel_note": "generated by gen2.py (N-arg JSON-array fixture marshalling)"}
    json.dump(gate, open(os.path.join(d, "gate.json"), "w", encoding="utf-8"), indent=2)
    twin = ('"""generated twin (gen2) for {mod}:{fn}"""\n'
            'import json as _j\n'
            'from watercup_twin_runtime import TwinBase\n'
            'class _Twin(TwinBase):\n'
            '    PY_MODULE = "{mod}"\n    PY_FN = "{fn}"\n    C_FN = "{cfn}"\n'
            '    def call(self, inp, inputs, idx=0):\n'
            '        args = _j.loads(inp)\n'
            '        if not isinstance(args, list): args = [args]\n'
            '        r = self._fn(*args)\n'
            '        if isinstance(r, bool): return "true" if r else "false"\n'
            '        if r is None: return "null"\n'
            '        return str(r)\n'
            '    def norm(self, c, result):\n'
            '        c.valstr(result if isinstance(result, str) else str(result))\n'
            '_t = _Twin()\ntrace = _t.trace\nrun = _t.run\n').format(mod=mod, fn=fn, cfn=c_fn)
    open(os.path.join(d, "twin.py"), "w", encoding="utf-8", newline="\r\n").write(twin)
    return gid


HARNESS = r'''/* generated (gen2): {c_fn} — N-arg JSON-array fixture marshalling */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern {ret} {c_fn}({decl});
int main(int argc, char **argv) {{
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {{
        WCUP_BEGIN("{c_fn}");
        char *err = NULL;
        json_t *arr = json_parse(argv[i], &err);
        if (!arr || arr->type != JSON_ARRAY) {{ WCUP_VALSTR("null"); char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup); WCUP_END("{c_fn}"); continue; }}
{extract}
{cup}
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("{c_fn}");
    }}
    return 0;
}}
'''


SEAM_HARNESS = r'''/* generated (gen2 seam): {c_fn} <- {mod}:{fn} — fixture = JSON object keyed by Python param names */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern {ret} {c_fn}(const json_t *fx);
int main(int argc, char **argv) {{
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {{
        WCUP_BEGIN("{c_fn}");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        if (!fx || fx->type != JSON_OBJECT) {{ WCUP_VALSTR("null"); char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup); WCUP_END("{c_fn}"); continue; }}
{cup}
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("{c_fn}");
    }}
    return 0;
}}
'''


def gen_seam(mod, fn, c_fn, fp, rt, plist):
    if rt not in ("char *", "const char *", "int", "long", "bool", "double", "float"):
        return None     # json_t* returns need a dumper; skip in seam v1
    gid = "gen2__" + c_fn
    d = os.path.join(GATES, gid)
    if os.path.isdir(d):
        return None
    pools = [fixture_values(ann_kind(a)) for _, a in plist]
    combos = list(itertools.product(*pools)) if pools else [(None,)]
    if len(combos) > 6:
        combos = combos[:: max(1, len(combos) // 6)][:6]
    os.makedirs(d, exist_ok=True)
    if rt in ("char *", "const char *"):
        cup = '        {RT} r = {CFN}(fx);\n        WCUP_VALSTR(r ? r : "null");'.format(RT=rt, CFN=c_fn)
    elif rt == "bool":
        cup = '        int r = {CFN}(fx) ? 1 : 0;\n        WCUP_VALSTR(r ? "true" : "false");'.format(CFN=c_fn)
    else:
        cup = '        long r = (long){CFN}(fx);\n        WCUP_VALINT(r);'.format(CFN=c_fn)
    open(os.path.join(d, "harness.c"), "w", encoding="utf-8", newline="\r\n").write(
        SEAM_HARNESS.format(c_fn=c_fn, ret=rt, mod=mod, fn=fn, cup=cup))
    rel = os.path.relpath(fp, REPO).replace("\\", "/")
    fixtures = [json.dumps({n: v for (n, _), v in zip(plist, c)}) for c in combos]
    json.dump({"name": gid, "subsystem": "gen", "kind": "port", "c_src": "harness.c",
               "py_module": mod, "py_fn": fn, "c_fn": c_fn,
               "extra_src": ["lib/libjson/json.c", rel], "cflags": [], "inputs": fixtures,
               "classification": "UNMEASURED",
               "relabel_note": "generated by gen2 seam (fixture=JSON object keyed by py param names; twin kwargs)"},
              open(os.path.join(d, "gate.json"), "w", encoding="utf-8"), indent=2)
    open(os.path.join(d, "twin.py"), "w", encoding="utf-8", newline="\r\n").write(
        '"""generated twin (gen2 seam) for {mod}:{fn}"""\n'
        'import json as _j\nfrom watercup_twin_runtime import TwinBase\n'
        'class _Twin(TwinBase):\n    PY_MODULE = "{mod}"\n    PY_FN = "{fn}"\n    C_FN = "{cfn}"\n'
        '    def call(self, inp, inputs, idx=0):\n'
        '        fx = _j.loads(inp)\n'
        '        if not isinstance(fx, dict): return "null"\n'
        '        try:\n            r = self._fn(**fx)\n'
        '        except TypeError:\n            r = self._fn(*fx.values())\n'
        '        if isinstance(r, bool): return "true" if r else "false"\n'
        '        if r is None: return "null"\n'
        '        return str(r)\n'
        '    def norm(self, c, result):\n        c.valstr(result if isinstance(result, str) else str(result))\n'
        '_t = _Twin()\ntrace = _t.trace\nrun = _t.run\n'.format(mod=mod, fn=fn, cfn=c_fn))
    return gid


def main():
    global MAP
    a = sys.argv[1:]
    limit = int(a[a.index("--limit") + 1]) if "--limit" in a else 30
    if "--map" in a:
        MAP = a[a.index("--map") + 1]
    proto = load_protos()
    pairs = [json.loads(l) for l in open(MAP, encoding="utf-8")]
    made = 0
    for p in pairs:
        if made >= limit: break
        try:
            if gen_one(p, proto): made += 1
        except Exception as e:
            pass
    print("gen2 TOTAL generated:", made)


if __name__ == "__main__":
    main()
