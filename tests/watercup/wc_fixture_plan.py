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

REPO = 'C:/Users/eman5/slermes'
QUARRY = 'C:/Users/eman5/hermes-agent'
GATES = os.path.join(REPO, 'tests', 'watercup', 'gates')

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


def main(argv):
    names = argv[1:]
    if names and names[0] == '--blind':
        names = [l.strip() for l in open(names[1], encoding='utf-8') if l.strip()]
    for gate in names:
        p = plan(gate)
        print(json.dumps(p, indent=1, ensure_ascii=False))


if __name__ == '__main__':
    main(sys.argv)
