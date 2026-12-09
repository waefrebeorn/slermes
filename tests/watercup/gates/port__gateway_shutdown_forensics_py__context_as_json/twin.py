'''twin for gateway/shutdown_forensics.py:context_as_json.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/shutdown_forensics.py"
    PY_FN = "context_as_json"
    C_FN = "sf_context_as_json_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.shutdown_forensics")
        return mod.context_as_json(fx.get("ctx") or {})

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
