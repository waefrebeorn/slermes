"""twin for gateway/platforms/signal.py:_extract_contact_uuid (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/signal/adapter.py"
    PY_FN = "_extract_contact_uuid"
    C_FN = "gateway_platforms_signal_u_extract_contact_uuid"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
