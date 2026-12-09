'''twin for gateway/shutdown_forensics.py:parse_systemd_duration_to_us.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/shutdown_forensics.py"
    PY_FN = "parse_systemd_duration_to_us"
    C_FN = "sf_parse_systemd_us_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.shutdown_forensics")
        r = mod.parse_systemd_duration_to_us(fx.get("raw") or "")
        return "null" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
