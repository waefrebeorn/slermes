"""twin for gateway/platforms/msgraph_webhook.py:_handle_validation (fake request)."""
import asyncio as _asyncio
import ipaddress as _ip
import types as _types

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/msgraph_webhook.py"
    PY_FN = "MSGraphWebhookAdapter._handle_validation"
    C_FN = "msgraph_handle_validation_decide"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.platforms.msgraph_webhook")
        obj = mod.MSGraphWebhookAdapter.__new__(mod.MSGraphWebhookAdapter)
        nets = fx.get("networks") or []
        obj._allowed_source_networks = [_ip.ip_network(c, strict=False) for c in nets]
        obj._host = fx.get("host", "127.0.0.1")
        req = _types.SimpleNamespace(
            query={"validationToken": fx.get("token")} if fx.get("token") is not None else {},
            remote=fx.get("remote"))
        if getattr(mod, "web", None) is None:
            class _FakeResp:
                def __init__(self, status=200, text=None, content_type=None):
                    self.status = status
                    self.text = text or ""
            mod.web = _types.SimpleNamespace(Response=_FakeResp)
        resp = _asyncio.run(obj._handle_validation(req))
        if resp.status == 200:
            return "200:%s" % resp.text
        return str(resp.status)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
