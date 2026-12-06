"""twin for hermes_state.py:_is_background_review_harness_message (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/conversation/_store/core.py"
    PY_FN = "_is_background_review_harness_message"
    C_FN = "hermes_state_is_background_review_harness_message"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
