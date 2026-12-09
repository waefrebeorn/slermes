"""twin for agent/moonshot_schema.py:is_moonshot_model."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/moonshot_schema.py"
    PY_FN = "is_moonshot_model"
    C_FN = "is_moonshot_model"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.moonshot_schema")
        return "true" if mod.is_moonshot_model(fx.get("model")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
