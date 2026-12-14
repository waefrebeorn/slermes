"""twin for agent/coding_context.py:_edit_format_line -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/coding_context.py"
    PY_FN = "_edit_format_line"
    C_FN = "coding_ctx_edit_format_line"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
