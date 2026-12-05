"""twin for hermes_cli/main.py:cmd_insights (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main_agent_cmds.py"
    PY_FN = "cmd_insights"
    C_FN = "cmd_insights"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
