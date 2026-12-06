"""twin for gateway/run.py:_telegram_topic_root_status_message (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_topics.py"
    PY_FN = "_telegram_topic_root_status_message"
    C_FN = "grun_u_telegram_topic_root_status_message"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
