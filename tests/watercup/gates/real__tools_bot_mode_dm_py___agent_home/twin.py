"""twin for tools/bot_mode_dm.py:_agent_home (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/message_agent_tool.py"
    PY_FN = "_agent_home"
    C_FN = "_agent_home"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
