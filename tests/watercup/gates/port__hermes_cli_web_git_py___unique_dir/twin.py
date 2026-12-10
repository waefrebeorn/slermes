'''twin for hermes_cli/web_git.py:_unique_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_git.py"
    PY_FN = "_unique_dir"
    C_FN = "wg38_unique_dir_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import os as _os
        from pathlib import Path as _P
        mod = _sys.modules.get("hermes_cli.web_git")
        _orig = _os.path.exists
        _taken = set(fx.get("existing") or [])
        _os.path.exists = lambda p: str(p) in _taken
        try:
            return str(mod._unique_dir(fx.get("base") or ""))
        finally:
            _os.path.exists = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
