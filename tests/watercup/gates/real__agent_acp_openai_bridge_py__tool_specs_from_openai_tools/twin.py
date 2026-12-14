"""twin for agent/acp_openai_bridge.py:tool_specs_from_openai_tools.

The port takes the tools payload as JSON text; the reference takes already-parsed objects. The twin parses
the fixture, calls the reference with the same arguments, and folds json.dumps(result) -- which is exactly
what json_dumps_default() emits on the C side ("", " separators, ensure_ascii).
"""
import json as _j

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/acp_openai_bridge.py"
    PY_FN = "tool_specs_from_openai_tools"
    C_FN = "tool_specs_from_openai_tools"

    def call(self, inp, inputs, idx=0):
        fx = inp if isinstance(inp, dict) else _j.loads(inp)
        return self._fn(fx.get("tools"), allowlist=fx.get("allowlist"))

    def norm(self, c, result):
        c.valstr(_j.dumps(result))


_t = _Twin()
trace = _t.trace
run = _t.run
