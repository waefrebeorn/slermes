"""twin for hermes_cli/gateway_windows.py:restart."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_windows.py"
    PY_FN = "restart"
    C_FN = "restart"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved = {k: getattr(mod, k, None) for k in ("stop", "_spawn_detached", "_gateway_pids", "_live_gateway_pids", "_wait_for_gateway_ready")}
        try:
            if saved.get("stop") is not None:
                mod.stop = lambda: calls.append("stop")
            if saved.get("_gateway_pids") is not None:
                mod._gateway_pids = lambda: []
            if saved.get("_live_gateway_pids") is not None:
                mod._live_gateway_pids = lambda *a, **kw: [4242]
            if saved.get("_wait_for_gateway_ready") is not None:
                mod._wait_for_gateway_ready = lambda *a, **kw: [4242]
            if saved.get("_spawn_detached") is not None:
                mod._spawn_detached = lambda *a, **kw: calls.append("spawn") or 4242
            r = self._fn()
            return "%s|%s" % (r, ",".join(calls))
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
