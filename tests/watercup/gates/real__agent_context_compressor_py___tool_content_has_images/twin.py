"""twin for agent/context_compressor.py:_tool_content_has_images."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_tool_content_has_images"
    C_FN = "cc_tool_content_has_images"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        return "true" if (getattr(mod.ContextCompressor, '_tool_content_has_images', None) or getattr(mod, '_tool_content_has_images'))(fx.get("content")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
