'''twin for hermes_cli/kanban_db_dispatch.py:_safe_which_no_cwd.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_dispatch.py"
    PY_FN = "_safe_which_no_cwd"
    C_FN = "kbd30_safe_which_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import os as _os
        mod = _sys.modules.get("hermes_cli.kanban_db_dispatch")
        _orig_env = _os.environ.get("PATH")
        _orig_pe = _os.environ.get("PATHEXT")
        _orig_sep = _os.pathsep
        _os.pathsep = ";" if fx.get("is_windows") else ":"
        _os.environ["PATH"] = fx.get("path_env") or ""
        if fx.get("pathext") is not None:
            _os.environ["PATHEXT"] = fx.get("pathext")
        _orig_iu = _os.path.isfile
        _orig_acc = _os.access
        _orig_eu = _os.path.expanduser
        _files = fx.get("files") or {}
        _execs = fx.get("executable") or {}
        def _eu(p):
            if isinstance(p, str) and p.startswith("~"):
                return (fx.get("home") or "") + p[1:]
            return p
        def _isfile(p):
            _d, _b = _os.path.split(p)
            return _b in (_files.get(_d) or []) or _b in (_files.get(_d.replace(chr(92), "/")) or [])
        def _acc(p, m):
            _d, _b = _os.path.split(p)
            return _b in (_execs.get(_d) or []) or _b in (_execs.get(_d.replace(chr(92), "/")) or [])
        _os.path.expanduser = _eu
        _os.path.isfile = _isfile
        _os.access = _acc
        _orig_win = getattr(mod._kb, "_IS_WINDOWS", None)
        if _orig_win is not None:
            mod._kb._IS_WINDOWS = bool(fx.get("is_windows"))
        try:
            r = mod._safe_which_no_cwd(fx.get("command") or "")
            return "null" if r is None else r
        finally:
            _os.path.expanduser = _orig_eu
            _os.path.isfile = _orig_iu
            _os.access = _orig_acc
            if _orig_win is not None:
                mod._kb._IS_WINDOWS = _orig_win
            if _orig_env is None:
                _os.environ.pop("PATH", None)
            else:
                _os.environ["PATH"] = _orig_env
            if _orig_pe is None:
                _os.environ.pop("PATHEXT", None)
            else:
                _os.environ["PATHEXT"] = _orig_pe
            _os.pathsep = _orig_sep

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
