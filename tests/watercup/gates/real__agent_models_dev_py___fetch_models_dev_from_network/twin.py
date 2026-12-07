"""twin for agent/models_dev.py:_fetch_models_dev_from_network."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/models_dev.py"
    PY_FN = "_fetch_models_dev_from_network"
    C_FN = "_fetch_models_dev_from_network"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("agent.deadline")
        class _Expired(Exception):
            pass
        stub.DeadlineExpired = _Expired
        def _boom(fn, timeout=None, **kw):
            raise RuntimeError("deadline-boom")
        stub.run_bounded_sync = _boom
        saved_dl = sys.modules.get("agent.deadline")
        saved_url = getattr(mod, "_get_models_dev_url", None)
        try:
            sys.modules["agent.deadline"] = stub
            if saved_url is not None:
                mod._get_models_dev_url = lambda: fx.get("url") or "https://x.example/models"
            try:
                r = self._fn()
                return "ok:%s" % type(r).__name__
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved_dl is None:
                sys.modules.pop("agent.deadline", None)
            else:
                sys.modules["agent.deadline"] = saved_dl
            if saved_url is not None:
                mod._get_models_dev_url = saved_url

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
