"""twin for agent/conversation_compression.py:is_compaction_progress_status."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "is_compaction_progress_status"
    C_FN = "cc_is_compaction_progress_status"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.conversation_compression")
        text = fx.get("text") or ""
        if fx.get("marked"):
            text = mod.CompactionProgressText(text)
        return "true" if mod.is_compaction_progress_status(text) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
