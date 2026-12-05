"""twin for tools/bot_mode_dm.py:_session_title (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/message_agent_tool.py"
    PY_FN = "_session_title"
    C_FN = "bot_mode_dm_session_title"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
