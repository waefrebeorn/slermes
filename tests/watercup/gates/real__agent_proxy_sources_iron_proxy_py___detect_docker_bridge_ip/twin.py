"""twin for agent/proxy_sources/iron_proxy.py:_detect_docker_bridge_ip."""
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
    PY_FN = "_detect_docker_bridge_ip"
    C_FN = "_detect_docker_bridge_ip"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_run = getattr(mod, "_run", None)
        def _boom(*a, **kw):
            raise OSError("no ip")
        try:
            if saved_run is not None:
                mod._run = _boom
            r = self._fn()
            return "None" if r is None else str(r)
        finally:
            if saved_run is not None:
                mod._run = saved_run

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
