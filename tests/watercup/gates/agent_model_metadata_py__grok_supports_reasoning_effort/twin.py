"""twin for agent/model_metadata.py:grok_supports_reasoning_effort."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "grok_supports_reasoning_effort"
    C_FN = "grok_supports_reasoning_effort"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.model_metadata")
        return "true" if mod.grok_supports_reasoning_effort(fx.get("model")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
