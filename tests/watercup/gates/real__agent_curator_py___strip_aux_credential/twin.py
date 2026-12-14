"""twin for agent/curator.py:_strip_aux_credential -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/curator.py"
    PY_FN = "_strip_aux_credential"
    C_FN = "cur_strip_aux_credential"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
