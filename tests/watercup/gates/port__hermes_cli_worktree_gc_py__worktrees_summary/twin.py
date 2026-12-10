'''twin for hermes_cli/worktree_gc.py:worktrees_summary.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/worktree_gc.py"
    PY_FN = "worktrees_summary"
    C_FN = "wtg40_worktrees_summary_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        from pathlib import Path as _P
        mod = _sys.modules.get("hermes_cli.worktree_gc")
        _dirs = list(fx.get("dirs") or [])
        _sizes = list(fx.get("sizes") or [])
        class _FakePath:
            def __init__(self, p):
                self._p = str(p)
            def __truediv__(self, other):
                return _FakePath(self._p + "/" + str(other))
            def exists(self):
                return bool(fx.get("exists"))
            def iterdir(self):
                if fx.get("iter_raises"):
                    raise OSError("iter boom")
                return [_types.SimpleNamespace(is_dir=lambda: True) for _ in _dirs]
        _orig_path = getattr(mod, "Path", None)
        _o2 = getattr(mod, "_tree_size_mb", None)
        if _orig_path is not None:
            mod.Path = _FakePath
        _idx = [0]
        def _fake_size(p, timeout = 30):
            _v = _sizes[_idx[0]] if _idx[0] < len(_sizes) else None
            _idx[0] += 1
            return _v
        if _o2 is not None:
            mod._tree_size_mb = _fake_size
        try:
            _c, _t = mod.worktrees_summary("repo", size_below_count=fx.get("size_below"))
            return "%s|%s" % (_c, _t if _t is not None else "null")
        finally:
            if _orig_path is not None:
                mod.Path = _orig_path
            if _o2 is not None:
                mod._tree_size_mb = _o2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
