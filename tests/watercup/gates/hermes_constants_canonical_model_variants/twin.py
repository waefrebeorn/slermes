'''twin for hermes_constants.py:_canonical_model_variants.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_constants.py"
    PY_FN = "_canonical_model_variants"
    C_FN = "hc_canonical_variants_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_constants")
        return ",".join(mod._canonical_model_variants(fx.get("model") or ""))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
