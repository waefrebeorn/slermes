"""twin for agent/context_compressor.py:_image_part_label."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_image_part_label"
    C_FN = "cc_image_part_label"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        msg = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        return (getattr(mod.ContextCompressor, '_image_part_label', None) or getattr(mod, '_image_part_label'))(msg)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
