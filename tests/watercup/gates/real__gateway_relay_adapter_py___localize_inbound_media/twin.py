"""twin for gateway/relay/adapter.py:_localize_inbound_media."""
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
    PY_FN = "_localize_inbound_media"
    C_FN = "_localize_inbound_media"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        stub = types.ModuleType("gateway.relay.adapter_inbound_media")
        calls = []
        async def _loc(event, get_client):
            client = get_client()
            calls.append(getattr(client, "label", None))
        stub.localize_inbound_media = _loc
        saved = sys.modules.get("gateway.relay.adapter_inbound_media")
        R = object.__new__(_Sub)
        R._get_media_client = lambda: types.SimpleNamespace(label=fx.get("client_label"))
        try:
            sys.modules["gateway.relay.adapter_inbound_media"] = stub
            _asyncio.run(R._localize_inbound_media(types.SimpleNamespace(tag="ev")))
            return "localized|%s" % (calls[0] if calls else "")
        finally:
            if saved is None:
                sys.modules.pop("gateway.relay.adapter_inbound_media", None)
            else:
                sys.modules["gateway.relay.adapter_inbound_media"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
