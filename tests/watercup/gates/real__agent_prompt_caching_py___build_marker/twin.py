"""twin for agent/prompt_caching.py:_build_marker -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/prompt_caching.py"
    PY_FN = "_build_marker"
    C_FN = "pca_build_marker"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
