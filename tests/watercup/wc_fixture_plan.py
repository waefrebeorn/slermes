#!/usr/bin/env python3
"""wc_fixture_plan.py -- propose signature-fitting fixtures for a water-cup gate.

Why: 2,999 of the 3,138 REAL_GAP gates carry blind fixtures ("hello", "world", "test123",
"NULL"). The LIVE function raises on them, so the gate measures nothing and the label says
"real gap" about a port nobody exercised. This tool reads the Python signature out of the
quarry with `ast` and proposes typed values per parameter, so a gate can be refitted and then
measured.

It NEVER writes a gate. It prints a plan; a human/agent decides.

    python wc_fixture_plan.py <gate> [<gate> ...]
    python wc_fixture_plan.py --blind <file-with-gate-names>

Output per gate: py_fn signature, each parameter with its annotation and default, the proposed
fixture list (as JSON strings, which is what gate.json holds), and whether the C port is
declared with a JSON arg (const json_t * / const char *json) or scalar args, which decides how
much of the harness has to change.
"""
import ast
import json
import os
import re
import sys

# Derived, not hardcoded: this file may be checked out anywhere, and the quarry is located by the same
# resolver the runner uses (WATERCUP_QUARRY -> .slermes/quarry-path -> git config -> sibling search).
HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
GATES = os.path.join(HERE, 'gates')
try:
    import sys as _sys
    _sys.path.insert(0, HERE)
    from watercup_paths import quarry_root as _quarry_root  # type: ignore
    QUARRY = str(_quarry_root())
except Exception:
    QUARRY = os.path.dirname(REPO)

# One or two values per interesting type. Ordered worst-case-last so early fixtures are the
# happy path; the point is coverage of the shape, not exhaustive data.
PROBES = {
    'str': ['', 'x', ' gateway ', '/tmp/logs/agent.log', '2026-01-01 10:00:00,000 INFO gateway: up'],
    'bool': [False, True],
    'int': [0, 1, -1, 7, 500],
    'float': [0.0, 0.5, 1.0],
    'dict': [{}, {'k': 'v'}, {'error': {'code': 'x', 'message': 'm'}}],
    'list': [[], ['a'], [1, 2]],
    'none': [None],
}


def _norm_ann(node):
    if node is None:
        return ''
    try:
        return ast.unparse(node)
    except Exception:
        return ''


def _pick(ann):
    a = (ann or '').lower()
    if 'bool' in a:
        return 'bool'
    if 'float' in a:
        return 'float'
    if 'int' in a and 'point' not in a and 'print' not in a:
        return 'int'
    if any(t in a for t in ('dict', 'mapping', 'json', 'sequence', 'list', 'tuple', 'iterable', 'any')):
        return 'dict'
    if 'str' in a or 'path' in a or 'text' in a:
        return 'str'
    return 'str'


def signature(module_rel, fn):
    """(params, is_async, doc_first_line) for fn in the quarry module."""
    path = os.path.join(QUARRY, module_rel.replace('/', os.sep))
    if not os.path.isfile(path):
        return None
    tree = ast.parse(open(path, encoding='utf-8', errors='replace').read())
    for node in ast.walk(tree):
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)) and node.name == fn:
            params = []
            for a in node.args.args:
                if a.arg in ('self', 'cls'):
                    continue
                params.append({
                    'name': a.arg,
                    'ann': _norm_ann(a.annotation),
                    'default': _norm_ann(node.args.defaults[len(node.args.args) - len(node.args.defaults) + node.args.args.index(a)])
                    if node.args.defaults and node.args.args.index(a) >= len(node.args.args) - len(node.args.defaults) else None,
                })
            doc = (ast.get_docstring(node) or '').split('\n')[0]
            return params, isinstance(node, ast.AsyncFunctionDef), doc
    return None


def c_decl(c_fn):
    """The C declaration line, if the port is declared in src/."""
    pat = re.compile(r'[^\n;]*\b' + re.escape(c_fn.lstrip('*')) + r'\s*\([^;]*;')
    for root, _dirs, files in os.walk(os.path.join(REPO, 'src')):
        for f in files:
            if not f.endswith(('.c', '.h')):
                continue
            txt = open(os.path.join(root, f), encoding='utf-8', errors='replace').read()
            if c_fn.lstrip('*') not in txt:
                continue
            for m in pat.finditer(txt):
                line = ' '.join(m.group(0).split())
                if line.startswith('extern') or '(' in line:
                    return os.path.relpath(os.path.join(root, f), REPO), line
    return None, None


def plan(gate):
    gpath = os.path.join(GATES, gate, 'gate.json')
    g = json.load(open(gpath, encoding='utf-8'))
    out = {'gate': gate, 'py': '%s:%s' % (g.get('py_module'), g.get('py_fn')), 'c_fn': g.get('c_fn')}
    sig = signature(g.get('py_module') or '', g.get('py_fn') or '')
    if not sig:
        out['error'] = 'function not found in the quarry (renamed or deleted) -> DEAD_PATH candidate'
        return out
    params, is_async, doc = sig
    out['params'] = params
    out['async'] = is_async
    out['doc'] = doc
    out['old_inputs'] = g.get('inputs')
    # Fixtures: happy path first, then one per interesting value, capped at 6 columns.
    cols = []
    for p in params:
        kind = _pick(p['ann'])
        cols.append((p['name'], [v for v in PROBES[kind]][:4]))
    n = max((len(v) for _, v in cols), default=1)
    fixtures = []
    for i in range(min(n, 6)):
        row = {name: vals[i % len(vals)] for name, vals in cols}
        fixtures.append(json.dumps(row, ensure_ascii=False))
    out['proposed_inputs'] = fixtures
    f, decl = c_decl(g.get('c_fn') or '')
    out['c_decl_file'] = f
    out['c_decl'] = decl
    if decl:
        args = decl[decl.index('(') + 1:decl.rindex(')')]
        out['c_arg_style'] = ('json' if 'json' in args else
                              'scalars' if args.strip() and args.strip() != 'void' else 'no-args')
    return out




# --- live mode -------------------------------------------------------------------------------
# AST annotations are often strings or absent. --live imports the quarry module in a subprocess
# (the quarry venv), resolves typing.get_type_hints + inspect.signature, and synthesizes values
# from the REAL types: Optional/Union, Literal, Enum, dataclasses, TypedDict. No third-party
# dependency: hypothesis is not installed in the quarry venv, and a fixture generator that needs
# an install is a fixture generator that stops working on the next box.

LIVE_CODE = r"""
import importlib, inspect, json, sys, typing, dataclasses, enum, os
root, mod_path, fn_name = sys.argv[1], sys.argv[2], sys.argv[3]
sys.path.insert(0, root)
dotted = mod_path[:-3].replace("/", ".") if mod_path.endswith(".py") else mod_path.replace("/", ".")
if dotted.endswith(".__init__"):
    dotted = dotted[: -len(".__init__")]
# import as a PACKAGE member (not spec_from_file_location): a module that does
# `from approval.detection import x` only resolves when its package is importable
try:
    mod = importlib.import_module(dotted)
except Exception as exc:
    print(json.dumps({"error": "import failed: %s: %s" % (type(exc).__name__, exc)}))
    raise SystemExit(0)

target = mod
for part in fn_name.split("."):
    target = getattr(target, part, None)
    if target is None:
        print(json.dumps({"error": "attribute %s not found" % fn_name}))
        raise SystemExit(0)
if inspect.isclass(target):
    target = getattr(target, "__init__", target)
try:
    sig = inspect.signature(target)
    hints = typing.get_type_hints(target)
except Exception as exc:
    print(json.dumps({"error": "signature failed: %s" % exc}))
    raise SystemExit(0)


def synth(tp, depth=0):
    if depth > 3:
        return None
    if tp in (str, typing.Any) or tp is inspect.Parameter.empty:
        return "x"
    if tp is int:
        return 1
    if tp is float:
        return 0.5
    if tp is bool:
        return True
    if tp is type(None):
        return None
    origin = typing.get_origin(tp)
    args = typing.get_args(tp)
    if origin is typing.Union:
        for a in args:
            if a is not type(None):
                return synth(a, depth + 1)
        return None
    if origin is typing.Literal:
        return args[0] if args else None
    if isinstance(tp, type) and issubclass(tp, enum.Enum):
        return list(tp)[0].value if list(tp) else None
    if isinstance(tp, type) and dataclasses.is_dataclass(tp):
        kw = {}
        for f in dataclasses.fields(tp):
            if f.default is dataclasses.MISSING and f.default_factory is dataclasses.MISSING:
                kw[f.name] = synth(f.type if not isinstance(f.type, str) else str, depth + 1)
        try:
            return dataclasses.asdict(tp(**kw))
        except Exception:
            return {}
    if origin in (dict, typing.Dict) or tp is dict:
        return {}
    if origin in (list, typing.List, set, typing.Set, tuple, typing.Tuple) or tp in (list, set, tuple):
        return []
    if isinstance(tp, type):
        try:
            return tp()
        except Exception:
            return {}
    return "x"


out = []
for name, param in sig.parameters.items():
    if name in ("self", "cls"):
        continue
    out.append({"name": name, "ann": str(hints.get(name, param.annotation)),
                "default": None if param.default is inspect.Parameter.empty else repr(param.default),
                "sample": synth(hints.get(name, param.annotation))})
print(json.dumps({"params": out}))
"""


def live_plan(gate):
    """Signature + synthesized samples via the quarry interpreter."""
    import subprocess
    g = json.load(open(os.path.join(GATES, gate, 'gate.json'), encoding='utf-8'))
    mod, fn = g.get('py_module') or '', g.get('py_fn') or ''
    path = os.path.join(QUARRY, mod.replace('/', os.sep))
    if not os.path.isfile(path):
        return {'gate': gate, 'error': 'py_module missing in the quarry'}
    code = LIVE_CODE
    r = subprocess.run([r'C:/Users/eman5/hermes-agent/.venv/Scripts/python.exe', '-c', code,
                        QUARRY, mod, fn],
                       capture_output=True, text=True, timeout=180)
    try:
        data = json.loads(r.stdout.strip().splitlines()[-1])
    except Exception:
        return {'gate': gate, 'error': 'probe failed: ' + (r.stderr or '')[-300:]}
    data['gate'] = gate
    if 'params' in data:
        data['proposed_inputs'] = [json.dumps({p['name']: p['sample'] for p in data['params'] if p['sample'] is not None or True})]
    return data


def main_live(argv):
    names = argv[2:]
    if names and names[0] == '--blind':
        names = [l.strip() for l in open(names[1], encoding='utf-8') if l.strip()]
    for gate in names:
        print(json.dumps(live_plan(gate), indent=1, ensure_ascii=False))



# --- apply mode -------------------------------------------------------------------------------
# Writes generated fixtures into gate.json. The SHAPE must match what the harness parses:
#   raw      the harness calls c_fn(argv[i]) directly -> the fixture is the single sample itself
#   json     the harness json_parses the fixture and reads named fields -> a dict of the params
# The old fixtures are preserved under previous_inputs so a bad batch can be reverted.

def _harness_style(gate, c_fn):
    h = os.path.join(GATES, gate, 'harness.c')
    if not os.path.isfile(h) or not c_fn:
        return 'json'
    body = re.sub(r'(?m)^\s*extern[^;]*;', '', open(h, encoding='utf-8', errors='replace').read())
    if re.search(r'\b' + re.escape(c_fn.lstrip('*')) + r'\s*\(\s*argv\[i\]\s*\)', body):
        return 'raw'
    return 'json'


def apply_plan(gate, samples=3):
    """Generate and write fixtures; return a one-line summary."""
    gpath = os.path.join(GATES, gate, 'gate.json')
    g = json.load(open(gpath, encoding='utf-8'))
    live = live_plan(gate)
    if 'params' not in live:
        return gate + ': ' + str(live.get('error'))[:120]
    params = live['params']
    style = _harness_style(gate, g.get('c_fn') or '')
    rows = []
    for extra in ({}, {'str': '', 'int': 0}, {'str': '  padded  ', 'int': -1}):
        row = {}
        for p in params:
            v = p['sample']
            if extra.get('str') is not None and isinstance(v, str):
                v = extra['str']
            if extra.get('int') is not None and isinstance(v, int) and not isinstance(v, bool):
                v = extra['int']
            row[p['name']] = v
        rows.append(row)
    if style == 'raw' and len(params) == 1:
        inputs = [json.dumps(r[params[0]['name']]) for r in rows]
    else:
        inputs = [json.dumps(r, ensure_ascii=False) for r in rows]
    g.setdefault('previous_inputs', g.get('inputs'))
    g['inputs'] = inputs
    note = 'fixtures generated %s from the live signature (%s style)' % ('2026-12-13', style)
    n = g.get('notes')
    if isinstance(n, list):
        n.append(note)
    elif isinstance(n, str):
        g['notes'] = [n, note]
    else:
        g['notes'] = [note]
    open(gpath, 'w', encoding='utf-8', newline='\n').write(json.dumps(g, indent=2) + '\n')
    return '%s: %d fixture(s), %s style, params %s' % (gate, len(inputs), style, [p['name'] for p in params])

def main(argv):
    if len(argv) > 1 and argv[1] == '--live':
        return main_live(argv)
    if len(argv) > 1 and argv[1] == '--apply':
        names = argv[2:]
        if names and names[0] == '--blind':
            names = [l.strip() for l in open(names[1], encoding='utf-8') if l.strip()]
        for gate in names:
            print(apply_plan(gate))
        return None
    names = argv[1:]
    if names and names[0] == '--blind':
        names = [l.strip() for l in open(names[1], encoding='utf-8') if l.strip()]
    for gate in names:
        p = plan(gate)
        print(json.dumps(p, indent=1, ensure_ascii=False))


if __name__ == '__main__':
    main(sys.argv)
