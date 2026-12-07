"""twin for agent/auxiliary_client.py:_evict_cached_clients."""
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
    PY_FN = "_evict_cached_clients"
    C_FN = "*auxc_evict_provider_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = dict(mod._client_cache)
        saved_key = None
        try:
            import hermes_constants as _hc
        except Exception:
            _hc = None
        try:
            _saved_home_key = getattr(mod, "hermes_home_key", None)
            if _saved_home_key is not None:
                mod.hermes_home_key = lambda: fx.get("home") or ""
            mod._client_cache.clear()
            for e in fx.get("entries") or []:
                mod._client_cache[(e["home"], e["provider"], "m", "")] = (object(), None, None)
            self._fn(fx.get("provider") or "")
            return "%d" % len(mod._client_cache)
        finally:
            if _saved_home_key is not None:
                mod.hermes_home_key = _saved_home_key
            mod._client_cache.clear()
            mod._client_cache.update(saved)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
