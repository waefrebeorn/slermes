'''twin for hermes_cli/kanban_db.py:kanban_home.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db.py"
    PY_FN = "kanban_home"
    C_FN = "kb30_kanban_home_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        from pathlib import Path as _P
        import os as _os
        import hermes_constants as _hc
        mod = _sys.modules.get("hermes_cli.kanban_db")
        _orig_env = _os.environ.get("HERMES_KANBAN_HOME")
        if fx.get("env") is None:
            _os.environ.pop("HERMES_KANBAN_HOME", None)
        else:
            _os.environ["HERMES_KANBAN_HOME"] = fx.get("env")
        _orig_root = getattr(_hc, "get_default_hermes_root", None)
        if _orig_root is not None:
            _hc.get_default_hermes_root = lambda: _P(fx.get("root") or "")
        _orig_eu = _os.path.expanduser
        def _eu(p):
            if isinstance(p, str) and p.startswith("~"):
                return (fx.get("home") or "") + p[1:]
            return p
        _os.path.expanduser = _eu
        try:
            return str(mod.kanban_home())
        finally:
            _os.path.expanduser = _orig_eu
            if _orig_root is not None:
                _hc.get_default_hermes_root = _orig_root
            if _orig_env is None:
                _os.environ.pop("HERMES_KANBAN_HOME", None)
            else:
                _os.environ["HERMES_KANBAN_HOME"] = _orig_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
