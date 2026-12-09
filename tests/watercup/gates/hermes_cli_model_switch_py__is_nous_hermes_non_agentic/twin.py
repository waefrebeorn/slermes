'''twin for hermes_cli/model_switch.py:is_nous_hermes_non_agentic.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_switch.py"
    PY_FN = "is_nous_hermes_non_agentic"
    C_FN = "msw_is_nous_non_agentic_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.model_switch")
        return "true" if mod.is_nous_hermes_non_agentic(fx.get("model_name")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
