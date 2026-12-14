"""twin for agent/system_prompt.py:format_tools_for_system_message -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/system_prompt.py"
    PY_FN = "format_tools_for_system_message"
    C_FN = "syp_format_tools_for_system_message"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
