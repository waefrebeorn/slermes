"""twin for agent/proxy_sources/iron_proxy.py:install_iron_proxy."""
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
    PY_FN = "install_iron_proxy"
    C_FN = "install_iron_proxy"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("pm")
        stub.ensure = lambda name, explicit=False: None
        stub.installed_package = lambda name: types.SimpleNamespace(binary=Path("iron-proxy"))
        saved_pm = sys.modules.get("pm")
        try:
            sys.modules["pm"] = stub
            r = self._fn()
            return str(Path(r).name)
        finally:
            if saved_pm is None:
                sys.modules.pop("pm", None)
            else:
                sys.modules["pm"] = saved_pm

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
