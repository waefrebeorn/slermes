"""twin for agent/auxiliary_client.py:_resolve_nous_pool_runtime_api."""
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
    PY_FN = "_resolve_nous_pool_runtime_api"
    C_FN = "*auxc_resolve_nous_pool_runtime_api_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.auth as _auth
        saved_load = mod.load_pool
        saved_usable = _auth._agent_key_is_usable
        def _ns(d):
            return types.SimpleNamespace(**d) if isinstance(d, dict) else None
        class _Pool:
            def has_credentials(self):
                return bool(fx.get("has_creds"))
            def select(self):
                return _ns(fx.get("entry"))
            def try_refresh_current(self):
                return _ns(fx.get("refreshed"))
        try:
            if not fx.get("has_pool"):
                mod.load_pool = lambda provider: None
            else:
                mod.load_pool = lambda provider: _Pool()
            _auth._agent_key_is_usable = lambda state, ttl: bool(fx.get("agent_usable"))
            r = self._fn(force_refresh=bool(fx.get("force")))
            return "none" if r is None else r[0] + "|" + r[1]
        finally:
            mod.load_pool = saved_load
            _auth._agent_key_is_usable = saved_usable

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
