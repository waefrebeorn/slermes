'''twin for hermes_cli/uninstall.py:_is_windows.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/uninstall.py"
    PY_FN = "_is_windows"
    C_FN = "un37_is_windows_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.uninstall")
        _orig = _sys.platform
        _sys.platform = fx.get("platform") or ""
        try:
            return "true" if mod._is_windows() else "false"
        finally:
            _sys.platform = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
