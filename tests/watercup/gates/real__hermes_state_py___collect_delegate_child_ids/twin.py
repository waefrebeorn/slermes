"""twin for persistence/sqlite/conversation/_store/sessions.py:_collect_delegate_child_ids -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/conversation/_store/sessions.py"
    PY_FN = "_collect_delegate_child_ids"
    C_FN = "hermes_state_collect_delegate_child_ids"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
