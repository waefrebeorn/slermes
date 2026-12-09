"""twin for gateway/platforms/msgraph_webhook.py:_resource_accepted."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/msgraph_webhook.py"
    PY_FN = "MSGraphWebhookAdapter._resource_accepted"
    C_FN = "msgraph_resource_accepted"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.platforms.msgraph_webhook")
        obj = mod.MSGraphWebhookAdapter.__new__(mod.MSGraphWebhookAdapter)
        obj._accepted_resources = fx.get("patterns") or []
        return "true" if obj._resource_accepted(fx.get("resource") or "") else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
