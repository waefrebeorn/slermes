"""twin for gateway/run.py:_dispose_unused_adapter."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_dispose_unused_adapter"
    C_FN = "*gw_dispose_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        mod = self._mod
        lifecycle = mod.GatewayAdapterLifecycleMixin
        saved_timeout = lifecycle._adapter_disconnect_timeout_secs
        saved_wait = lifecycle._wait_or_detach
        class _Adapter:
            name = "fake"
            async def disconnect(self):
                if fx.get("raises"):
                    raise RuntimeError("boom")
        async def _wait(task, timeout):
            return not bool(fx.get("timed_out"))
        try:
            lifecycle._adapter_disconnect_timeout_secs = staticmethod(lambda: 1.0)
            lifecycle._wait_or_detach = staticmethod(_wait)
            adapter = None if fx.get("none") else _Adapter()
            _aio.run(mod._dispose_unused_adapter(adapter))
            if fx.get("none"):
                return "none"
            if fx.get("raises"):
                return "swallowed"
            return "detached" if fx.get("timed_out") else "disposed"
        finally:
            lifecycle._adapter_disconnect_timeout_secs = saved_timeout
            lifecycle._wait_or_detach = saved_wait

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
