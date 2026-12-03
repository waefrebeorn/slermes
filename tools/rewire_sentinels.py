#!/usr/bin/env python3
"""Wire gap-sentinel gates to the port that already exists.

A gate whose harness contains gap_sentinel() returns a literal string without calling
anything: it reports PORT BLIND on every input, and no C change can ever turn it green.
13,877 harnesses in this tree are like that; 8,646 of them name a Python origin whose
port exists (the port files carry "/* PoP: sym @ module.py:fn */").

This tool rewrites such a harness to CALL the port, keeping the watercup contract
(WCUP_BEGIN / call / WCUP_VAL* / WCUP_FINALIZE / print / WCUP_END, one cup per input).
It only touches signatures it can generate exactly:

    return:  int/long/short/unsigned/size_t/int64_t/uint32_t/bool   -> WCUP_VALINT (or True/False)
             char * / const char *                                  -> WCUP_VALSTR
    params:  const char */char * -> argv[i];  int family -> strtol;  bool -> strtol != 0

Anything else (double, float, struct pointers, >1 param) is left alone and reported,
because a guessed conversion would produce a believable wrong answer.

Every harness is rebuilt with wc_run.build_harness (the same path fast.sh uses) and
measured with wc_fast; a build failure restores the sentinel verbatim. Nothing is
declared fixed here -- the verdict comes from the tool that ran.
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GATES = os.path.join(REPO, "tests", "watercup", "gates")
BUILD = os.path.join(REPO, "tests", "watercup", "build")
PY = os.environ.get("WATERCUP_PYTHON", r"C:/Users/eman5/hermes-agent/.venv/Scripts/python.exe")
WCFAST = os.path.join(BUILD, "wc_fast.exe")

POP = re.compile(r"PoP:\s*(\w+)\s*@\s*([\w/.]+\.py):(\w+)")
INT_T = re.compile(r"\b(int|long|short|unsigned|size_t|int64_t|uint64_t|int32_t|uint32_t|intptr_t|ssize_t)\b")
STR_T = re.compile(r"\bchar\s*\*|\bchar\s+const\s*\*")
DBL_T = re.compile(r"\b(double|float)\b")


def norm_type(t: str) -> str:
    t = re.sub(r"\s+", " ", t.strip())
    return t


def split_params(s: str):
    out, depth, cur = [], 0, ""
    for ch in s:
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        if ch == "," and depth == 0:
            out.append(cur)
            cur = ""
        else:
            cur += ch
    if cur.strip():
        out.append(cur)
    return out


def param_info(decl: str):
    """-> (C type text, name, kind) or None when the type is not safely convertible."""
    d = re.sub(r"/\*.*?\*/", " ", decl.strip(), flags=re.S).strip()
    if d in ("void", ""):
        return None
    if "(*" in d or "struct " in d or "union " in d or re.search(r"\*\s*\*", d):
        return ("", "", "opaque")
    m = re.search(r"([A-Za-z_]\w*)\s*(\[[^\]]*\])?\s*$", d)
    name = m.group(1) if m else ""
    ctype = d[: m.start(1)].strip() if m else d
    if STR_T.search(ctype):
        return (ctype, name, "str")
    if DBL_T.search(ctype):
        return (ctype, name, "double")
    if "bool" in ctype or "_Bool" in ctype:
        return (ctype, name, "bool")
    if INT_T.search(ctype):
        return (ctype, name, "int")
    return (ctype, name, "opaque")


def clean_ret(t: str) -> str:
    """The text before the symbol often carries the block comment that documents the port.
    Strip comments and keep the CODE lines: joining only the last line dropped a leading
    `static` written on its own line, and the harness then emitted
    "extern static int f(...)" -- a build failure that looked like a parse failure."""
    t = re.sub(r"/\*.*?\*/", " ", t, flags=re.S)
    t = re.sub(r"//[^\n]*", " ", t)
    # A block comment whose OPENING fell outside the captured text is left as its closing
    # fragment ("... . */ bool"). Drop everything up to the last */ -- without this the
    # return type became ". */ bool" and the harness failed to compile with
    # "expected identifier or '(' before ')'".
    if "*/" in t:
        t = t.rsplit("*/", 1)[1]
    lines = [l.strip() for l in t.splitlines() if l.strip()]
    lines = [l for l in lines if not (l.startswith("*") or l.startswith("/"))]
    return " ".join(lines)


def find_def(src_path: str, sym: str):
    try:
        txt = open(src_path, encoding="utf-8", errors="replace").read()
    except OSError:
        return None

    def search(skip_decls: int):
        # The k-th definition whose body opens after the parameter list. Definitions are
        # tried from the LAST backwards: a prototype earlier in the file cannot win, and a
        # function whose parameters do not parse can fall back to an earlier definition.
        pat = re.compile(r"\b" + re.escape(sym) + r"\s*\(([^;{]*)\)\s*\{", re.S)
        hits = [m for m in pat.finditer(txt)]
        if len(hits) <= skip_decls:
            return None
        m = hits[len(hits) - 1 - skip_decls]
        # the return type is the code just before the symbol, on the same or an earlier line
        # The return type is written on the line(s) immediately before the symbol, but a
        # punctuation window (';' '}' '{') walks back through #includes and whole comments
        # when a file has no statement near the function. Walk the LINES instead: drop
        # trailing blank/comment lines, then take at most three code lines, stopping at a
        # preprocessor line, a brace, or a statement end.
        lines = txt[:m.start()].splitlines()
        while lines and (not lines[-1].strip()
                         or lines[-1].strip().startswith(("*", "/*", "//"))):
            lines.pop()
        buf = [lines.pop().strip()] if lines else [""]
        while len(buf) < 3 and lines:
            prev = lines[-1].strip()
            # A declaration line never contains a parenthesis or a brace; the tail of the
            # previous function does ("if (!", "} else if (...)"). Stopping there is what
            # keeps the type from swallowing a neighbouring body.
            if (not prev or prev.startswith(("#", "}", "{", "*", "/"))
                    or prev.endswith(";") or prev.endswith("}")
                    or re.search(r"[(){};]", prev)):
                break
            buf.insert(0, prev)
            lines.pop()
        head = " ".join(buf)
        ret = clean_ret(head) or "int"
        # A block comment whose opening fell outside the window survives the strip and
        # pollutes the type ("do not require a static int"). The word is still the answer
        # that matters: if `static`/`inline` appears in the tail, refuse the gate rather
        # than emit "extern static int f(...)" and call the build failure a parse failure.
        tail = head[-160:]
        for kw in ("static", "inline"):
            if (re.search(r"(^|[^A-Za-z_])" + kw + r"([^A-Za-z_]|$)", tail)
                    and not re.search(r"(^|[^A-Za-z_])" + kw + r"([^A-Za-z_]|$)", ret)):
                ret = kw + " " + ret
                break
        return (ret, m.group(1))

    for skip in range(0, 3):
        got = search(skip)
        if got:
            return got
    return None


def py_returns_bool(mod: str, fn: str):
    """Does the PYTHON side answer a bool? Then str(result) is "True"/"False" and a C int
    must be printed that way, or every case mismatches on the representation alone."""
    import ast
    p = os.path.join(os.path.expanduser("~/hermes-agent"), mod.replace("/", os.sep))
    if not os.path.exists(p):
        return False
    try:
        tree = ast.parse(open(p, encoding="utf-8", errors="replace").read())
    except SyntaxError:
        return False
    for node in ast.walk(tree):
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)) and node.name == fn:
            if node.returns is not None:
                ann = ast.unparse(node.returns)
                if "bool" in ann:
                    return True
            vals = [r.value for r in ast.walk(node) if isinstance(r, ast.Return) and r.value is not None]
            if vals and all(
                isinstance(v, ast.Constant) and isinstance(v.value, bool)
                or isinstance(v, (ast.Compare, ast.UnaryOp, ast.BoolOp))
                for v in vals
            ):
                return True
            return False
    return False


def py_nullish(mod: str, fn: str):
    """Can the PYTHON side answer None? Then a NULL from C is "None", not "": the twin cups
    str(result), so rendering NULL as "" mismatches a correct port on the empty case."""
    import ast
    p = os.path.join(os.path.expanduser("~/hermes-agent"), mod.replace("/", os.sep))
    if not os.path.exists(p):
        return False
    try:
        tree = ast.parse(open(p, encoding="utf-8", errors="replace").read())
    except SyntaxError:
        return False
    for node in ast.walk(tree):
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)) and node.name == fn:
            if node.returns is not None and ("None" in ast.unparse(node.returns)
                                             or "Optional" in ast.unparse(node.returns)):
                return True
            for r in ast.walk(node):
                if isinstance(r, ast.Return) and (r.value is None or
                                                  (isinstance(r.value, ast.Constant) and r.value.value is None)):
                    return True
            return False
    return False


def py_arity(mod: str, fn: str):
    """How many positional parameters does the LIVE function take (self/cls excluded)?
    A 1-argument C port wired to a 2-argument Python function compares two different
    things -- it can even "match" on inputs where the second argument never mattered."""
    import ast
    p = os.path.join(os.path.expanduser("~/hermes-agent"), mod.replace("/", os.sep))
    if not os.path.exists(p):
        return None
    try:
        tree = ast.parse(open(p, encoding="utf-8", errors="replace").read())
    except SyntaxError:
        return None
    for node in ast.walk(tree):
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)) and node.name == fn:
            a = node.args
            n = len(a.posonlyargs) + len(a.args) - (1 if a.args and a.args[0].arg in ("self", "cls") else 0)
            n += len(a.kwonlyargs)
            return n
    return None


def py_is_method(mod: str, fn: str):
    """Is the live function a method (first parameter self/cls)? The twin cannot build a
    receiver from the fixture text: it passes the text as `self`, so a property answers
    the same cup for every input while the C port -- wired to a bool or a field -- varies.
    Measured on hermes_cli/gateway.py:running: C varied, the twin answered True five times,
    and the gate read TWIN BLIND (blaming the twin for a shape the fixture cannot express)."""
    import ast
    p = os.path.join(os.path.expanduser("~/hermes-agent"), mod.replace("/", os.sep))
    if not os.path.exists(p):
        return False
    try:
        tree = ast.parse(open(p, encoding="utf-8", errors="replace").read())
    except SyntaxError:
        return False
    for node in ast.walk(tree):
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)) and node.name == fn:
            a = node.args
            first = (a.posonlyargs + a.args)[0].arg if (a.posonlyargs + a.args) else ""
            if first not in ("self", "cls"):
                return False
            # A method that IGNORES its receiver is still measurable: call_fn passes the
            # input as `self` and the neighbouring inputs as the real parameters, and the
            # body never looks at `self`. Only a receiver the body reads (a property, or a
            # method over state) cannot be built from text.
            for sub in ast.walk(node):
                if isinstance(sub, ast.Name) and sub.id == first:
                    return True
                if isinstance(sub, ast.Attribute) and isinstance(sub.value, ast.Name)                         and sub.value.id == first:
                    return True
            return False
    return False


def resolve_symbol(port_file: str, sym: str, pyfn: str, want_arity):
    """The PoP annotation is not always the function's name: tools/file_state_helpers.c
    carries "/* PoP: epoch @ tools/file_state.py:_fmt_ts */" while the port is
    file_state_fmt_ts. Try the annotated symbol first, then any definition in the same file
    whose name contains the Python name (leading underscores stripped) and whose arity
    matches -- a port is usually named <prefix>_<py_fn>."""
    path = os.path.join(REPO, port_file)
    got = find_def(path, sym)
    if got:
        if want_arity is None:
            return sym, got
        n = len([p for p in split_params(got[1]) if p.strip() and p.strip() != "void"])
        if n == want_arity:
            return sym, got
    base = pyfn.lstrip("_")
    if not base:
        return (sym, got) if got else (None, None)
    try:
        txt = open(path, encoding="utf-8", errors="replace").read()
    except OSError:
        return (sym, got) if got else (None, None)
    best = None
    for m in re.finditer(r"\b([A-Za-z_]\w*" + re.escape(base) + r"\w*)\s*\(", txt):
        cand = m.group(1)
        if cand == sym:
            continue
        d = find_def(path, cand)
        if not d:
            continue
        n = len([p for p in split_params(d[1]) if p.strip() and p.strip() != "void"])
        if want_arity is None or n == want_arity:
            best = (cand, d)
            break
    if best:
        return best
    return (sym, got) if got else (None, None)


def gen_harness(name, label, sym, ret, params, port_file, inputs, pymod="", pyfn="",
                pass_null_token=True):
    ptypes = [param_info(p) for p in split_params(params)]
    if any(p is None for p in ptypes):
        ptypes = [p for p in ptypes if p is not None]
    if len(ptypes) == 0:
        return None, "arity 0"
    if pymod and pyfn and py_is_method(pymod, pyfn):
        return None, "method receiver"
    pa = py_arity(pymod, pyfn) if pymod and pyfn else None
    if pa is not None and pa != len(ptypes):
        return None, "arity mismatch py=%d c=%d" % (pa, len(ptypes))
    for _c, _n, k in ptypes:
        if k == "opaque":
            return None, "param %s" % k
    r = norm_type(ret)
    if re.search(r"(^|[^A-Za-z_])(static|inline)([^A-Za-z_]|$)", r):
        # A static function cannot be linked from the harness TU: wiring it would only
        # produce "multiple storage classes" at build time.
        return None, "not linkable (%s)" % r.split()[0]
    if STR_T.search(r):
        rkind, rtype = "str", r
    elif INT_T.search(r) or "bool" in r or "_Bool" in r:
        rkind, rtype = ("bool" if ("bool" in r or "_Bool" in r) else "int"), r
    else:
        return None, "return %s" % (r or "?")

    # Argument convention, copied from the harnesses that were written by hand:
    #   param 0 is argv[i]; param j>=1 is argv[2 + (idx + j) % n].
    # The refixture's window trick relies on exactly this pairing, and the twin crosses
    # its arguments the same way, so an N-parameter function is testable from a flat list.
    decl_lines, arglist = [], []
    for j, (ctype, _pname, kind) in enumerate(ptypes):
        src = "argv[i]" if j == 0 else "argv[2 + (idx + " + str(j) + ") % n]"
        if kind == "str":
            # "NULL" is the harness convention for the null pointer (the twin maps the same
            # token to None), so it must not arrive as the four characters -- unless the port
            # dereferences it, where one such input would abort the run and the rest could not
            # be measured at all (pass_null_token=False).
            if pass_null_token:
                decl_lines.append('        const char *a%d = strcmp(%s, "NULL") ? %s : NULL;\n'
                                  % (j, src, src))
            else:
                decl_lines.append('        const char *a%d = %s;\n' % (j, src))
            arglist.append("a%d" % j)
        elif kind == "bool":
            arglist.append("(strtol(%s, NULL, 10) != 0)" % src)
        elif kind == "double":
            # A double ARGUMENT converts exactly (strtod); only a double RETURN is
            # unrenderable, because Python prints the shortest round-trip repr.
            arglist.append("strtod(%s, NULL)" % src)
        else:
            arglist.append("(%s)strtol(%s, NULL, 10)" % (ctype, src))
    call = "%s(%s)" % (sym, ", ".join(arglist))

    if rkind == "int" and py_returns_bool(pymod, pyfn):
        rkind = "bool"

    if rkind == "str":
        # The twin renders a None answer as "" (WatercupTwinRuntime.trace), so a NULL from
        # C is "" too; only the ARGUMENT token "NULL" means the null pointer.
        null = ""
        body = ('''        char *r = %s;\n''' % call
                + '''        WCUP_VALSTR(r ? r : "%s");\n''' % null)
        if "const" not in r:
            body += "        free(r);\n"
    elif rkind == "bool":
        body = ('''        int r = (int)%s;\n''' % call
                + '''        WCUP_VALSTR(r ? "True" : "False");\n''')
    else:
        body = '''        WCUP_VALINT(%s);\n''' % call

    hdr = (
        "/* gate: " + name + "\n"
        " *\n"
        " * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal\n"
        " * string \"" + label + "\" without calling anything, so the gate reported PORT BLIND on\n"
        " * every input whatever the port did. The port exists (" + port_file + ", " + rtype + ")\n"
        " * and is called below.\n"
        " */\n"
        "#include <stdio.h>\n"
        "#include <stdlib.h>\n"
        "#include <string.h>\n"
        "#include \"watercup.h\"\n\n"
        "extern " + rtype + " " + sym + "(" + (params or "void") + ");\n\n"
        "int main(int argc, char **argv) {\n"
        "    if (argc < 3) { fprintf(stderr, \"usage: %s " + label + " <input>...\\n\", argv[0]); return 2; }\n"
        "    int n = argc - 2;\n"
        "    for (int i = 2; i < argc; i++) {\n"
        "        int idx = i - 2;\n"
        "        (void)idx;\n"
        "        (void)n;\n"
        + "".join(decl_lines)
        + "        WCUP_BEGIN(\"" + label + "\");\n"
    )
    ftr = (
        "        char cup[32];\n"
        "        WCUP_FINALIZE(cup, sizeof cup);\n"
        "        printf(\"%s\\n\", cup);\n"
        "        WCUP_END(\"" + label + "\");\n"
        "    }\n"
        "    return 0;\n"
        "}\n"
    )
    return hdr + body + ftr, None


def build_index():
    ports = {}
    for root, _d, files in os.walk(os.path.join(REPO, "src")):
        for f in files:
            if not f.endswith(".c"):
                continue
            p = os.path.join(root, f)
            try:
                txt = open(p, encoding="utf-8", errors="replace").read()
            except OSError:
                continue
            if "PoP:" not in txt:
                continue
            for m in POP.finditer(txt):
                sym, mod, fn = m.group(1), m.group(2), m.group(3)
                ports.setdefault((mod, fn), []).append(
                    (sym, os.path.relpath(p, REPO).replace("\\", "/")))
    return ports


def candidates(limit=None, only=None):
    ports = build_index()
    out = []
    for name in sorted(os.listdir(GATES)):
        if only and name not in only:
            continue
        gd = os.path.join(GATES, name)
        h, gj = os.path.join(gd, "harness.c"), os.path.join(gd, "gate.json")
        if not (os.path.exists(h) and os.path.exists(gj)):
            continue
        try:
            htxt = open(h, encoding="utf-8", errors="replace").read()
            g = json.load(open(gj, encoding="utf-8"))
        except (OSError, ValueError):
            continue
        if "gap_sentinel" not in htxt:
            continue
        ent = ports.get((g.get("py_module"), g.get("py_fn")))
        if not ent:
            continue
        syms = {s for s, _ in ent}
        if len(syms) > 1:
            continue          # ambiguous: two ports claim the same origin
        out.append((name, gd, ent[0][0], ent[0][1], g))
        if limit and len(out) >= limit:
            break
    return out


def build_one(gd, g):
    code = r'''
import json, os, sys
sys.path.insert(0, os.path.join(os.getcwd(), "tests", "watercup"))
import wc_run
gd = sys.argv[1]
g = json.load(open(os.path.join(gd, "gate.json"), encoding="utf-8"))
out = wc_run.build_harness(gd, g, force=True)
print("OK", out)
'''
    r = subprocess.run([PY, "-c", code, gd], cwd=REPO, capture_output=True, text=True)
    return (r.returncode == 0 and "OK" in r.stdout), (r.stdout + r.stderr)[-2000:]


def measure(names, workers):
    lst = os.path.join(BUILD, "_rewire_list.txt")
    outj = os.path.join(BUILD, "_rewire_out.jsonl")
    with open(lst, "w", encoding="utf-8") as fh:
        fh.write("\n".join(names) + "\n")
    env = dict(os.environ, WATERCUP_PYTHON=PY)
    r = subprocess.run([WCFAST, "--repo", REPO, "--gates", lst, "--workers", str(workers),
                        "--timeout", "60", "--out", outj], capture_output=True, text=True, env=env)
    verdicts = {}
    if os.path.exists(outj):
        for line in open(outj, encoding="utf-8"):
            line = line.strip()
            if line:
                d = json.loads(line)
                verdicts[d["gate"]] = d
    return verdicts, (r.stdout + r.stderr)[-1500:]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--limit", type=int, default=0)
    ap.add_argument("--workers", type=int, default=8)
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--gate", action="append")
    ap.add_argument("--report", default="")
    a = ap.parse_args()

    cands = candidates(a.limit or None, set(a.gate) if a.gate else None)
    print("candidates: %d" % len(cands), flush=True)
    rows, applied = [], []
    for name, gd, sym, port_file, g in cands:
        harness = os.path.join(gd, "harness.c")
        orig = open(harness, encoding="utf-8", errors="replace").read()
        gorig = open(os.path.join(gd, "gate.json"), encoding="utf-8").read()
        want = py_arity(g.get("py_module", ""), g.get("py_fn", ""))
        real, d = resolve_symbol(port_file, sym, g.get("py_fn", ""), want)
        if not d:
            rows.append((name, "DEF NOT FOUND", "", ""))
            continue
        if real and real != sym:
            print("resolved %s -> %s" % (sym, real), flush=True)
            sym = real
        ret, params = d
        text, why = gen_harness(name, g.get("c_fn") or g.get("py_fn"), sym, ret, params, port_file,
                                g.get("inputs") or [], g.get("py_module", ""), g.get("py_fn", ""))
        if text is None:
            rows.append((name, "SKIP " + why, sym, port_file))
            continue
        if not a.apply:
            rows.append((name, "GENERATED", sym, port_file))
            continue
        # The original stays in git history; a harness.sentinel.c beside it only
        # adds a file the next sweep has to explain. `orig` (in memory) restores on failure.
        open(harness, "w", encoding="utf-8", newline="\n").write(text)
        g2 = dict(g)
        g2["c_fn"] = sym
        # A gate.json can name sources that were deleted or moved (local_models_gaps.c was
        # how _human_gb's harness became unbuildable in the first place). Drop what is not
        # on disk, then add the file the port actually lives in.
        keep = []
        for s in g2.get("extra_src", []):
            if os.path.exists(os.path.join(REPO, s.replace("/", os.sep))):
                keep.append(s)
            else:
                print("pruned missing extra_src: %s (%s)" % (s, name), flush=True)
        if port_file not in keep:
            keep.append(port_file)
        g2["extra_src"] = keep
        open(os.path.join(gd, "gate.json"), "w", encoding="utf-8", newline="\n").write(
            json.dumps(g2, indent=2) + "\n")
        ok, log = build_one(gd, g2)
        if not ok:
            open(harness, "w", encoding="utf-8", newline="\n").write(orig)
            open(os.path.join(gd, "gate.json"), "w", encoding="utf-8").write(gorig)
            tail = " ".join(log.split())[-160:]
            rows.append((name, "BUILD FAIL " + tail, sym, port_file))
            print("BUILD FAIL", name, flush=True)
            continue
        rows.append((name, "BUILT", sym, port_file))
        applied.append(name)
        print("built", name, flush=True)

    if applied:
        verdicts, log = measure(applied, a.workers)

        # A port that dereferences the "NULL" token kills the harness process, and then no
        # input is measured -- not even the ones that would have matched. Rebuild those with
        # the literal text instead, so the remaining cases answer; the twin raises on None and
        # wc_fast skips the refused case, so the verdict stays about the port.
        crashed = [n for n in applied if verdicts.get(n, {}).get("verdict") == "HARNESS FAIL"]
        if crashed:
            again = []
            for name, gd, sym, port_file, g in cands:
                if name not in crashed:
                    continue
                want = py_arity(g.get("py_module", ""), g.get("py_fn", ""))
                real, d = resolve_symbol(port_file, sym, g.get("py_fn", ""), want)
                if real and real != sym:
                    sym = real
                if not d:
                    continue
                text, why = gen_harness(name, g.get("c_fn") or g.get("py_fn"), sym, d[0], d[1],
                                        port_file, g.get("inputs") or [], g.get("py_module", ""),
                                        g.get("py_fn", ""), pass_null_token=False)
                if text is None:
                    continue
                open(os.path.join(gd, "harness.c"), "w", encoding="utf-8", newline="\n").write(text)
                ok, _log = build_one(gd, json.load(open(os.path.join(gd, "gate.json"), encoding="utf-8")))
                if ok:
                    again.append(name)
                    print("rebuilt without NULL token:", name, flush=True)
            if again:
                v2, log2 = measure(again, a.workers)
                verdicts.update(v2)
                print(log2)

        for name, gd, sym, port_file, g in cands:
            if name not in verdicts:
                continue
            d = verdicts[name]
            rows = [r for r in rows if r[0] != name]
            rows.append((name, "%s(%s)" % (d["verdict"], d["classification"]), sym, port_file))
        print(log)
        hist = {}
        for r in rows:
            k = r[1].split("(")[0]
            hist[k] = hist.get(k, 0) + 1
        for k, v in sorted(hist.items(), key=lambda kv: -kv[1]):
            print("%5d  %s" % (v, k))

    if a.report:
        with open(a.report, "w", encoding="utf-8", newline="\n") as fh:
            for r in rows:
                fh.write("\t".join(r) + "\n")
        print("wrote", a.report)


if __name__ == "__main__":
    main()
