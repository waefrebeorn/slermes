"""twin for gateway/run.py:_own_policy_open_startup_violation."""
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
    PY_FN = "_own_policy_open_startup_violation"
    C_FN = "gw_own_policy_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        from gateway.config import Platform as _Platform
        import hermes_cli.plugins as _plugins
        saved_disc = _plugins.discover_plugins
        saved_envs = mod._own_policy_envs
        saved_getenv = mod._getenv
        envmap = fx.get("env") or {}
        class _PC:
            enabled = bool(fx.get("enabled"))
            extra = fx.get("extra") or {}
        config = types.SimpleNamespace(platforms={_Platform.TELEGRAM: _PC()})
        try:
            _plugins.discover_plugins = lambda *a, **kw: None
            mod._own_policy_envs = lambda p: (fx.get("dm_env"), fx.get("group_env"), fx.get("allow_env")) if fx.get("has_envs") else None
            mod._getenv = lambda name, default="": envmap.get(name, default)
            r = self._fn(config)
            return "none" if r is None else r
        finally:
            _plugins.discover_plugins = saved_disc
            mod._own_policy_envs = saved_envs
            mod._getenv = saved_getenv

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
