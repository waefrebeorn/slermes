"""twin for gateway/run.py:_send_telegram_topic_setup_image (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_topics.py"
    PY_FN = "_send_telegram_topic_setup_image"
    C_FN = "grun_u_send_telegram_topic_setup_image"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
