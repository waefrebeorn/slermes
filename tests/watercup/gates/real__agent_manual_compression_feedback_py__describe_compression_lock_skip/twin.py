"""twin for agent/manual_compression_feedback.py:describe_compression_lock_skip -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/manual_compression_feedback.py"
    PY_FN = "describe_compression_lock_skip"
    C_FN = "mcf_describe_compression_lock_skip"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
