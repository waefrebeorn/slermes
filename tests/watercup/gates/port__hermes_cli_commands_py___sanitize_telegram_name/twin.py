"""twin for hermes_cli/commands.py:_sanitize_telegram_name (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/commands_platforms.py"
    PY_FN = "_sanitize_telegram_name"
    C_FN = "commands_sanitize_telegram_name"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
