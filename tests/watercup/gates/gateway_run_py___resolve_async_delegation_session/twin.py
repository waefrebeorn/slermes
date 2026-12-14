"""twin for gateway/run.py:_resolve_async_delegation_session (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_notifications_ownership.py"
    PY_FN = "_resolve_async_delegation_session"
    C_FN = "grun_u_resolve_async_delegation_session"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
