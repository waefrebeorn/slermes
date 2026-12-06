"""twin for hermes_state.py:_strip_background_review_harness (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/conversation/_store/core.py"
    PY_FN = "_strip_background_review_harness"
    C_FN = "_strip_background_review_harness"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
