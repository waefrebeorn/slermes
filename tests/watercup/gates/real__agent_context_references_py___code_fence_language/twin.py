"""twin for agent/context_references.py:_code_fence_language -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_references.py"
    PY_FN = "_code_fence_language"
    C_FN = "crf_code_fence_language"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
