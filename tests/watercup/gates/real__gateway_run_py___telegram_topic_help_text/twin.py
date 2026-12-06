"""twin for gateway/run.py:_telegram_topic_help_text (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_topics.py"
    PY_FN = "_telegram_topic_help_text"
    C_FN = "_telegram_topic_help_text"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
