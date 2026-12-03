"""twin for agent/learning_graph_render.py:format_date (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/learning_graph_render.py"
    PY_FN = "format_date"
    C_FN = "format_date"

    # float() matters: Python's format_date tests `if ts`, and the string "0.0" is
    # truthy while the number 0.0 is not. Handing the fn text would make ts=0.0
    # render as the epoch here and "unknown" in C.
    def call(self, inp, inputs, idx=0):
        return self._fn(float(inp))

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
