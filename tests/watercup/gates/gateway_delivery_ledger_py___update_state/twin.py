"""twin for gateway/delivery_ledger.py:_update_state (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/gateway/_delivery_ledger.py"
    PY_FN = "_update_state"
    C_FN = "gateway_delivery_ledger_u_update_state"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
