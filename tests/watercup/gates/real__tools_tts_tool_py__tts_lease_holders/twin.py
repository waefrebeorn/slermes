"""twin for tools/tts_tool.py:tts_lease_holders (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/synthesis/lifecycle.py"
    PY_FN = "tts_lease_holders"
    C_FN = "tts_lease_holders"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
