"""twin for agent/coding_context.py:_read_small -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/coding_context.py"
    PY_FN = "_read_small"
    C_FN = "coding_ctx_read_small"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
