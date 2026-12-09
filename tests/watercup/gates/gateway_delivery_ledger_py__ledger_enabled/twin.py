"""twin for gateway/delivery_ledger.py:ledger_enabled (explicit config)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/delivery_ledger.py"
    PY_FN = "ledger_enabled"
    C_FN = "dl_ledger_enabled_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.delivery_ledger")
        return "true" if mod.ledger_enabled(fx.get("config")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
