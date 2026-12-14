"""twin for hermes_cli/commands.py:get_suggestion -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/commands.py"
    PY_FN = "get_suggestion"
    C_FN = "cmd_get_suggestion"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
