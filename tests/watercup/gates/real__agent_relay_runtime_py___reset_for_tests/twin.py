"""twin for agent/relay_runtime.py:_reset_for_tests."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "_reset_for_tests"
    C_FN = "_reset_for_tests"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import threading as _th
        calls = []
        coord = types.SimpleNamespace(_active_turns={("p", "s"): {1}}, _active_turns_lock=_th.Lock())
        saved = {k: getattr(mod, k, None) for k in ("SESSION_COORDINATOR", "HOST_REGISTRY", "_PLUGIN_CONFIGURATION")}
        saved_cache = dict(getattr(mod, "_PROFILE_KEY_CACHE", {}) or {})
        try:
            if saved.get("SESSION_COORDINATOR") is not None:
                mod.SESSION_COORDINATOR = coord
            if saved.get("HOST_REGISTRY") is not None:
                mod.HOST_REGISTRY = types.SimpleNamespace(shutdown_all=lambda: calls.append("shutdown"))
            if saved.get("_PLUGIN_CONFIGURATION") is not None:
                mod._PLUGIN_CONFIGURATION = types.SimpleNamespace(reset_for_tests=lambda: calls.append("cfgreset"))
            self._fn()
            return "reset" if not coord._active_turns and len(calls) == 2 else "partial:%s" % calls
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)
            if hasattr(mod, "_PROFILE_KEY_CACHE"):
                mod._PROFILE_KEY_CACHE.clear()
                mod._PROFILE_KEY_CACHE.update(saved_cache)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
