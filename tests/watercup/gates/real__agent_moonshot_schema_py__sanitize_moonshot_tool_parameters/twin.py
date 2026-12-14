"""twin for agent/moonshot_schema.py:sanitize_moonshot_tool_parameters -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/moonshot_schema.py"
    PY_FN = "sanitize_moonshot_tool_parameters"
    C_FN = "msc_sanitize_moonshot_tool_parameters"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
