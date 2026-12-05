"""twin for gateway/relay/adapter.py:_watch_for_revocation (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter_auth.py"
    PY_FN = "_watch_for_revocation"
    C_FN = "gateway_relay_adapter_u_watch_for_revocation"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
