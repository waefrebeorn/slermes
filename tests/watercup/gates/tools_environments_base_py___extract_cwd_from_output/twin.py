"""twin for tools/environments/base.py:_extract_cwd_from_output (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "terminal_backends/environment.py"
    PY_FN = "_extract_cwd_from_output"
    C_FN = "envb_u_extract_cwd_from_output"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
