"""twin for hermes_state.py:list_unlinked_telegram_sessions_for_user (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/conversation/_store/telegram.py"
    PY_FN = "list_unlinked_telegram_sessions_for_user"
    C_FN = "list_unlinked_telegram_sessions_for_user"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
