'''twin for hermes_cli/codex_models.py:_add_forward_compat_models.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/codex_models.py"
    PY_FN = "_add_forward_compat_models"
    C_FN = "cm_add_forward_compat_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.codex_models")
        return ",".join(mod._add_forward_compat_models(fx.get("model_ids") or []))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
