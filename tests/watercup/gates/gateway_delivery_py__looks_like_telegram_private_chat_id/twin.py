"""twin for gateway/delivery.py:looks_like_telegram_private_chat_id."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/delivery.py"
    PY_FN = "looks_like_telegram_private_chat_id"
    C_FN = "looks_like_telegram_private_chat_id"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.delivery")
        return "true" if mod.looks_like_telegram_private_chat_id(fx.get("value")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
