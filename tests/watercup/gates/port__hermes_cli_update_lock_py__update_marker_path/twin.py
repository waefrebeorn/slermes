'''twin for hermes_cli/update_lock.py:update_marker_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_lock.py"
    PY_FN = "update_marker_path"
    C_FN = "ul38_update_marker_path_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import os as _os
        import hermes_constants as _hc
        mod = _sys.modules.get("hermes_cli.update_lock")
        _orig_root = getattr(_hc, "get_default_hermes_root", None)
        _orig_env = _os.environ.get("HERMES_HOME")
        _orig_home = getattr(_os.path, "expanduser", None)
        from pathlib import Path as _P
        _orig_homedir = _P.home
        if fx.get("import_fails"):
            pass
        else:
            if _orig_root is not None:
                _hc.get_default_hermes_root = lambda: _P(fx.get("root") or "")
        if fx.get("env_home") is None:
            _os.environ.pop("HERMES_HOME", None)
        else:
            _os.environ["HERMES_HOME"] = fx.get("env_home")
        _P.home = classmethod(lambda cls: _P(fx.get("home") or ""))
        try:
            return str(mod.update_marker_path())
        finally:
            if _orig_root is not None:
                _hc.get_default_hermes_root = _orig_root
            if _orig_env is None:
                _os.environ.pop("HERMES_HOME", None)
            else:
                _os.environ["HERMES_HOME"] = _orig_env
            _P.home = _orig_homedir

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
