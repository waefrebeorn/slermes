"""twin for gateway/streaming_tts_consumer.py:dropped (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tests/browser/test_browser_supervisor_capture_dispatch.py"
    PY_FN = "dropped"
    C_FN = "dropped"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
