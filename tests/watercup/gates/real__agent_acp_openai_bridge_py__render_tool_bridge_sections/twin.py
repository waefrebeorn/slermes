"""twin for agent/acp_openai_bridge.py:render_tool_bridge_sections.

The reference returns a list of strings built with json.dumps(..., ensure_ascii=False); the port emits the same
text. The twin folds json.dumps of the list with ensure_ascii=False so raw UTF-8 compares like for like.
"""
import json as _j

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/acp_openai_bridge.py"
    PY_FN = "render_tool_bridge_sections"
    C_FN = "render_tool_bridge_sections"

    def call(self, inp, inputs, idx=0):
        fx = inp if isinstance(inp, dict) else _j.loads(inp)
        return self._fn(fx.get("tools"), fx.get("tool_choice"), allowlist=fx.get("allowlist"))

    def norm(self, c, result):
        c.valstr(_j.dumps(result, ensure_ascii=False))


_t = _Twin()
trace = _t.trace
run = _t.run
