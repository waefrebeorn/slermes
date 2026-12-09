'''twin for cli.py:_normalize_moa_model.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_normalize_moa_model"
    C_FN = "cli_normalize_moa_model_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("cli")
        p, m = mod._normalize_moa_model(fx.get("model"))
        return "%s|%s" % ("moa" if p else "none", "null" if m is None else m)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
