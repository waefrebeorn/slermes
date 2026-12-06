"""twin for hermes_state.py:resolve_synchronous_level (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "sqlite_support.py"
    PY_FN = "resolve_synchronous_level"
    C_FN = "resolve_synchronous_level"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
