"""twin for hermes_cli/commands_completion.py:_is_skill_command -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/commands_completion.py"
    PY_FN = "_is_skill_command"
    C_FN = "cmd_is_skill_command"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
