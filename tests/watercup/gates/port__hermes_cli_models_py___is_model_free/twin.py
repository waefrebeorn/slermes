'''twin for hermes_cli/models.py:_is_model_free.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_is_model_free"
    C_FN = "ms33_is_model_free_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.models")
        return "true" if mod._is_model_free(fx.get("model_id") or "", fx.get("pricing") or {}) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
