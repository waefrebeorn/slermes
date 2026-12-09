'''twin for hermes_cli/default_soul.py:_normalize_soul.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/default_soul.py"
    PY_FN = "_normalize_soul"
    C_FN = "ds26_normalize_soul_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.default_soul")
        return mod._normalize_soul(fx.get("text") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
