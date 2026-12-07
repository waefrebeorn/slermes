"""twin for agent/proxy_sources/iron_proxy.py:_build_proxy_subprocess_env."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/proxy_sources/iron_proxy.py"
    PY_FN = "_build_proxy_subprocess_env"
    C_FN = "_build_proxy_subprocess_env"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_allow = getattr(mod, "allowlisted_env", None)
        saved_load = getattr(mod, "load_mappings", None)
        try:
            if saved_allow is not None:
                mod.allowlisted_env = lambda: {}
            if saved_load is not None:
                mod.load_mappings = lambda: []
            r = self._fn()
            return "count:%d" % len(r) if isinstance(r, dict) else str(r)
        finally:
            if saved_allow is not None:
                mod.allowlisted_env = saved_allow
            if saved_load is not None:
                mod.load_mappings = saved_load

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
