'''twin for hermes_cli/linux_desktop_entry.py:is_supported.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/linux_desktop_entry.py"
    PY_FN = "is_supported"
    C_FN = "lde32_is_supported_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.linux_desktop_entry")
        _orig = _sys.platform
        _sys.platform = fx.get("platform") or ""
        try:
            return "true" if mod.is_supported() else "false"
        finally:
            _sys.platform = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
