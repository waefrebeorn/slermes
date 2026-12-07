"""twin for hermes_cli/models.py:_spawn_swr_refresh."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_spawn_swr_refresh"
    C_FN = "_spawn_swr_refresh"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("hermes_constants")
        stub.get_hermes_home_override = lambda: None
        stub.hermes_home_key = lambda: "home"
        saved_const = sys.modules.get("hermes_constants")
        inflight_attrs = []
        for _n in dir(mod):
            if "swr" in _n.lower() and isinstance(getattr(mod, _n), set):
                inflight_attrs.append(_n)
        saved_sets = {n: set(getattr(mod, n)) for n in inflight_attrs}
        calls = []
        try:
            sys.modules["hermes_constants"] = stub
            for _n in inflight_attrs:
                getattr(mod, _n).add(fx.get("cache_key") or "k1")
            self._fn(fx.get("cache_key") or "k1", refresh_fn=lambda: calls.append(1))
            return "suppressed" if not calls else "spawned"
        finally:
            if saved_const is None:
                sys.modules.pop("hermes_constants", None)
            else:
                sys.modules["hermes_constants"] = saved_const
            for _n, _v in saved_sets.items():
                getattr(mod, _n).clear()
                getattr(mod, _n).update(_v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
