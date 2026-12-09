'''twin for hermes_cli/azure_detect.py:_strip_trailing_v1.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/azure_detect.py"
    PY_FN = "_strip_trailing_v1"
    C_FN = "az_strip_trailing_v1_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.azure_detect")
        return mod._strip_trailing_v1(fx.get("url") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
