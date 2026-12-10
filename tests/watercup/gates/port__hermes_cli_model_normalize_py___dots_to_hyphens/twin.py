'''twin for hermes_cli/model_normalize.py:_dots_to_hyphens.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_normalize.py"
    PY_FN = "_dots_to_hyphens"
    C_FN = "mn33_dots_to_hyphens_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.model_normalize")
        return mod._dots_to_hyphens(fx.get("model_name") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
