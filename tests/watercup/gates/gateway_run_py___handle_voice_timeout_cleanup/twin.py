"""twin for gateway/run.py:_handle_voice_timeout_cleanup (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_voice.py"
    PY_FN = "_handle_voice_timeout_cleanup"
    C_FN = "grun_u_handle_voice_timeout_cleanup"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
