"""twin for gateway/platforms/webhook_filters.py:route_filters_match."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/webhook_filters.py"
    PY_FN = "WebhookRouteProcessor.route_filters_match"
    C_FN = "wf_route_filters_match"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.platforms.webhook_filters")
        proc = mod.WebhookRouteProcessor.__new__(mod.WebhookRouteProcessor)
        r = proc.route_filters_match(fx.get("route_config") or {}, fx.get("payload") or {},
                                     fx.get("event_type") or "", fx.get("headers"))
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
