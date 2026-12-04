"""twin for agent/learning_graph_render.py:derive_palette (thin: shared runtime, cross-OS)."""
import json

from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/learning_graph_render.py"
    PY_FN = "derive_palette"
    C_FN = "derive_palette"

    def norm(self, c, result):
        # The C port emits a compact JSON object; str(dict) is Python repr with spaces and
        # single quotes, so all five cups differed on punctuation alone. Insertion order of
        # the dict matches the port's key order (primary, memory, skill, label, dim, bg).
        if isinstance(result, dict):
            c.valstr(json.dumps(result, separators=(",", ":")))
        else:
            c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
