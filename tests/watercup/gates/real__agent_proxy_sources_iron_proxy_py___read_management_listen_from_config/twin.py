"""twin for agent/proxy_sources/iron_proxy.py:_read_management_listen_from_config."""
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
    PY_FN = "_read_management_listen_from_config"
    C_FN = "_read_management_listen_from_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_config_listen", None)
        try:
            if saved is not None:
                mod._config_listen = lambda *a, **kw: None
            r = self._fn()
            return "None" if r is None else str(r)
        finally:
            if saved is not None:
                mod._config_listen = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
