'''twin for hermes_cli/setup_hidden_env.py:is_setup_hidden_env.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/setup_hidden_env.py"
    PY_FN = "is_setup_hidden_env"
    C_FN = "she_is_hidden_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.setup_hidden_env")
        return "true" if mod.is_setup_hidden_env(fx.get("name") or "") else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
