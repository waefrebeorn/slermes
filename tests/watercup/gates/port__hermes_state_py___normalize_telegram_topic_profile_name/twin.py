"""twin for hermes_state.py:_normalize_telegram_topic_profile_name (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/conversation/_store/telegram.py"
    PY_FN = "_normalize_telegram_topic_profile_name"
    C_FN = "_normalize_telegram_topic_profile_name"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
