"""twin for agent/auxiliary_client.py:_close_cached_client."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_close_cached_client"
    C_FN = "*auxc_close_cached_client_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        forced = []
        saved_force = mod._force_close_async_httpx
        saved_sched = mod._schedule_async_close
        flags = {"closed": False, "coro_closed": False}
        class _Coro:
            def __await__(self):
                yield from ()
            def close(self):
                flags["coro_closed"] = True
        class _Fake:
            def close(self):
                flags["closed"] = True
                if fx.get("raises"):
                    raise RuntimeError("boom")
                if fx.get("awaitable"):
                    return _Coro()
                return None
        class _NoClose:
            pass
        try:
            mod._force_close_async_httpx = lambda c: forced.append(1)
            mod._schedule_async_close = lambda coro, c: flags.__setitem__("scheduled", True)
            client = _Fake() if fx.get("has_close") else _NoClose()
            self._fn(client, close_async=bool(fx.get("close_async")))
            if not fx.get("has_close"):
                return "forced"
            if fx.get("raises"):
                return "forced"
            if fx.get("awaitable"):
                return "scheduled" if flags.get("scheduled") else "coroclosed+forced"
            return ("closed+forced" if forced else "closed")
        finally:
            mod._force_close_async_httpx = saved_force
            mod._schedule_async_close = saved_sched

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
