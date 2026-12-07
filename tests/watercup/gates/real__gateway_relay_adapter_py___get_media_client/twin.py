"""twin for gateway/relay/adapter.py:_get_media_client."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "_get_media_client"
    C_FN = "_get_media_client"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        cached = fx.get("cached_label")
        R._media_client = types.SimpleNamespace(label=cached) if cached else None
        relay_stub = types.ModuleType("gateway.relay")
        relay_stub.relay_url = lambda: fx.get("url")
        relay_stub.relay_connection_auth = lambda: (fx.get("gateway_id"), fx.get("secret"))
        media_stub = types.ModuleType("gateway.relay.media")
        media_stub.media_base_url = lambda u: fx.get("media_base")
        saved_r = sys.modules.get("gateway.relay")
        saved_m = sys.modules.get("gateway.relay.media")
        saved_client = mod.RelayMediaClient
        class _FakeClient:
            def __init__(self, base, gid, secret):
                self.label = "built:%s:%s" % (base, gid)
                self.enabled = bool(fx.get("client_enabled"))
        try:
            sys.modules["gateway.relay"] = relay_stub
            sys.modules["gateway.relay.media"] = media_stub
            mod.RelayMediaClient = _FakeClient
            r = R._get_media_client()
            return str(r.label) if r else "none"
        finally:
            if saved_r is None:
                sys.modules.pop("gateway.relay", None)
            else:
                sys.modules["gateway.relay"] = saved_r
            if saved_m is None:
                sys.modules.pop("gateway.relay.media", None)
            else:
                sys.modules["gateway.relay.media"] = saved_m
            mod.RelayMediaClient = saved_client

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
