"""twin for hermes_cli/gateway_windows.py:_wait_for_gateway_ready."""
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
    PY_FN = "_wait_for_gateway_ready"
    C_FN = "_wait_for_gateway_ready"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("_live_gateway_pids", "_confirm_gateway_stable")}
        try:
            if saved.get("_live_gateway_pids") is not None:
                mod._live_gateway_pids = lambda *a, **kw: list(fx.get("live") or [])
            if saved.get("_confirm_gateway_stable") is not None:
                mod._confirm_gateway_stable = lambda pids, *a, **kw: list(pids)
            r = self._fn(timeout_s=1.0, interval_s=0.01, confirm_s=0.01)
            return ",".join(str(x) for x in r) if r else "empty"
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
