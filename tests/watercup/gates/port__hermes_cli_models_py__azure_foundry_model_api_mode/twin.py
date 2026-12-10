'''twin for hermes_cli/models.py:azure_foundry_model_api_mode.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "azure_foundry_model_api_mode"
    C_FN = "ms33_azure_foundry_api_mode_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.models")
        r = mod.azure_foundry_model_api_mode(fx.get("model_name"))
        return "null" if r is None else r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
