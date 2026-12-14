"""twin for agent/subagents/output_schema.py:extract_json_candidate -- fixture is the JSON string value."""
import json as _j
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/output_schema.py"
    PY_FN = "extract_json_candidate"
    C_FN = "extract_json_candidate"

    def call(self, inp, inputs, idx=0):
        return self._fn(_j.loads(inp))

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
