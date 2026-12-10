"""twin for hermes_cli/kanban_db_dispatch.py:_absolute_hermes_path."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_dispatch.py"
    PY_FN = "_absolute_hermes_path"
    C_FN = "kbd29_absolute_hermes_path_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        import ntpath as _ntp
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.kanban_db_dispatch")
        _orig_eu = _os.path.expanduser
        _orig_cwd = _os.getcwd
        _orig_abs = _os.path.abspath
        def _eu(p):
            if isinstance(p, str) and p.startswith("~"):
                return (fx.get("home") or "") + p[1:]
            return p
        _os.path.expanduser = _eu
        _os.getcwd = lambda: fx.get("cwd") or ""
        _os.path.abspath = lambda p: _ntp.normpath(_ntp.join(fx.get("cwd") or "", p))
        try:
            return mod._absolute_hermes_path(fx.get("path") or "")
        finally:
            _os.path.expanduser = _orig_eu
            _os.getcwd = _orig_cwd
            _os.path.abspath = _orig_abs

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
