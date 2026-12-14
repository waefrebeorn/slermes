"""twin for agent/system_prompt.py:_resolve_platform_hint -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/system_prompt.py"
    PY_FN = "_resolve_platform_hint"
    C_FN = "syp_resolve_platform_hint"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
