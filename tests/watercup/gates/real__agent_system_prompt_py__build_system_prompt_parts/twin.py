"""twin for agent/system_prompt.py:build_system_prompt_parts -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/system_prompt.py"
    PY_FN = "build_system_prompt_parts"
    C_FN = "syp_build_system_prompt_parts"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
