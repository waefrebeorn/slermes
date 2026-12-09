'''twin for hermes_cli/providers.py:host_mandated_api_mode.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/providers.py"
    PY_FN = "host_mandated_api_mode"
    C_FN = "pv_host_mandated_mode_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.providers")
        r = mod.host_mandated_api_mode(fx.get("base_url") or "")
        return "null" if r is None else r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
