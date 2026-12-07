"""twin for agent/auxiliary_client.py:_force_close_async_httpx."""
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
    PY_FN = "_force_close_async_httpx"
    C_FN = "_force_close_async_httpx"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("httpx._client")
        stub.ClientState = types.SimpleNamespace(CLOSED="CLOSED_SENTINEL")
        saved_hx = sys.modules.get("httpx._client")
        inner = types.SimpleNamespace(is_closed=False, _state="OPEN")
        client = types.SimpleNamespace(_client=inner)
        try:
            sys.modules["httpx._client"] = stub
            self._fn(client)
            return "closed" if inner._state == "CLOSED_SENTINEL" else "open"
        finally:
            if saved_hx is None:
                sys.modules.pop("httpx._client", None)
            else:
                sys.modules["httpx._client"] = saved_hx

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
