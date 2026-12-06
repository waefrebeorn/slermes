"""twin for gateway/run.py:_check_slash_access (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_busy.py"
    PY_FN = "_check_slash_access"
    C_FN = "_check_slash_access"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
