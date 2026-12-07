"""twin for agent/proxy_sources/iron_proxy.py:find_iron_proxy."""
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
    PY_FN = "find_iron_proxy"
    C_FN = "find_iron_proxy"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_which = getattr(mod.shutil, "which", None) if hasattr(mod, "shutil") else None
        try:
            if saved_which is not None:
                mod.shutil.which = lambda name: "iron-proxy"
            r = self._fn(install_if_missing=False)
            return str(Path(r).name) if r else "None"
        finally:
            if saved_which is not None:
                mod.shutil.which = saved_which

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
