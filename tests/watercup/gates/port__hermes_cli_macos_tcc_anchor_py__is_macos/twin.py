'''twin for hermes_cli/macos_tcc_anchor.py:is_macos.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/macos_tcc_anchor.py"
    PY_FN = "is_macos"
    C_FN = "tcc32_is_macos_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import platform as _plat
        mod = _sys.modules.get("hermes_cli.macos_tcc_anchor")
        _orig = _plat.system
        _plat.system = lambda: fx.get("system") or ""
        try:
            return "true" if mod.is_macos() else "false"
        finally:
            _plat.system = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
