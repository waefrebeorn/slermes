"""twin for agent/stream_diag.py:flatten_exception_chain -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/stream_diag.py"
    PY_FN = "flatten_exception_chain"
    C_FN = "sdi_flatten_exception_chain"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
