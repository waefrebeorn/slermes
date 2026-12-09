"""twin for gateway/platforms/webhook_filters.py:resolve_filter_field."""
from watercup_twin_runtime import TwinBase


def _render(v):
    import json as _j
    if v is None or (hasattr(v, "__class__") and v.__class__.__name__ == "_MissingSentinel"):
        return "<MISSING>"
    return _j.dumps(v, sort_keys=True) if isinstance(v, (dict, list)) else str(v)


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/webhook_filters.py"
    PY_FN = "WebhookRouteProcessor.resolve_filter_field"
    C_FN = "wf_resolve_field"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.platforms.webhook_filters")
        proc = mod.WebhookRouteProcessor.__new__(mod.WebhookRouteProcessor)
        r = proc.resolve_filter_field(fx.get("field"), fx.get("payload") or {},
                                      fx.get("event_type") or "", fx.get("headers"))
        if r is mod._MISSING:
            return "<MISSING>"
        return _render(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
