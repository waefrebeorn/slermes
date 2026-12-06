"""twin for hermes_cli/commands.py:discord_skill_commands_by_category (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/commands_platforms.py"
    PY_FN = "discord_skill_commands_by_category"
    C_FN = "discord_skill_commands_by_category"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
