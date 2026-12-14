"""twin for agent/web_search_registry.py:get_provider -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/web_search_registry.py"
    PY_FN = "get_provider"
    C_FN = "wsr_get_provider"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
