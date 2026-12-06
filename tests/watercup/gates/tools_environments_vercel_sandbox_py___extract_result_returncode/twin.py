"""twin for tools/environments/vercel_sandbox.py:_extract_result_returncode (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "slermes/tools/environments/vercel_sandbox.py"
    PY_FN = "_extract_result_returncode"
    C_FN = "ve_extract_result_returncode"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
