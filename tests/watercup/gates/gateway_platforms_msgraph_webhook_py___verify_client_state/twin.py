"""twin for gateway/platforms/msgraph_webhook.py:_verify_client_state."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/msgraph_webhook.py"
    PY_FN = "MSGraphWebhookAdapter._verify_client_state"
    C_FN = "msgraph_verify_client_state"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.platforms.msgraph_webhook")
        obj = mod.MSGraphWebhookAdapter.__new__(mod.MSGraphWebhookAdapter)
        obj._client_state = fx.get("expected")
        return "true" if obj._verify_client_state(fx.get("notification") or {}) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
