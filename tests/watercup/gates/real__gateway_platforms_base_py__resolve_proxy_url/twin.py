"""twin for gateway/platforms/base.py:resolve_proxy_url."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "resolve_proxy_url"
    C_FN = "gw_resolve_proxy_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.platforms._shared as _shared
        saved = (_shared.get_scoped_secret, mod.gateway_trust_env, mod.first_proxy_env_value, mod._detect_macos_system_proxy, mod.should_bypass_proxy)
        try:
            def _scoped(var, default=""):
                return fx.get("scoped_val") if fx.get("scoped_present") else default
            _shared.get_scoped_secret = _scoped
            mod.gateway_trust_env = lambda: bool(fx.get("trust"))
            mod.first_proxy_env_value = lambda: fx.get("first_env") or ""
            mod._detect_macos_system_proxy = lambda: fx.get("macos_val")
            mod.should_bypass_proxy = lambda targets: bool(fx.get("bypass"))
            r = self._fn(fx.get("env_var"), target_hosts=fx.get("targets"), configured=fx.get("configured"))
            return r if r else "none"
        finally:
            (_shared.get_scoped_secret, mod.gateway_trust_env, mod.first_proxy_env_value, mod._detect_macos_system_proxy, mod.should_bypass_proxy) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
