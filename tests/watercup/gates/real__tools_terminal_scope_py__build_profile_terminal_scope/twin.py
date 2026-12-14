"""twin for tools/terminal_scope.py:build_profile_terminal_scope (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "terminal_backends/terminal_scope.py"
    PY_FN = "build_profile_terminal_scope"
    C_FN = "build_profile_terminal_scope"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
