'''twin for hermes_cli/worktree_gc.py:_tree_size_mb.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/worktree_gc.py"
    PY_FN = "_tree_size_mb"
    C_FN = "wtg40_tree_size_mb_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        import hermes_cli._subprocess_compat as _compat
        mod = _sys.modules.get("hermes_cli.worktree_gc")
        _orig = getattr(_compat, "bounded_probe_run", None)
        if fx.get("raises"):
            def _boom(*a, **k):
                raise RuntimeError("probe boom")
            if _orig is not None:
                _compat.bounded_probe_run = _boom
        else:
            _res = _types.SimpleNamespace(returncode=fx.get("rc") or 0, stdout=fx.get("stdout"))
            if _orig is not None:
                _compat.bounded_probe_run = lambda *a, **k: _res
        try:
            _r = mod._tree_size_mb(_types.SimpleNamespace(__str__=lambda self: "x")() if False else __import__("pathlib").Path("x"))
            return "null" if _r is None else str(_r)
        finally:
            if _orig is not None:
                _compat.bounded_probe_run = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
