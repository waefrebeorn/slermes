"""twin for hermes_cli/cli_commands_mixin.py:_handle_journey_command (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_commands_session_tools.py"
    PY_FN = "_handle_journey_command"
    C_FN = "cmd_journey"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
