"""twin for gateway/run_topics.py:_sanitize_telegram_topic_title -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run_topics.py"
    PY_FN = "_sanitize_telegram_topic_title"
    C_FN = "w6_runtopics_d5aa88_sanitize_telegram_topic_title"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
