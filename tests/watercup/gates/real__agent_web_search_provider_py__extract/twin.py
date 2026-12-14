"""twin for agent/web_search_provider.py:extract -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/web_search_provider.py"
    PY_FN = "extract"
    C_FN = "wsp_extract"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
