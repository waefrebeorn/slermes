"""twin for gateway/relay/adapter.py:disconnect."""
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
    PY_FN = "disconnect"
    C_FN = "disconnect"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        import time as _time
        stub = types.ModuleType("gateway.relay.ws_transport")
        stub._env_disconnect_budget_s = lambda: 10.0
        saved_mod = sys.modules.get("gateway.relay.ws_transport")
        saved_mono = _time.monotonic
        R = object.__new__(_Sub)
        R._revocation_monitor = None
        calls = []
        if fx.get("has_transport"):
            class _FakeTransport:
                async def go_idle(self, *a, **kw):
                    calls.append("idle")
                async def disconnect(self, *a, **kw):
                    calls.append("disconnect")
            R._transport = _FakeTransport()
        else:
            R._transport = None
        clock = {"t": 100.0}
        try:
            sys.modules["gateway.relay.ws_transport"] = stub
            _time.monotonic = lambda: clock["t"]
            _asyncio.run(R.disconnect())
            return "ok|" + "|".join(calls) if calls else "ok"
        finally:
            if saved_mod is None:
                sys.modules.pop("gateway.relay.ws_transport", None)
            else:
                sys.modules["gateway.relay.ws_transport"] = saved_mod
            _time.monotonic = saved_mono

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
