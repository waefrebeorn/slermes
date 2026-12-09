"""twin for gateway/streaming_tts_consumer.py:finish (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/session_worktree.py"
    PY_FN = "finish"
    C_FN = "finish"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
