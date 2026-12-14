"""twin for agent/gemini_native_adapter.py:_map_gemini_finish_reason -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/gemini_native_adapter.py"
    PY_FN = "_map_gemini_finish_reason"
    C_FN = "gna_map_gemini_finish_reason"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
