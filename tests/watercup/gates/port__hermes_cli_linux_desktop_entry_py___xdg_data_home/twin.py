'''twin for hermes_cli/linux_desktop_entry.py:_xdg_data_home.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/linux_desktop_entry.py"
    PY_FN = "_xdg_data_home"
    C_FN = "lde32_xdg_data_home_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        from pathlib import Path as _P
        import os as _os
        mod = _sys.modules.get("hermes_cli.linux_desktop_entry")
        _orig_env = _os.environ.get("XDG_DATA_HOME")
        if fx.get("env") is None:
            _os.environ.pop("XDG_DATA_HOME", None)
        else:
            _os.environ["XDG_DATA_HOME"] = fx.get("env")
        _orig_home = _P.home
        _P.home = classmethod(lambda cls: _P(fx.get("home") or ""))
        _orig_eu = _os.path.expanduser
        def _eu(p):
            if isinstance(p, str) and p.startswith("~"):
                return (fx.get("home") or "") + p[1:]
            return p
        _os.path.expanduser = _eu
        try:
            return str(mod._xdg_data_home())
        finally:
            _os.path.expanduser = _orig_eu
            _P.home = _orig_home
            if _orig_env is None:
                _os.environ.pop("XDG_DATA_HOME", None)
            else:
                _os.environ["XDG_DATA_HOME"] = _orig_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
