"""twin for hermes_state.py:_is_stale_tool_call_marker_message (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/conversation/_store/core.py"
    PY_FN = "_is_stale_tool_call_marker_message"
    C_FN = "_is_stale_tool_call_marker_message"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
