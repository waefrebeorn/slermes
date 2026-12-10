'''twin for hermes_cli/models.py:_extract_model_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_extract_model_name"
    C_FN = "ms33_extract_model_name_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.models")
        r = mod._extract_model_name(fx.get("entry"))
        return "null" if r is None else r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
