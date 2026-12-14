"""twin for hermes_cli/main.py:cmd_monitoring (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main_agent_cmds.py"
    PY_FN = "cmd_monitoring"
    C_FN = "hermes_cli_main_cmd_monitoring"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
