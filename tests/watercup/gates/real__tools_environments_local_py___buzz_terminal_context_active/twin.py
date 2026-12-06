"""twin for tools/environments/local.py:_buzz_terminal_context_active (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/environments/local_env_policy.py"
    PY_FN = "_buzz_terminal_context_active"
    C_FN = "_buzz_terminal_context_active"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
