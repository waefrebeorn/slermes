'''twin for hermes_cli/config.py:normalize_extra_headers.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "normalize_extra_headers"
    C_FN = "cfg_normalize_extra_headers_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.config")
        r = mod.normalize_extra_headers(fx.get("value"))
        return ";".join("%s=%s" % (k, v) for k, v in r.items())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
