"""twin for hermes_cli/plugins.py:has_enabled_portable_mcp."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "has_enabled_portable_mcp"
    C_FN = "has_enabled_portable_mcp"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "has_enabled_portable_mcp" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        saved_env = getattr(mod, "_env_enabled", None)
        obj = object.__new__(owner_cls)
        try:
            if saved_env is not None:
                mod._env_enabled = lambda name: False
            return str(obj.has_enabled_portable_mcp(fx.get("raw_config") or {}))
        finally:
            if saved_env is not None:
                mod._env_enabled = saved_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
