"""twin for gateway/run.py:_make_profile_fatal_error_handler (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_adapters.py"
    PY_FN = "_make_profile_fatal_error_handler"
    C_FN = "grun_u_make_profile_fatal_error_handler"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
