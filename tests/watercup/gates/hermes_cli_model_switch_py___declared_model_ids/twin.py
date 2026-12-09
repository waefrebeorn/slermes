'''twin for hermes_cli/model_switch.py:_declared_model_ids.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_switch.py"
    PY_FN = "_declared_model_ids"
    C_FN = "msw_declared_model_ids_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.model_switch")
        return ",".join(mod._declared_model_ids(fx.get("value")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
