'''twin for hermes_cli/runtime_provider.py:_parse_api_mode.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/runtime_provider.py"
    PY_FN = "_parse_api_mode"
    C_FN = "rp_parse_api_mode_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.runtime_provider")
        import agent.transports as _tr
        orig = getattr(_tr, "registered_api_modes", None)
        if orig is not None:
            _tr.registered_api_modes = lambda: set(fx.get("registered") or [])
        try:
            r = mod._parse_api_mode(fx.get("raw"))
            return "null" if r is None else r
        finally:
            if orig is not None:
                _tr.registered_api_modes = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
