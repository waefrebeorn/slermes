"""twin for hermes_cli/commands.py:telegram_menu_commands (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/commands_platforms.py"
    PY_FN = "telegram_menu_commands"
    C_FN = "telegram_menu_commands"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
