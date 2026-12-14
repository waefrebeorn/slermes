"""twin for agent/curator.py:_resolve_review_model -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/curator.py"
    PY_FN = "_resolve_review_model"
    C_FN = "cur_resolve_review_model"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
